// hydrogen shaders <shaders.json>: compiles shaders ahead of time for the SDL3 GPU renderer.
//
// Shaders are written in the GLSL ES 1.00 style Hydrogen always used (attribute, varying, texture2D,
// gl_FragColor, plain uniforms). For every program and every combination of its flags:
//
//  1. the sources are preprocessed with the program's defines (glslang)
//  2. and rewritten as Vulkan GLSL 4.50 following SDL's resource layout: vertex samplers in set 0
//     and uniforms in set 1, fragment samplers in set 2 and uniforms in set 3; plain uniforms are
//     gathered into one uniform block
//  3. clip-space Y is flipped in the vertex shader, so rendered images are stored bottom row first,
//     exactly as OpenGL stores them
//  4. SPIR-V (glslang), MSL and HLSL (SPIRV-Cross) are made; the HLSL goes to <output>_hlsl/ and is
//     compiled to DXIL by the Windows build (hydrogen_dxil)
//  5. reflection keeps uniforms set by name
//
// The result is a C++ source file with everything embedded, so the engine needs no shader compiler
// at runtime.
//
// shaders.json:
// {
//   "output": "path/to/generated.cpp",     relative to the json file; a .h is written next to it
//   "symbol": "system",                    generated names: <symbol>_shaders, <symbol>_shaders_count
//   "include": "hydrogen/core/ShaderData.h",
//   "programs": {
//     "name": {
//       "vs": ["file.glsl", ...],          concatenated in order
//       "fs": ["file.glsl", ...],
//       "defines": ["A", "B 1"],           both stages
//       "vs_defines": [...], "fs_defines": [...],
//       "flags": ["FLAG0", "FLAG1"]        variant i defines FLAGk when bit k of i is set
//     }
//   }
// }
#include "hydrogen/json/JsonValue.h"

#include <glslang/Public/ResourceLimits.h>
#include <glslang/Public/ShaderLang.h>
#include <glslang/SPIRV/GlslangToSpv.h>
#include <spirv_hlsl.hpp>
#include <spirv_msl.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <stdio.h>
#include <string>
#include <vector>

using namespace hydrogen;
namespace fs = std::filesystem;

bool hydrogenWriteFile(const fs::path& path, const std::string& text);

namespace
{
    struct Uniform
    {
        std::string name;
        unsigned offset, stride, count;
    };

    struct Binding
    {
        std::string name;
        unsigned index;
    };

    struct Stage
    {
        std::vector<uint32_t> spirv;
        std::string msl, hlsl;
        std::vector<Uniform> uniforms;
        unsigned blockSize = 0;
        std::vector<Binding> samplers;
        std::vector<Binding> inputs;
    };

    struct Variant
    {
        Stage vs, fs;
    };

    struct Program
    {
        std::string name;
        size_t flags;
        std::vector<Variant> variants;
    };

    const std::regex DECL(R"(\b(uniform|attribute|varying)\s+(\w+)\s+(\w+)\s*(\[\s*\d+\s*\])?\s*;)");

    std::string readText(const fs::path& path)
    {
        std::ifstream f(path, std::ios::binary);
        if (!f)
            throw std::runtime_error("can't read " + path.string());
        std::stringstream ss;
        ss << f.rdbuf();
        return ss.str();
    }

    std::string replaceRegex(const std::string& text, const std::regex& re, const std::string& with)
    {
        return std::regex_replace(text, re, with);
    }

    std::string escapeRegex(const std::string& s)
    {
        static const std::regex special(R"([.^$|()\[\]{}*+?\\])");
        return std::regex_replace(s, special, R"(\$&)");
    }

    EShLanguage language(const std::string& stage)
    {
        return stage == "vert" ? EShLangVertex : EShLangFragment;
    }

    std::string numbered(const std::string& text)
    {
        std::string r;
        std::istringstream in(text);
        std::string line;
        char buf[16];
        for (int i = 1; std::getline(in, line); ++i)
        {
            snprintf(buf, sizeof(buf), "%4d  ", i);
            r += buf + line + "\n";
        }
        return r;
    }

