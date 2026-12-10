# Building from source

Requirements: CMake 3.24+, a C++20 compiler and SDL3 3.2+.

Every example (`HelloWorld`, `Match3`, `Demo`, `DemoBox2D`, `Game/part1` to `part5`) has a CMake project in `proj.cmake` that builds the engine along with it. Run an example from its `data` folder so it finds its resources.

## macOS

```sh
brew install cmake sdl3
cmake -S examples/HelloWorld/proj.cmake -B build/HelloWorld
cmake --build build/HelloWorld
cd examples/HelloWorld/data && ../../../build/HelloWorld/HelloWorld
```

## Windows

Requirements: Visual Studio 2022 or later with the C++ workload (MSVC and the Windows SDK) and CMake 3.24+. From a Developer Command Prompt, with SDL built from its source tree:

```bat
cmake -S examples\HelloWorld\proj.cmake -B build\HelloWorld -G Ninja -DCMAKE_BUILD_TYPE=Release -DHYDROGEN_SDL_SOURCE=C:/path/to/SDL3
cmake --build build\HelloWorld
cd examples\HelloWorld\data && ..\..\..\build\HelloWorld\HelloWorld.exe
```

- `HYDROGEN_SDL_SOURCE` can be left out when an SDL3 package is found through `CMAKE_PREFIX_PATH`.
- `SDL3.dll` is copied next to the executable.
- The shaders are compiled to DXIL during the build with `dxc` from the Windows SDK. Without it the build uses Vulkan. Set the `SDL_GPU_DRIVER` hint to `vulkan` to pick Vulkan anyway.

## Android

Requirements: JDK 17, the Android SDK (platform 36), NDK 30 and CMake 3.24+.

```sh
cd platform/android
./gradlew installDebug -Pexample=Match3
```

- `-Pexample` picks the example to package (default `HelloWorld`; `Game/part5` works too). Its `data` folder becomes the APK's assets.
- SDL is built from source with the app. The first build downloads the release into `platform/android/sdl/` and checks its SHA-256; `-Psdl=/path/to/SDL` uses an existing tree instead.
- Set the SDK path with `ANDROID_HOME` or `sdk.dir` in `local.properties`, and `cmake.dir` there if CMake is not the SDK's own.

On phones the game fills the screen. The window size passed to `core::init` picks the orientation: wider than tall locks to landscape.

## SDK package

`hydrogen new` writes a `CMakeLists.txt`, `src/main.cpp` and `data/res.json` with a button and a running sprite. With an SDK the project links the prebuilt engine, so a build compiles only the game. SDK packages will be published on the Releases page; until then make one from this repository:

```sh
cmake -S . -B build/sdk -DCMAKE_BUILD_TYPE=Release -DHYDROGEN_SDL_SOURCE=/path/to/SDL3
cmake --build build/sdk
cmake --install build/sdk --prefix ~/hydrogen-sdk
~/hydrogen-sdk/bin/hydrogen new mygame
```

It holds `bin/hydrogen`, the engine library and headers, SDL3 and the project template. Other projects use it with `find_package(hydrogen)` and `hydrogen_add_app(mygame src/main.cpp)`.

