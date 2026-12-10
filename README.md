# Hydrogen

Hydrogen is a 2D game framework in C++. It is based on [Oxygine](https://github.com/oxygine/oxygine-framework), a scene-graph engine (actors, tweens, sprite atlases, bitmap fonts) whose development stopped in 2019.

The goal is to keep Oxygine's design and bring the rest up to date:

- **SDL3** for windows, input, audio and the GPU (Metal, Vulkan, Direct3D 12) through SDL's GPU API
- **No prebuilt binaries** and as few dependencies as possible
- **CMake only**

## Status

Work in progress. Each step lands as its own commit and is checked by running the examples and comparing screenshots.

| Dependency | Used for | Plan | Status |
|---|---|---|---|
| SDL2 | windows, events, input | move to SDL3 | done |
| OpenGL / GLES2 | rendering | replace with the SDL3 GPU API, then remove | todo |
| libpng, libjpeg | image loading | replace with stb_image | done |
| zlib + minizip | reading files from zip archives | remove; embed the built-in data directly | done |
| pthread | threads, resource loader | use std::thread | done |
| libcurl | HTTP requests | remove | done |

Target platforms: **macOS, Windows, iOS and Android**. Everything builds with CMake; the old per-platform projects (ndk-build, Xcode, Visual Studio) and the Emscripten and Marmalade ports are removed. iOS and Android builds will be set up again on top of SDL3's own project templates.

## Building (macOS)

```sh
brew install cmake sdl3
cmake -S examples/HelloWorld/proj.cmake -B build/HelloWorld -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build/HelloWorld
cd examples/HelloWorld/data && ../../../build/HelloWorld/HelloWorld
```

The other examples (`Match3`, `Demo`, `DemoBox2D`) build the same way.

## Automated runs

Set `HYDROGEN_AUTOPILOT` to script input and screenshots without touching the real mouse or keyboard. Time advances by 16 ms per frame, so runs are repeatable:

```sh
HYDROGEN_AUTOPILOT="20 click 480 320; 70 shot /tmp/hello.tga; 71 quit" ./HelloWorld
```

Commands: `click x y`, `move x y`, `key NAME`, `text STR`, `shot PATH`, `quit` (see `oxygine/src/oxygine/core/Autopilot.h`).

## License

MIT, see [license.txt](license.txt). Hydrogen includes code from Oxygine, Copyright (c) 2011-2013 Denis Muratshin. The original Oxygine readme is kept in [OXYGINE_README.md](OXYGINE_README.md).