    std::string preprocess(const std::string& text, const std::string& stage)
    {
        glslang::TShader shader(language(stage));
        const char* src = text.c_str();
        shader.setStrings(&src, 1);
        std::string out;
        glslang::TShader::ForbidIncluder includer;
        if (!shader.preprocess(GetDefaultResources(), 100, ENoProfile, false, false, EShMsgOnlyPreprocessor, &out, includer))
            throw std::runtime_error(std::string("preprocessing failed:\n") + shader.getInfoLog() + numbered(text));
        out = replaceRegex(out, std::regex(R"((^|\n)[ \t]*#[ \t]*(version|line|extension)\b[^\n]*)"), "$1");
        out = replaceRegex(out, std::regex(R"((^|\n)[ \t]*precision\s+\w+\s+\w+\s*;)"), "$1");
        out = replaceRegex(out, std::regex(R"(\b(lowp|mediump|highp)\b)"), "");
        return out;
    }

    bool used(const std::string& text, const std::string& name)
    {
        std::regex re("\\b" + escapeRegex(name) + "\\b");
        auto n = std::distance(std::sregex_iterator(text.begin(), text.end(), re), std::sregex_iterator());
        return n > 1;
    }

    std::string rewrite(const std::string& text, const std::string& stage, const std::map<std::string, int>& varyings)
    {
        bool vert = stage == "vert";
        int samplerSet = vert ? 0 : 2;
        int uniformSet = vert ? 1 : 3;
        std::vector<std::string> block;
        int samplers = 0;
        int attributes = 0;
        bool firstUniform = true;

        std::string body;
        auto last = text.cbegin();
        for (std::sregex_iterator it(text.begin(), text.end(), DECL), end; it != end; ++it)
        {
            const std::smatch& m = *it;
            body.append(last, m[0].first);
            last = m[0].second;

            std::string kind = m[1], type = m[2], name = m[3], arr = m[4].matched ? m[4].str() : "";
            std::string r;
            if (kind == "uniform")
            {
                if (type == "sampler2D")
                {
                    if (used(text, name))
                        r = "layout(set=" + std::to_string(samplerSet) + ", binding=" + std::to_string(samplers++) + ") uniform " + type + " " + name + arr + ";";
                }
                else if (used(text, name))
                {
                    block.push_back("    " + type + " " + name + arr + ";");
                    if (firstUniform)
                    {
                        firstUniform = false;
                        r = "@@UNIFORM_BLOCK@@";
                    }
                }
            }
            else if (kind == "attribute")
            {
                r = "layout(location=" + std::to_string(attributes++) + ") in " + type + " " + name + arr + ";";
            }
            else
            {
                r = "layout(location=" + std::to_string(varyings.at(name)) + ") " + (vert ? "out" : "in") + " " + type + " " + name + arr + ";";
            }
            body += r;
        }
        body.append(last, text.cend());

        if (!block.empty())
        {
            std::string ub = "layout(set=" + std::to_string(uniformSet) + ", binding=0, std140) uniform hy_uniforms\n{\n";
            for (size_t i = 0; i < block.size(); ++i)
                ub += block[i] + (i + 1 < block.size() ? "\n" : "");
            ub += "\n};";
            size_t p = body.find("@@UNIFORM_BLOCK@@");
            body.replace(p, 17, ub);
        }
        body = replaceRegex(body, std::regex(R"(\btexture2D\s*\()"), "texture(");

        std::string head = "#version 450\n";
        if (!vert)
        {
            head += "layout(location=0) out vec4 hy_FragColor;\n";
            body = replaceRegex(body, std::regex(R"(\bgl_FragColor\b)"), "hy_FragColor");
        }
        else
        {
            body = replaceRegex(body, std::regex(R"(\bvoid\s+main\s*\(\s*(void)?\s*\))"), "void hy_main()");
            // flip Y like OpenGL stores images; depth is unused, so keep z inside every API's clip range
            body += "\nvoid main()\n{\n    hy_main();\n    gl_Position.y = -gl_Position.y;\n    gl_Position.z = 0.0;\n}\n";
        }
        return head + body;
    }

