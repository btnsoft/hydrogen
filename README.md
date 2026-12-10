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
| SDL2 | windows, events, input | move to SDL3 | todo |
| OpenGL / GLES2 | rendering | replace with the SDL3 GPU API, then remove | todo |
| libpng, libjpeg | image loading | replace with stb_image | todo |
| zlib + minizip | reading files from zip archives | remove; embed the built-in data directly | todo |
| pthread | threads, resource loader | use std::thread | todo |
| libcurl | HTTP requests | remove | done |

Target platforms: **macOS, Windows, iOS and Android**. Everything builds with CMake; the old per-platform projects (ndk-build, Xcode, Visual Studio) and the Emscripten and Marmalade ports are removed. iOS and Android builds will be set up again on top of SDL3's own project templates.

## Building (macOS)

```sh
brew install cmake sdl2-compat libpng jpeg-turbo
cmake -S examples/HelloWorld/proj.cmake -B build/HelloWorld -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build/HelloWorld
cd examples/HelloWorld/data && ../../../build/HelloWorld/HelloWorld
```

The other examples (`Match3`, `Demo`, `DemoBox2D`) build the same way.

## License

MIT, see [license.txt](license.txt). Hydrogen includes code from Oxygine, Copyright (c) 2011-2013 Denis Muratshin. The original Oxygine readme is kept in [OXYGINE_README.md](OXYGINE_README.md).
