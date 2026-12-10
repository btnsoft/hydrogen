#!/usr/bin/env python3
"""Compile Hydrogen shaders ahead of time for the SDL3 GPU renderer.

usage: compile_shaders.py <shaders.json>

Shaders are written in the GLSL ES 1.00 style Oxygine always used (attribute,
varying, texture2D, gl_FragColor, plain uniforms). For every program and every
combination of its flags this script:

  1. preprocesses the sources with the program's defines (glslangValidator -E)
  2. rewrites them as Vulkan GLSL 4.50 following SDL's resource layout:
     vertex samplers in set 0 and uniforms in set 1, fragment samplers in set 2
     and uniforms in set 3; plain uniforms are gathered into one uniform block
  3. flips clip-space Y in the vertex shader, so rendered images are stored
     bottom row first, exactly as OpenGL stores them
  4. compiles SPIR-V (glslangValidator), MSL and HLSL (spirv-cross); the HLSL goes to
     <output>_hlsl/ and is compiled to DXIL by the Windows build (hydrogen_add_shaders)
  5. reads back reflection (spirv-cross --reflect) so uniforms keep being set by name

The result is a C++ source file with everything embedded, so the engine needs
no shader compiler at runtime.

shaders.json:
{
  "output": "path/to/generated.cpp",     # relative to the json file; a .h is written next to it
  "symbol": "system",                    # generated names: <symbol>_shaders, <symbol>_shaders_count
  "include": "oxygine/core/ShaderData.h",
  "programs": {
    "name": {
      "vs": ["file.glsl", ...],          # concatenated in order
      "fs": ["file.glsl", ...],
      "defines": ["A", "B 1"],           # both stages
      "vs_defines": [...], "fs_defines": [...],
      "flags": ["FLAG0", "FLAG1"]        # variant i defines FLAGk when bit k of i is set
    }
  }
}
"""
import json
import os
import re
import subprocess
import sys
import tempfile

GLSLANG = os.environ.get("GLSLANG", "glslangValidator")
SPIRV_CROSS = os.environ.get("SPIRV_CROSS", "spirv-cross")

SAMPLER_TYPES = ("sampler2D",)
DECL = re.compile(r"\b(uniform|attribute|varying)\s+(\w+)\s+(\w+)\s*(\[\s*\d+\s*\])?\s*;")