    Stage compileStage(const std::string& glsl, const std::string& stage, const std::string& tag)
    {
        EShLanguage lang = language(stage);
        glslang::TShader shader(lang);
        const char* src = glsl.c_str();
        shader.setStrings(&src, 1);
        shader.setEnvInput(glslang::EShSourceGlsl, lang, glslang::EShClientVulkan, 100);
        shader.setEnvClient(glslang::EShClientVulkan, glslang::EShTargetVulkan_1_0);
        shader.setEnvTarget(glslang::EShTargetSpv, glslang::EShTargetSpv_1_0);
        EShMessages messages = (EShMessages)(EShMsgSpvRules | EShMsgVulkanRules);
        if (!shader.parse(GetDefaultResources(), 100, false, messages))
            throw std::runtime_error(tag + "." + stage + ":\n" + shader.getInfoLog() + numbered(glsl));

        glslang::TProgram program;
        program.addShader(&shader);
        if (!program.link(messages))
            throw std::runtime_error(tag + "." + stage + ":\n" + program.getInfoLog());

        Stage st;
        glslang::SpvOptions opt;
        opt.disableOptimizer = true;
        glslang::GlslangToSpv(*program.getIntermediate(lang), st.spirv, &opt);

        {
            spirv_cross::CompilerMSL msl(st.spirv);
            spirv_cross::CompilerMSL::Options o;
            o.msl_version = spirv_cross::CompilerMSL::Options::make_msl_version(2, 1);
            o.enable_decoration_binding = true;
            msl.set_msl_options(o);
            st.msl = msl.compile();
        }
        {
            // SPIRV-Cross maps descriptor set n to register space n and locations to TEXCOORDn: SDL's Direct3D 12 layout
            spirv_cross::CompilerHLSL hlsl(st.spirv);
            spirv_cross::CompilerHLSL::Options o;
            o.shader_model = 60;
            hlsl.set_hlsl_options(o);
            st.hlsl = hlsl.compile();
        }

        spirv_cross::Compiler reflect(st.spirv);
        spirv_cross::ShaderResources res = reflect.get_shader_resources();
        for (const spirv_cross::Resource& ubo : res.uniform_buffers)
        {
            const spirv_cross::SPIRType& type = reflect.get_type(ubo.base_type_id);
            st.blockSize = (unsigned)reflect.get_declared_struct_size(type);
            for (unsigned i = 0; i < type.member_types.size(); ++i)
            {
                const spirv_cross::SPIRType& mt = reflect.get_type(type.member_types[i]);
                Uniform u;
                u.name = reflect.get_member_name(ubo.base_type_id, i);
                u.offset = reflect.type_struct_member_offset(type, i);
                u.stride = mt.array.empty() ? 0 : reflect.type_struct_member_array_stride(type, i);
                u.count = mt.array.empty() ? 1 : mt.array[0];
                st.uniforms.push_back(u);
            }
        }
        for (const spirv_cross::Resource& r : res.sampled_images)
            st.samplers.push_back({r.name, reflect.get_decoration(r.id, spv::DecorationBinding)});
        std::sort(st.samplers.begin(), st.samplers.end(), [](const Binding& a, const Binding& b) { return a.index < b.index; });
        for (const spirv_cross::Resource& r : res.stage_inputs)
            st.inputs.push_back({r.name, reflect.get_decoration(r.id, spv::DecorationLocation)});

        if (stage == "vert" && !st.samplers.empty())
        {
            std::string names;
            for (auto& s : st.samplers)
                names += (names.empty() ? "" : ", ") + s.name;
            // the renderer binds fragment samplers only
            throw std::runtime_error(tag + ": vertex shaders can't sample textures (" + names + ")");
        }
        return st;
    }

    std::vector<std::string> strings(const JsonValue& v)
    {
        std::vector<std::string> r;
        for (JsonValue s : v)
            r.push_back(s.asString());
        return r;
    }

    Program buildProgram(const fs::path& base, const std::string& name, const JsonValue& prog)
    {
        auto load = [&](const JsonValue& files)
        {
            std::string r;
            for (JsonValue f : files)
            {
                std::string t = readText(base / f.asString());
                t = std::regex_replace(t, std::regex("\r\n"), "\n");
                r += t + "\n";
            }
            return r;
        };

        std::string vsSrc = load(prog["vs"]);
        std::string fsSrc = load(prog["fs"]);
        std::vector<std::string> flags = strings(prog["flags"]);
        std::vector<std::string> common = strings(prog["defines"]);
        std::vector<std::string> vsDefines = strings(prog["vs_defines"]);
        std::vector<std::string> fsDefines = strings(prog["fs_defines"]);

        Program p;
        p.name = name;
        p.flags = flags.size();
        for (size_t v = 0; v < ((size_t)1 << flags.size()); ++v)
        {
            std::vector<std::string> defines = common;
            for (size_t i = 0; i < flags.size(); ++i)
                if (v & ((size_t)1 << i))
                    defines.push_back(flags[i]);

            auto head = [&](const std::vector<std::string>& extra)
            {
                std::string h = "#version 450\n";
                for (auto& d : defines)
                    h += "#define " + d + "\n";
                for (auto& d : extra)
                    h += "#define " + d + "\n";
                return h;
            };

            std::string vs = preprocess(head(vsDefines) + vsSrc, "vert");
            std::string fs = preprocess(head(fsDefines) + fsSrc, "frag");

            // varying locations are matched by name across the two stages
            std::map<std::string, int> varyings;
            for (const std::string* text : {&vs, &fs})
                for (std::sregex_iterator it(text->begin(), text->end(), DECL), end; it != end; ++it)
                    if ((*it)[1] == "varying" && !varyings.count((*it)[3]))
                    {
                        int n = (int)varyings.size();
                        varyings[(*it)[3]] = n;
                    }

            std::string tag = name + "_" + std::to_string(v);
            Variant var;
            var.vs = compileStage(rewrite(vs, "vert", varyings), "vert", tag);
            var.fs = compileStage(rewrite(fs, "frag", varyings), "frag", tag);
            p.variants.push_back(var);
        }
        return p;
    }

