// hydrogen: the engine's command line tool, built with the engine.
//
//   hydrogen atlas <list.json>...                 pack the atlases of resource lists ahead of time
//   hydrogen embed <folder> <out.cpp> <symbol>    compile a folder into C++ (hydrogen::file::EmbeddedFile)
//   hydrogen new <folder>                         start a game project
//   hydrogen shaders <shaders.json>...            compile shaders for every GPU API (shaders.cpp)
#include "hydrogen/Image.h"
#include "hydrogen/core/ImageData.h"
#include "hydrogen/json/JsonValue.h"
#include "hydrogen/res/Resource.h"
#include "hydrogen/utils/AtlasPacker.h"
#include "hydrogen/utils/stringUtils.h"
#include <SDL3/SDL_filesystem.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STBIW_WINDOWS_UTF8
#include "stb_image_write.h"

#include <algorithm>
#include <ctype.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdio.h>
#include <string>
#include <vector>

using namespace hydrogen;
namespace fs = std::filesystem;

bool hydrogenShaders(const fs::path& manifest);
bool hydrogenWriteFile(const fs::path& path, const std::string& text);

namespace
{
    bool readFile(const fs::path& path, std::vector<char>& data)
    {
        std::ifstream f(path, std::ios::binary);
        if (!f)
            return false;
        data.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        return true;
    }

    // writes only when the content changed, so builds that depend on the file don't rerun
    bool writeFile(const fs::path& path, const std::string& text)
    {
        std::vector<char> old;
        if (readFile(path, old) && std::string(old.begin(), old.end()) == text)
            return true;
        std::ofstream f(path, std::ios::binary);
        f << text;
        return (bool)f;
    }

    std::string quote(const std::string& s)
    {
        std::string r = "\"";
        for (char c : s)
        {
            if (c == '"' || c == '\\')
                r += '\\';
            r += c;
        }
        return r + "\"";
    }

    std::string base64(const unsigned char* data, size_t size)
    {
        static const char* abc = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        std::string r;
        for (size_t i = 0; i < size; i += 3)
        {
            unsigned int v = data[i] << 16;
            if (i + 1 < size) v |= data[i + 1] << 8;
            if (i + 2 < size) v |= data[i + 2];
            r += abc[(v >> 18) & 63];
            r += abc[(v >> 12) & 63];
            r += i + 1 < size ? abc[(v >> 6) & 63] : '=';
            r += i + 2 < size ? abc[v & 63] : '=';
        }
        return r;
    }

    std::string rect(const Rect& r)
    {
        char s[128];
        snprintf(s, sizeof(s), "{\"x\": %d, \"y\": %d, \"w\": %d, \"h\": %d}", r.pos.x, r.pos.y, r.size.x, r.size.y);
        return s;
    }

    // ---- atlas