def run(args, input_text=None):
    r = subprocess.run(args, input=input_text, capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError("%s failed:\n%s%s" % (" ".join(args), r.stdout, r.stderr))
    return r.stdout


def preprocess(text, stage, tmp):
    path = os.path.join(tmp, "pre." + stage)
    with open(path, "w") as f:
        f.write(text)
    out = run([GLSLANG, "-E", "-S", stage, path])
    out = re.sub(r"^\s*#\s*(version|line|extension)\b.*$", "", out, flags=re.M)
    out = re.sub(r"^\s*precision\s+\w+\s+\w+\s*;", "", out, flags=re.M)
    out = re.sub(r"\b(lowp|mediump|highp)\b", "", out)
    return out


def used(text, name):
    return len(re.findall(r"\b%s\b" % re.escape(name), text)) > 1


def declarations(text):
    return [(m.group(1), m.group(2), m.group(3), m.group(4) or "") for m in DECL.finditer(text)]


def rewrite(text, stage, varyings):
    """returns vulkan glsl text"""
    sampler_set, uniform_set = (0, 1) if stage == "vert" else (2, 3)
    block = []
    samplers = 0
    attributes = 0
    first_uniform = [None]

    def repl(m):
        kind, typ, name, arr = m.group(1), m.group(2), m.group(3), m.group(4) or ""
        if kind == "uniform":
            if typ in SAMPLER_TYPES:
                if not used(text, name):
                    return ""
                nonlocal samplers
                s = "layout(set=%d, binding=%d) uniform %s %s%s;" % (sampler_set, samplers, typ, name, arr)
                samplers += 1
                return s
            if used(text, name):
                block.append("    %s %s%s;" % (typ, name, arr))
                if first_uniform[0] is None:
                    first_uniform[0] = True
                    return "@@UNIFORM_BLOCK@@"
            return ""
        if kind == "attribute":
            nonlocal attributes
            s = "layout(location=%d) in %s %s%s;" % (attributes, typ, name, arr)
            attributes += 1
            return s
        # varying
        loc = varyings[name]
        return "layout(location=%d) %s %s %s%s;" % (loc, "out" if stage == "vert" else "in", typ, name, arr)

    body = DECL.sub(repl, text)
    if block:
        ub = "layout(set=%d, binding=0, std140) uniform ox_uniforms\n{\n%s\n};" % (uniform_set, "\n".join(block))
        body = body.replace("@@UNIFORM_BLOCK@@", ub, 1)
    body = re.sub(r"\btexture2D\s*\(", "texture(", body)

    head = "#version 450\n"
    if stage == "frag":
        head += "layout(location=0) out vec4 ox_FragColor;\n"
        body = re.sub(r"\bgl_FragColor\b", "ox_FragColor", body)
    else:
        body = re.sub(r"\bvoid\s+main\s*\(\s*(void)?\s*\)", "void ox_main()", body)
        # flip Y like OpenGL stores images; depth is unused, so keep z inside every API's clip range
        body += "\nvoid main()\n{\n    ox_main();\n    gl_Position.y = -gl_Position.y;\n    gl_Position.z = 0.0;\n}\n"
    return head + body


def reflect(spv):
    data = json.loads(run([SPIRV_CROSS, spv, "--reflect"]))
    types = data.get("types", {})
    uniforms = []
    block_size = 0
    for ubo in data.get("ubos", []):
        block_size = ubo["block_size"]
        for m in types[ubo["type"]]["members"]:
            count = m["array"][0] if m.get("array") else 1
            uniforms.append({
                "name": m["name"],
                "offset": m["offset"],
                "stride": m.get("array_stride", 0),
                "count": count,
            })
    samplers = [{"name": t["name"], "binding": t["binding"]} for t in data.get("textures", [])]
    samplers.sort(key=lambda s: s["binding"])
    inputs = [{"name": i["name"], "location": i["location"]} for i in data.get("inputs", [])]
    entry = data["entryPoints"][0]["name"]
    return uniforms, block_size, samplers, inputs, entry


def compile_stage(glsl, stage, tmp, tag):
    src = os.path.join(tmp, tag + "." + stage)
    spv = src + ".spv"
    with open(src, "w") as f:
        f.write(glsl)
    try:
        run([GLSLANG, "-V", "--target-env", "vulkan1.0", "-S", stage, "-o", spv, src])
    except RuntimeError as e:
        numbered = "\n".join("%4d  %s" % (i + 1, l) for i, l in enumerate(glsl.split("\n")))
        raise RuntimeError("%s\n%s" % (e, numbered))
    msl = run([SPIRV_CROSS, spv, "--msl", "--msl-version", "20100", "--msl-decoration-binding"])
    # SPIRV-Cross maps descriptor set n to register space n and locations to TEXCOORDn: SDL's Direct3D 12 layout
    hlsl = run([SPIRV_CROSS, spv, "--hlsl", "--shader-model", "60"])
    uniforms, block_size, samplers, inputs, entry = reflect(spv)
    if stage == "vert" and samplers:
        # the renderer binds fragment samplers only
        raise RuntimeError("%s: vertex shaders can't sample textures (%s)" % (tag, ", ".join(s["name"] for s in samplers)))
    return {
        "spirv": open(spv, "rb").read(),
        "msl": msl,
        "hlsl": hlsl,
        "uniforms": uniforms,
        "block_size": block_size,
        "samplers": samplers,
        "inputs": inputs,
    }


def build_program(base, name, prog, tmp):
    def load(files):
        return "".join(open(os.path.join(base, f)).read().replace("\r\n", "\n") + "\n" for f in files)

    vs_src = load(prog["vs"])
    fs_src = load(prog["fs"])
    flags = prog.get("flags", [])
    variants = []
    for v in range(1 << len(flags)):
        defines = list(prog.get("defines", []))
        defines += [f for i, f in enumerate(flags) if v & (1 << i)]

        def head(extra):
            return "#version 450\n" + "".join("#define %s\n" % d for d in defines + extra)

        vs = preprocess(head(prog.get("vs_defines", [])) + vs_src, "vert", tmp)
        fs = preprocess(head(prog.get("fs_defines", [])) + fs_src, "frag", tmp)

        # varying locations are matched by name across the two stages
        varyings = {}
        for text in (vs, fs):
            for kind, typ, vname, arr in declarations(text):
                if kind == "varying" and vname not in varyings:
                    varyings[vname] = len(varyings)

        tag = "%s_%d" % (name, v)
        variants.append({
            "vs": compile_stage(rewrite(vs, "vert", varyings), "vert", tmp, tag),
            "fs": compile_stage(rewrite(fs, "frag", varyings), "frag", tmp, tag),
        })
    return {"name": name, "flags": flags, "variants": variants}


def c_string(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def write_output(path, symbol, include, programs):
    base = os.path.splitext(path)[0]
    header = os.path.basename(base) + ".h"
    with open(base + ".h", "w", newline="\n") as h:
        h.write("// Generated by tools/compile_shaders.py, do not edit.\n#pragma once\n")
        h.write('#include "%s"\n\n' % include)
        h.write("extern const oxygine::ShaderProgramDesc %s_shaders[];\n" % symbol)
        h.write("extern const int %s_shaders_count;\n" % symbol)

    # HLSL for the Windows build, which compiles each file to DXIL (named after the file)
    hlsl_dir = base + "_hlsl"
    os.makedirs(hlsl_dir, exist_ok=True)
    for f in os.listdir(hlsl_dir):
        if f.endswith(".hlsl"):
            os.remove(os.path.join(hlsl_dir, f))
    dxil = []
    for p in programs:
        for vi, v in enumerate(p["variants"]):
            for st in ("vs", "fs"):
                name = "%s_%s_%d_%s" % (symbol, p["name"], vi, st)
                with open(os.path.join(hlsl_dir, name + ".hlsl"), "w", newline="\n") as f:
                    f.write(v[st]["hlsl"])
                dxil.append(name)

    out = ["// Generated by tools/compile_shaders.py, do not edit.",
           '#include "%s"' % header, "",
           "#ifdef HYDROGEN_DXIL"]
    out += ['#include "%s.h"' % n for n in dxil]
    out += ["#define OX_DXIL(name) name, sizeof(name)",
            "#else",
            "#define OX_DXIL(name) 0, 0",
            "#endif", "", "using namespace oxygine;", "", "namespace", "{"]
    for p in programs:
        for vi, v in enumerate(p["variants"]):
            for st in ("vs", "fs"):
                s = v[st]
                pre = "%s_%d_%s" % (p["name"], vi, st)
                data = s["spirv"]
                # SDL reads SPIR-V as 32-bit words
                out.append("    alignas(4) const unsigned char %s_spirv[] = {" % pre)
                for j in range(0, len(data), 40):
                    out.append("        " + ",".join(str(b) for b in data[j:j + 40]) + ",")
                out.append("    };")
                out.append('    const char %s_msl[] = R"msl(%s)msl";' % (pre, s["msl"]))
                if s["uniforms"]:
                    out.append("    const ShaderUniformDesc %s_uniforms[] = {" % pre)
                    for u in s["uniforms"]:
                        out.append("        {%s, %d, %d, %d}," % (c_string(u["name"]), u["offset"], u["stride"], u["count"]))
                    out.append("    };")
                if s["samplers"]:
                    out.append("    const ShaderSamplerDesc %s_samplers[] = {" % pre)
                    for u in s["samplers"]:
                        out.append("        {%s, %d}," % (c_string(u["name"]), u["binding"]))
                    out.append("    };")
            ins = v["vs"]["inputs"]
            if ins:
                out.append("    const ShaderInputDesc %s_%d_inputs[] = {" % (p["name"], vi))
                for i in ins:
                    out.append("        {%s, %d}," % (c_string(i["name"]), i["location"]))
                out.append("    };")

        def stage(pre, s):
            return "{%s_spirv, sizeof(%s_spirv), %s_msl, sizeof(%s_msl) - 1, OX_DXIL(%s_%s), %s, %d, %d, %s, %d}" % (
                pre, pre, pre, pre, symbol, pre,
                (pre + "_uniforms") if s["uniforms"] else "0", len(s["uniforms"]), s["block_size"],
                (pre + "_samplers") if s["samplers"] else "0", len(s["samplers"]))

        out.append("    const ShaderVariantDesc %s_variants[] = {" % p["name"])
        for vi, v in enumerate(p["variants"]):
            pre = "%s_%d" % (p["name"], vi)
            ins = v["vs"]["inputs"]
            out.append("        {%s, %s, %s, %d}," % (
                stage(pre + "_vs", v["vs"]), stage(pre + "_fs", v["fs"]),
                (pre + "_inputs") if ins else "0", len(ins)))
        out.append("    };")
    out.append("}")
    out.append("")
    out.append("extern const ShaderProgramDesc %s_shaders[] =" % symbol)
    out.append("{")
    for p in programs:
        out.append("    {%s, %d, %s_variants}," % (c_string(p["name"]), len(p["flags"]), p["name"]))
    out.append("};")
    out.append("")
    out.append("extern const int %s_shaders_count = %d;" % (symbol, len(programs)))
    with open(base + ".cpp", "w", newline="\n") as f:
        f.write("\n".join(out) + "\n")


def main():
    manifest = sys.argv[1]
    base = os.path.dirname(os.path.abspath(manifest))
    cfg = json.load(open(manifest))
    programs = []
    with tempfile.TemporaryDirectory() as tmp:
        for name, prog in cfg["programs"].items():
            programs.append(build_program(base, name, prog, tmp))
            print("%s: %d variant(s)" % (name, len(programs[-1]["variants"])))
    out = os.path.join(base, cfg["output"])
    write_output(out, cfg["symbol"], cfg.get("include", "oxygine/core/ShaderData.h"), programs)
    print("wrote", os.path.normpath(out))


if __name__ == "__main__":
    main()