    std::string cString(const std::string& s)
    {
        std::string r = "\"";
        for (char c : s)
        {
            if (c == '\\' || c == '"')
                r += '\\';
            r += c;
        }
        return r + "\"";
    }

    bool writeOutput(const fs::path& path, const std::string& symbol, const std::string& include, const std::vector<Program>& programs)
    {
        fs::path base = path;
        base.replace_extension();
        std::string header = base.filename().string() + ".h";

        std::string h = "// Generated by hydrogen shaders, do not edit.\n#pragma once\n"
                        "#include \"" + include + "\"\n\n"
                        "extern const hydrogen::ShaderProgramDesc " + symbol + "_shaders[];\n"
                        "extern const int " + symbol + "_shaders_count;\n";
        if (!hydrogenWriteFile(base.string() + ".h", h))
            return false;

        // HLSL for the Windows build, which compiles each file to DXIL (named after the file)
        fs::path hlslDir = base.string() + "_hlsl";
        fs::create_directories(hlslDir);
        std::vector<std::string> dxil;
        for (const Program& p : programs)
            for (size_t vi = 0; vi < p.variants.size(); ++vi)
                for (int st = 0; st < 2; ++st)
                {
                    std::string name = symbol + "_" + p.name + "_" + std::to_string(vi) + (st ? "_fs" : "_vs");
                    const Stage& s = st ? p.variants[vi].fs : p.variants[vi].vs;
                    if (!hydrogenWriteFile(hlslDir / (name + ".hlsl"), s.hlsl))
                        return false;
                    dxil.push_back(name);
                }
        for (auto& e : fs::directory_iterator(hlslDir))
            if (e.path().extension() == ".hlsl" && std::find(dxil.begin(), dxil.end(), e.path().stem().string()) == dxil.end())
                fs::remove(e.path());

        std::vector<std::string> out = {"// Generated by hydrogen shaders, do not edit.",
                                        "#include \"" + header + "\"", "",
                                        "#ifdef HYDROGEN_DXIL"};
        for (auto& n : dxil)
            out.push_back("#include \"" + n + ".h\"");
        for (const char* l : {"#define HY_DXIL(name) name, sizeof(name)", "#else", "#define HY_DXIL(name) 0, 0", "#endif", "",
                              "using namespace hydrogen;", "", "namespace", "{"})
            out.push_back(l);

        auto stageDesc = [&](const std::string& pre, const Stage& s)
        {
            return "{" + pre + "_spirv, sizeof(" + pre + "_spirv), " + pre + "_msl, sizeof(" + pre + "_msl) - 1, HY_DXIL(" + symbol + "_" + pre + "), " +
                   (s.uniforms.empty() ? "0" : pre + "_uniforms") + ", " + std::to_string(s.uniforms.size()) + ", " + std::to_string(s.blockSize) + ", " +
                   (s.samplers.empty() ? "0" : pre + "_samplers") + ", " + std::to_string(s.samplers.size()) + "}";
        };

        for (const Program& p : programs)
        {
            for (size_t vi = 0; vi < p.variants.size(); ++vi)
            {
                const Variant& v = p.variants[vi];
                for (int st = 0; st < 2; ++st)
                {
                    const Stage& s = st ? v.fs : v.vs;
                    std::string pre = p.name + "_" + std::to_string(vi) + (st ? "_fs" : "_vs");
                    const unsigned char* data = reinterpret_cast<const unsigned char*>(s.spirv.data());
                    size_t size = s.spirv.size() * 4;
                    // SDL reads SPIR-V as 32-bit words
                    out.push_back("    alignas(4) const unsigned char " + pre + "_spirv[] = {");
                    for (size_t j = 0; j < size; j += 40)
                    {
                        std::string line = "        ";
                        for (size_t k = j; k < std::min(size, j + 40); ++k)
                            line += (k > j ? "," : "") + std::to_string(data[k]);
                        out.push_back(line + ",");
                    }
                    out.push_back("    };");
                    out.push_back("    const char " + pre + "_msl[] = R\"msl(" + s.msl + ")msl\";");
                    if (!s.uniforms.empty())
                    {
                        out.push_back("    const ShaderUniformDesc " + pre + "_uniforms[] = {");
                        for (auto& u : s.uniforms)
                            out.push_back("        {" + cString(u.name) + ", " + std::to_string(u.offset) + ", " + std::to_string(u.stride) + ", " + std::to_string(u.count) + "},");
                        out.push_back("    };");
                    }
                    if (!s.samplers.empty())
                    {
                        out.push_back("    const ShaderSamplerDesc " + pre + "_samplers[] = {");
                        for (auto& u : s.samplers)
                            out.push_back("        {" + cString(u.name) + ", " + std::to_string(u.index) + "},");
                        out.push_back("    };");
                    }
                }
                if (!v.vs.inputs.empty())
                {
                    out.push_back("    const ShaderInputDesc " + p.name + "_" + std::to_string(vi) + "_inputs[] = {");
                    for (auto& i : v.vs.inputs)
                        out.push_back("        {" + cString(i.name) + ", " + std::to_string(i.index) + "},");
                    out.push_back("    };");
                }
            }

            out.push_back("    const ShaderVariantDesc " + p.name + "_variants[] = {");
            for (size_t vi = 0; vi < p.variants.size(); ++vi)
            {
                const Variant& v = p.variants[vi];
                std::string pre = p.name + "_" + std::to_string(vi);
                out.push_back("        {" + stageDesc(pre + "_vs", v.vs) + ", " + stageDesc(pre + "_fs", v.fs) + ", " +
                              (v.vs.inputs.empty() ? "0" : pre + "_inputs") + ", " + std::to_string(v.vs.inputs.size()) + "},");
            }
            out.push_back("    };");
        }
        out.push_back("}");
        out.push_back("");
        out.push_back("extern const ShaderProgramDesc " + symbol + "_shaders[] =");
        out.push_back("{");
        for (const Program& p : programs)
            out.push_back("    {" + cString(p.name) + ", " + std::to_string(p.flags) + ", " + p.name + "_variants},");
        out.push_back("};");
        out.push_back("");
        out.push_back("extern const int " + symbol + "_shaders_count = " + std::to_string(programs.size()) + ";");

        std::string cpp;
        for (auto& l : out)
            cpp += l + "\n";
        return hydrogenWriteFile(base.string() + ".cpp", cpp);
    }
}

bool hydrogenShaders(const fs::path& manifest)
{
    try
    {
        std::string text = readText(manifest);
        JsonDocument doc;
        std::string error;
        if (!doc.parse(text.data(), text.size(), &error))
            throw std::runtime_error(manifest.string() + ": " + error);
        JsonValue cfg = doc.root();
        fs::path base = fs::absolute(manifest).parent_path();

        glslang::InitializeProcess();
        std::vector<Program> programs;
        JsonValue list = cfg["programs"];
        for (size_t i = 0; i < list.size(); ++i)
        {
            programs.push_back(buildProgram(base, list.memberName(i), list.member(i)));
            printf("%s: %d variant(s)\n", programs.back().name.c_str(), (int)programs.back().variants.size());
        }
        glslang::FinalizeProcess();

        fs::path out = (base / cfg["output"].asString()).lexically_normal();
        std::string include = cfg["include"].asString("hydrogen/core/ShaderData.h");
        if (!writeOutput(out, cfg["symbol"].asString(), include, programs))
            throw std::runtime_error("can't write " + out.string());
        printf("wrote %s\n", out.string().c_str());
        return true;
    }
    catch (const std::exception& e)
    {
        fprintf(stderr, "%s\n", e.what());
        return false;
    }
}