    bool atlasList(const fs::path& listPath)
    {
        std::vector<char> data;
        if (!readFile(listPath, data))
        {
            fprintf(stderr, "can't read %s\n", listPath.string().c_str());
            return false;
        }
        JsonDocument doc;
        std::string error;
        if (!doc.parse(data.data(), data.size(), &error))
        {
            fprintf(stderr, "%s: %s\n", listPath.string().c_str(), error.c_str());
            return false;
        }

        fs::path listFolder = listPath.parent_path();
        fs::path out = listFolder / (listPath.filename().string() + ".atlas");
        fs::remove_all(out);

        int index = -1;
        int written = 0;
        for (JsonValue entry : doc.root()["resources"])
        {
            ++index;
            if (entry["type"].asString() != "atlas" || !entry["images"].isArray())
                continue;

            std::string folder = entry["folder"].asString();
            AtlasPacker::Options opt;
            opt.width = entry["width"].asInt(2048);
            opt.height = entry["height"].asInt(2048);
            opt.format = TF_R8G8B8A8;
            opt.premultiply = false;
            opt.hitTest = entry["hit_test"].asBool(true);

            AtlasPacker packer;
            packer.pack(entry["images"], [&](const std::string& file)
            {
                return (listFolder / folder / file).lexically_normal().string();
            }, opt);

            fs::create_directories(out);

            // pages
            std::vector<std::string> pageFiles;
            for (size_t p = 0; p < packer.pages.size(); ++p)
            {
                std::string name = std::to_string(index) + "_" + std::to_string(p) + ".png";
                ImageData im = packer.pages[p]->lock();
                stbi_write_png_compression_level = 9;
                if (!stbi_write_png((out / name).string().c_str(), im.w, im.h, 4, im.data, im.pitch))
                {
                    fprintf(stderr, "can't write %s\n", (out / name).string().c_str());
                    return false;
                }
                pageFiles.push_back(name);
            }

            // frames, one list per page, in order; tags name the animations in the order of "images"
            std::vector<std::string> frames(packer.pages.size());
            std::string tags;
            int frameIndex = 0;
            for (const AtlasPacker::Packed& packed : packer.images)
            {
                if (packed.file.empty() || packed.frames.empty())
                    continue;
                std::string base = path::extractBaseFileName(packed.file);
                std::string id = Resource::extractID(packed.image, packed.file, "");
                int from = frameIndex;
                for (size_t n = 0; n < packed.frames.size(); ++n, ++frameIndex)
                {
                    const AtlasPacker::Frame& fr = packed.frames[n];
                    bool trimmed = fr.offset != Point(0, 0) || fr.rect.size != packed.frameSize;
                    std::string f = "        {\"filename\": " + quote(base + "_" + std::to_string(n)) +
                                    ", \"frame\": " + rect(fr.rect) +
                                    ", \"rotated\": false, \"trimmed\": " + (trimmed ? "true" : "false") +
                                    ", \"spriteSourceSize\": " + rect(Rect(fr.offset, fr.rect.size)) +
                                    ", \"sourceSize\": {\"w\": " + std::to_string(packed.frameSize.x) + ", \"h\": " + std::to_string(packed.frameSize.y) + "}";
                    if (fr.hitTest >= 0)
                        f += ", \"hitTest\": " + quote(base64(&packer.hitTest[fr.hitTest], (size_t)fr.mask.pitch * fr.mask.h));
                    f += "}";
                    std::string& list = frames[fr.page];
                    list += (list.empty() ? "" : ",\n") + f;
                }
                tags += std::string(tags.empty() ? "" : ",\n") + "        {\"name\": " + quote(id) +
                        ", \"from\": " + std::to_string(from) + ", \"to\": " + std::to_string(frameIndex - 1) +
                        ", \"direction\": \"forward\", \"columns\": " + std::to_string(packed.columns) + "}";
            }

            std::string meta = "\"app\": \"hydrogen atlas\", \"version\": \"1\", \"format\": \"RGBA8888\", \"scale\": \"1\",\n"
                               "    \"frameTags\": [\n" + tags + "\n    ]";
            std::string json;
            auto size = [&](size_t p)
            {
                return "{\"w\": " + std::to_string(packer.pages[p]->getWidth()) + ", \"h\": " + std::to_string(packer.pages[p]->getHeight()) + "}";
            };
            if (packer.pages.size() == 1)
            {
                json = "{\n    \"frames\": [\n" + frames[0] + "\n    ],\n    \"meta\": {" + meta +
                       ",\n    \"image\": " + quote(pageFiles[0]) + ", \"size\": " + size(0) + "}\n}\n";
            }
            else
            {
                // Phaser 3's multi-atlas
                json = "{\n    \"textures\": [\n";
                for (size_t p = 0; p < packer.pages.size(); ++p)
                    json += std::string(p ? ",\n" : "") + "    {\"image\": " + quote(pageFiles[p]) + ", \"format\": \"RGBA8888\", \"size\": " + size(p) +
                            ", \"scale\": 1, \"frames\": [\n" + frames[p] + "\n    ]}";
                json += "\n    ],\n    \"meta\": {" + meta + "}\n}\n";
            }
            writeFile(out / (std::to_string(index) + ".json"), json);
            printf("%s: atlas %d, %d page(s)\n", out.string().c_str(), index, (int)packer.pages.size());
            ++written;
        }
        if (!written)
            printf("%s: no atlases with \"images\"\n", listPath.string().c_str());
        return true;
    }

