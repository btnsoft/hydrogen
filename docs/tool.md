# The hydrogen tool

One program does the work around a game. It comes in the SDK's `bin` folder; from the source tree, build it with `cmake --build <build folder> --target hydrogen`.

- `hydrogen atlas data/res.json` packs the atlases of a list ahead of time, so loading doesn't have to. It writes `data/res.json.atlas/<entry>.json`, in TexturePacker's JSON format, with its PNG pages; `loadFile` uses them when they are there. Delete the folder to go back to packing at load time.
- `hydrogen new <folder>` starts a game project: `CMakeLists.txt`, `src/main.cpp` and `data/res.json`, with the art of HelloWorld. The project builds against this copy of the engine, or fetches it from GitHub when the copy isn't there. On Android: `./gradlew installDebug -Pgame=<folder>` from `platform/android`.
- `hydrogen shaders <shaders.json>` compiles shaders, see [Shaders](#shaders).
- `hydrogen embed <folder> <output.cpp> <symbol>` compiles a folder into C++, to load from memory with `file::MemoryFileSystem`.

The data compiled into the engine (the debug panel's images and fonts) is rebuilt with `cmake --build <build folder> --target hydrogen_system_data`.

## Shaders

Shaders are written in GLSL ES 1.00 style (`attribute`, `varying`, `texture2D`, `gl_FragColor`, plain uniforms). `hydrogen shaders` compiles every program listed in a `shaders.json` to SPIR-V, MSL and HLSL, with a table of uniforms, samplers and vertex inputs, into a C++ source file:

```sh
hydrogen shaders examples/Demo/shaders/shaders.json
```

It uses [glslang](https://github.com/KhronosGroup/glslang) and [SPIRV-Cross](https://github.com/KhronosGroup/SPIRV-Cross), which the first build of the tool downloads into `tools/hydrogen/third_party/` (pinned versions, SHA-256 checked). The engine's own shaders are rebuilt with `cmake --build <build folder> --target hydrogen_shaders`.

The generated files are committed, so these tools are only needed when a shader changes. The HLSL goes to a `<name>_hlsl` folder next to the generated source, and Windows builds compile it to DXIL; apps get this for every `*_shaders.cpp` they list in `hydrogen_add_app`. Register your own programs with `ShaderProgram::addShaders` and use them with `UberShaderProgram::init("name")` or `ShaderProgram::create("name")`; see `examples/Demo/shaders`. Uniforms are set by name with `IVideoDriver::setUniform`.

