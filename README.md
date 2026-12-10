<p align="center"><img src="assets/logo.webp" alt="Hydrogen" width="320"></p>

# Hydrogen

Hydrogen is a 2D game framework in C++. It is based on [Oxygine](https://github.com/oxygine/oxygine-framework), a scene-graph engine (actors, tweens, sprite atlases, bitmap fonts) whose development stopped in 2019.

The goal is to keep Oxygine's design and bring the rest up to date:

- **SDL3** for windows, input, audio and the GPU (Metal, Vulkan) through SDL's GPU API
- **No prebuilt binaries** and as few dependencies as possible
- **C++20** and **CMake only**

## Status

Work in progress. Each step lands as its own commit and is checked by running the examples and comparing screenshots.

| Dependency | Used for | Plan | Status |
|---|---|---|---|
| SDL2 | windows, events, input | move to SDL3 | done |
| OpenGL / GLES2 | rendering | replace with the SDL3 GPU API, then remove | done |
| libpng, libjpeg | image loading | replace with stb_image | done |
| zlib + minizip | reading files from zip archives | remove; embed the built-in data directly | done |
| pthread | threads, resource loader | use std::thread | done |
| libcurl | HTTP requests | remove | done |

Target platforms: **macOS, Windows, iOS and Android**. The old per-platform projects (ndk-build, Xcode, Visual Studio) and the Emscripten and Marmalade ports are removed; everything builds with CMake (driven by Gradle on Android).

## Building

You need CMake 3.24 or newer, a C++20 compiler and SDL3 (3.2 or newer). Nothing else: images are loaded with stb_image (included), and shaders come precompiled (see [Shaders](#shaders)).

Every example has a CMake project in `proj.cmake` that builds the engine along with it. Run the example from its `data` folder so it finds its resources.

### macOS

```sh
brew install cmake sdl3
cmake -S examples/HelloWorld/proj.cmake -B build/HelloWorld
cmake --build build/HelloWorld
cd examples/HelloWorld/data && ../../../build/HelloWorld/HelloWorld
```

Renders with Metal. The other examples (`Match3`, `Demo`, `DemoBox2D`, `Game/part1` to `part5`) build the same way.

### Windows

Not tested yet. The renderer will use Vulkan, so the machine needs a GPU driver with Vulkan support; Direct3D 12 needs DXIL shaders, which the shader compiler does not produce yet.

### Android

Renders with Vulkan; the device needs Android 7 or later with a Vulkan driver. Requires JDK 17, the Android SDK (platform 36) and NDK 30, and CMake 3.24+ (set `cmake.dir` in `local.properties` if it is not the SDK's own).

```sh
cd platform/android
./gradlew installDebug -Pexample=Match3
```

`-Pexample` picks the example to package (`HelloWorld` by default; `Game/part5` style paths work too). Its `data` folder becomes the APK's assets. SDL is built from source along with the app: the first build downloads the release into `platform/android/sdl/` and checks its SHA-256, or `-Psdl=/path/to/SDL` uses an existing tree. Point Gradle at the SDK with `ANDROID_HOME` or a `local.properties` file (`sdk.dir=...`).

On phones the game fills the screen; the window size given to `core::init` only picks the orientation (wider than tall locks to landscape).

### iOS

Not set up yet. It will use SDL3's Xcode template and render with Metal.

## Shaders

Shaders are compiled when you build your game, not when it runs: the engine needs no shader compiler and depends on SDL3 only.

They are written in the GLSL ES 1.00 style Oxygine always used (`attribute`, `varying`, `texture2D`, `gl_FragColor`, plain uniforms). `tools/compile_shaders.py` turns every program listed in a `shaders.json` into SPIR-V (Vulkan) and MSL (Metal), with a table of uniforms, samplers and vertex inputs, and writes it all into a C++ source file. Uniforms are still set by name with `IVideoDriver::setUniform`.

```sh
brew install glslang spirv-cross          # only on the machine that compiles shaders
python3 tools/compile_shaders.py oxygine/shaders/shaders.json
```

The generated files are committed, so building the engine or the examples does not need these tools. Register your own compiled programs with `ShaderProgram::addShaders` and use them with `UberShaderProgram::init("name")` or `ShaderProgram::create("name")`; see `examples/Demo/shaders` and `examples/DemoBox2D/shaders`.

The renderer keeps OpenGL's conventions (images stored bottom row first, the same viewport and scissor numbers), so the rest of the engine did not change. Windows runs on Vulkan for now; Direct3D 12 needs DXIL shaders, which the compiler does not produce yet.

## Automated runs

Set `HYDROGEN_AUTOPILOT` to script input and screenshots without touching the real mouse or keyboard. Time advances by 16 ms per frame, so runs are repeatable:

```sh
HYDROGEN_AUTOPILOT="20 click 480 320; 70 shot /tmp/hello.tga; 71 quit" ./HelloWorld
```

Commands: `click x y`, `move x y`, `key NAME`, `text STR`, `shot PATH`, `quit` (see `oxygine/src/oxygine/core/Autopilot.h`).

## License

MIT, see [license.txt](license.txt). Hydrogen includes code from Oxygine, Copyright (c) 2011-2013 Denis Muratshin.