    // ---- embed

    bool embed(const fs::path& folder, const fs::path& output, const std::string& symbol, const std::string& include)
    {
        std::vector<std::pair<std::string, fs::path>> files;
        for (auto& e : fs::recursive_directory_iterator(folder))
        {
            if (!e.is_regular_file() || e.path().filename().string()[0] == '.')
                continue;
            files.push_back(std::make_pair(fs::relative(e.path(), folder).generic_string(), e.path()));
        }
        std::sort(files.begin(), files.end());

        fs::path base = output;
        base.replace_extension();
        std::string header = base.filename().string() + ".h";

        std::string h = "// Generated by hydrogen embed, do not edit.\n#pragma once\n#include \"" + include + "\"\n\n"
                        "extern const hydrogen::file::EmbeddedFile " + symbol + "_files[];\n"
                        "extern const int " + symbol + "_files_count;\n";

        std::ostringstream cpp;
        cpp << "// Generated by hydrogen embed, do not edit.\n#include \"" << header << "\"\n\nnamespace\n{\n";
        for (size_t i = 0; i < files.size(); ++i)
        {
            std::vector<char> data;
            if (!readFile(files[i].second, data))
            {
                fprintf(stderr, "can't read %s\n", files[i].second.string().c_str());
                return false;
            }
            cpp << "    // " << files[i].first << "\n    const unsigned char f" << i << "[] = {\n";
            for (size_t j = 0; j < data.size(); j += 40)
            {
                cpp << "        ";
                for (size_t k = j; k < std::min(data.size(), j + 40); ++k)
                    cpp << (int)(unsigned char)data[k] << ",";
                cpp << "\n";
            }
            cpp << "    };\n";
        }
        cpp << "}\n\nextern const hydrogen::file::EmbeddedFile " << symbol << "_files[] =\n{\n";
        for (size_t i = 0; i < files.size(); ++i)
            cpp << "    {" << quote(files[i].first) << ", f" << i << ", sizeof(f" << i << ")},\n";
        cpp << "};\n\nextern const int " << symbol << "_files_count = " << files.size() << ";\n";

        if (!writeFile(base.string() + ".h", h) || !writeFile(base.string() + ".cpp", cpp.str()))
        {
            fprintf(stderr, "can't write %s\n", base.string().c_str());
            return false;
        }
        printf("%s.cpp: %d files\n", base.string().c_str(), (int)files.size());
        return true;
    }

    // ---- new

    std::string replaceAll(std::string s, const std::string& what, const std::string& with)
    {
        for (size_t p = s.find(what); p != std::string::npos; p = s.find(what, p + with.size()))
            s.replace(p, what.size(), with);
        return s;
    }

    bool newProject(const fs::path& folder, std::string name)
    {
        // an installed SDK: <prefix>/bin/hydrogen and <prefix>/share/hydrogen/template, and the project
        // uses that prefix; else the engine source tree this tool was built in
        const char* base = SDL_GetBasePath();
        fs::path prefix = base ? fs::path(base).parent_path().parent_path() : fs::path();
        fs::path root, templ;
        if (!prefix.empty() && fs::exists(prefix / "share" / "hydrogen" / "template" / "CMakeLists.txt"))
        {
            root = fs::weakly_canonical(prefix);
            templ = root / "share" / "hydrogen" / "template";
        }
        else
        {
            root = HYDROGEN_ROOT;
            templ = root / "tools" / "hydrogen" / "template";
        }
        fs::path art = root / "examples" / "HelloWorld" / "data";
        if (!fs::exists(templ / "CMakeLists.txt"))
        {
            fprintf(stderr, "can't find the project template in %s\n", templ.string().c_str());
            return false;
        }
        if (fs::exists(folder) && !fs::is_empty(folder))
        {
            fprintf(stderr, "%s is not empty\n", folder.string().c_str());
            return false;
        }

        if (name.empty())
            name = fs::absolute(folder).lexically_normal().filename().string();
        if (name.empty())
            name = fs::absolute(folder).lexically_normal().parent_path().filename().string();
        // a name CMake and the compilers take as it is
        for (char& c : name)
            if (!isalnum((unsigned char)c) && c != '_')
                c = '_';
        if (name.empty() || isdigit((unsigned char)name[0]))
            name = "Game" + name;

        for (auto& e : fs::recursive_directory_iterator(templ))
        {
            if (!e.is_regular_file())
                continue;
            fs::path rel = fs::relative(e.path(), templ);
            if (rel == "gitignore")
                rel = ".gitignore";
            std::vector<char> data;
            readFile(e.path(), data);
            std::string text(data.begin(), data.end());
            std::string ext = rel.extension().string();
            if (ext != ".png" && ext != ".jpg" && ext != ".webp")
            {
                text = replaceAll(text, "@NAME@", name);
                text = replaceAll(text, "@HYDROGEN_DIR@", root.generic_string());
            }
            fs::create_directories((folder / rel).parent_path());
            if (!writeFile(folder / rel, text))
            {
                fprintf(stderr, "can't write %s\n", (folder / rel).string().c_str());
                return false;
            }
        }
        // the template's art: in an SDK it is part of the template, in the source tree it's HelloWorld's
        if (!fs::exists(templ / "data" / "images"))
            for (const char* sub : {"images", "fonts"})
                fs::copy(art / sub, folder / "data" / sub, fs::copy_options::recursive);

        std::string f = folder.string();
        if (f.find(' ') != std::string::npos)
            f = "\"" + f + "\"";
        printf("created %s (%s)\n\n"
               "  cmake -S %s -B %s/build\n"
               "  cmake --build %s/build\n"
               "  cd %s && cd data && ../build/%s\n", f.c_str(), name.c_str(), f.c_str(), f.c_str(), f.c_str(), f.c_str(), name.c_str());
        return true;
    }

}

bool hydrogenWriteFile(const fs::path& path, const std::string& text)
{
    return writeFile(path, text);
}

namespace
{
    int usage()
    {
        fprintf(stderr,
                "usage:\n"
                "  hydrogen atlas <list.json>...\n"
                "      packs the atlases of resource lists into <list>.atlas/ next to each list:\n"
                "      <entry index>.json (TexturePacker's JSON format) and its PNG pages\n"
                "  hydrogen embed <folder> <output.cpp> <symbol> [--include <header>]\n"
                "      compiles the files of a folder into <output>.cpp and .h\n"
                "  hydrogen new <folder> [--name <name>]\n"
                "      starts a game project: CMakeLists.txt, src/main.cpp and data/res.json\n"
                "  hydrogen shaders <shaders.json>...\n"
                "      compiles the GLSL programs a manifest lists to SPIR-V, MSL and HLSL, into C++\n");
        return 2;
    }
}

int main(int argc, char** argv)
{
    std::vector<std::string> args(argv + 1, argv + argc);
    if (args.empty())
        return usage();

    if (args[0] == "atlas" && args.size() >= 2)
    {
        bool ok = true;
        for (size_t i = 1; i < args.size(); ++i)
            ok = atlasList(args[i]) && ok;
        return ok ? 0 : 1;
    }

    if (args[0] == "embed" && args.size() >= 4)
    {
        std::string include = "hydrogen/core/MemoryFileSystem.h";
        for (size_t i = 4; i + 1 < args.size(); ++i)
            if (args[i] == "--include")
                include = args[i + 1];
        return embed(args[1], args[2], args[3], include) ? 0 : 1;
    }

    if (args[0] == "shaders" && args.size() >= 2)
    {
        bool ok = true;
        for (size_t i = 1; i < args.size(); ++i)
            ok = hydrogenShaders(args[i]) && ok;
        return ok ? 0 : 1;
    }

    if (args[0] == "new" && args.size() >= 2)
    {
        std::string name;
        for (size_t i = 2; i + 1 < args.size(); ++i)
            if (args[i] == "--name")
                name = args[i + 1];
        return newProject(args[1], name) ? 0 : 1;
    }

    return usage();
}
