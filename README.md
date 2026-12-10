<p align="center"><img src="assets/logo.webp" alt="Hydrogen" width="320"></p>

# Hydrogen

Hydrogen is a 2D game engine in C++20 for desktop and mobile. You build a scene from actors, animate it with tweens and draw it through SDL3's GPU API: Metal, Direct3D 12 or Vulkan, whichever the platform speaks. A single command line tool, `hydrogen`, starts projects, packs atlases and compiles shaders, and games link nothing but the engine and SDL3.

- **Scene graph**: actors, sprites, nine-slice boxes, text fields, buttons, sliding and clipping containers, masks, render to texture, post-processing
- **Tweens** for every property, with easing, queues, loops and callbacks
- **Atlases** packed when they load or ahead of time; TexturePacker and Aseprite exports load as they are
- **Text** from TrueType/OpenType at any size, bitmap fonts and signed distance field fonts
- **Sound**: WAV, MP3, FLAC and Ogg Vorbis, with streaming, groups, fades, pitch and pan
- **Screen sizes**: design for one size and fit any screen, with the policies of Cocos2d-x
- **Repeatable runs**: an autopilot plays a game from a script and takes screenshots, the same on every platform

| Platform | Renderer | |
|---|---|---|
| macOS | Metal | supported |
| Windows | Direct3D 12 (Vulkan without dxc) | supported (Windows 10+) |
| Android | Vulkan | supported (Android 7+) |
| iOS | Metal | not set up yet |

## Getting started

```sh
hydrogen new mygame
cmake -S mygame -B mygame/build
cmake --build mygame/build
cd mygame/data && ../build/mygame
```

`hydrogen new` writes a `CMakeLists.txt`, `src/main.cpp` and `data/res.json` with a button and a running sprite. With an SDK the project links the prebuilt engine, so a build compiles only the game. SDK packages will be published on the Releases page; until then make one from this repository:

```sh
cmake -S . -B build/sdk -DCMAKE_BUILD_TYPE=Release -DHYDROGEN_SDL_SOURCE=/path/to/SDL3
cmake --build build/sdk
cmake --install build/sdk --prefix ~/hydrogen-sdk
~/hydrogen-sdk/bin/hydrogen new mygame
```

It holds `bin/hydrogen`, the engine library and headers, SDL3 and the project template. Other projects use it with `find_package(hydrogen)` and `hydrogen_add_app(mygame src/main.cpp)`.

A game in short:

```cpp
#include "hydrogen.h"
#include <SDL3/SDL_main.h>
using namespace hydrogen;

Resources res;

int main(int argc, char* argv[])
{
    core::init_desc desc;
    desc.title = "My game";
    core::init(&desc);

    Stage::instance = new Stage();
    getStage()->setDesignResolution(Point(960, 640), ResolutionPolicy::ShowAll);
    res.loadFile("res.json");

    spSprite hero = new Sprite;
    hero->setResAnim(res.getResAnim("hero"));
    hero->addTween(Actor::TweenX(800), 2000, -1, true);   // back and forth, forever
    getStage()->addChild(hero);

    while (!core::update())
    {
        getStage()->update();
        if (core::beginRendering())
        {
            getStage()->render(Color(32, 32, 32), Rect(Point(0, 0), core::getDisplaySize()));
            core::swapDisplayBuffers();
        }
    }
    res.free();
    core::release();
    return 0;
}
```

The examples show the rest: `HelloWorld`, `Match3`, `Demo` (a tour of the engine, one test per feature), `DemoBox2D` and `Game/part1` to `part5`, a small game built up step by step.

## The hydrogen tool

One program does the work around a game. It comes in the SDK's `bin` folder; from the source tree, build it with `cmake --build <build folder> --target hydrogen`.

- `hydrogen atlas data/res.json` packs the atlases of a list ahead of time, so loading doesn't have to. It writes `data/res.json.atlas/<entry>.json`, in TexturePacker's JSON format, with its PNG pages; `loadFile` uses them when they are there. Delete the folder to go back to packing at load time.
- `hydrogen new <folder>` starts a game project: `CMakeLists.txt`, `src/main.cpp` and `data/res.json`, with the art of HelloWorld. The project builds against this copy of the engine, or fetches it from GitHub when the copy isn't there. On Android: `./gradlew installDebug -Pgame=<folder>` from `platform/android`.
- `hydrogen shaders <shaders.json>` compiles shaders, see [Shaders](#shaders).
- `hydrogen embed <folder> <output.cpp> <symbol>` compiles a folder into C++, to load from memory with `file::MemoryFileSystem`.

The data compiled into the engine (the debug panel's images and fonts) is rebuilt with `cmake --build <build folder> --target hydrogen_system_data`.

## Screen sizes

A game is made for one size and scaled to the screen, as in Cocos2d-x:

```cpp
getStage()->setDesignResolution(Point(960, 640), ResolutionPolicy::ShowAll);
```

Positions, sizes and touches are then in design units on every screen, and the stage follows when the window changes size. The policies:

| Policy | On a screen of another shape |
|---|---|
| `ShowAll` | the whole design size, as big as it fits, with bars on two sides |
| `NoBorder` | fills the screen; the edges that don't fit are cut off |
| `ExactFit` | stretched to the screen |
| `FixedHeight` | the height fits; the stage is wider or narrower (`getStage()->getSize()`) |
| `FixedWidth` | the width fits; the stage is taller or shorter |
| `None` | no scaling, the stage is the screen in pixels (the default) |

## Resources

A game lists its images and fonts in a JSON file and loads it with `resources.loadFile("res.json")`:

```json
{
  "resources": [
    { "type": "atlas", "folder": "images",
      "images": ["button.png", { "file": "anim.png", "cols": 8 }] },
    { "type": "font", "file": "fonts/main.fnt" }
  ]
}
```

The images of an atlas are packed into textures when the list is loaded. Paths are relative to the list file. Other keys are passed to the resource (`format`, `rows`, `trim`, `load`, ...) and can be read with `Resource::getAttribute`.

`schema/res.schema.json` describes the format: with `"$schema"` at the top of the file, as in the examples, editors complete the keys and flag mistakes.

Atlases made by other tools load too: point `file` at a JSON export of [TexturePacker](https://www.codeandweb.com/texturepacker) (JSON Hash, JSON Array or Phaser 3 multi-atlas) or [Aseprite](https://www.aseprite.org/) (Hash or Array):

```json
{ "type": "atlas", "file": "images/hero.json" }
```

Aseprite's frame tags become animations (`forward`, `reverse` and `pingpong`). Without tags, frames are grouped by name: `walk_0.png`, `walk_1.png`... make the animation `walk`. Rotated frames are not supported; turn rotation off in TexturePacker.

## Fonts

A `.ttf` or `.otf` file is a font resource like any other:

```json
{ "type": "ttfont", "id": "main", "file": "fonts/Nunito.ttf", "size": 24 }
```

It is drawn with [stb_truetype](https://github.com/nothings/stb). Glyphs are rasterized when they are first shown and packed into textures, at the size the text actually has on screen, so text stays sharp when it is scaled. For styled text with the effects drawn into the glyphs (gradients, outlines, shadows) use bitmap fonts: `font` reads [BMFont](https://www.angelcode.com/products/bmfont/) `.fnt` files saved in the text format, `sdfont` signed distance field fonts.

## Sound

Sounds are resources too:

```json
{ "type": "sound", "file": "sounds/click.wav" },
{ "type": "sound", "file": "sounds/music.ogg", "stream": true }
```

A sound is decoded when it is loaded, which suits short effects; `"stream": true` keeps it encoded and decodes it while it plays, for music. Play it, and keep the returned instance to change or stop it:

```cpp
resources.getT<ResSound>("click")->play();

PlayOptions opt;
opt.loop = true;
opt.fadeIn = 1000;
opt.group = SOUND_MUSIC;
spSoundInstance music = resources.getT<ResSound>("music")->play(opt);
music->stop(1000);  // fades out over a second

sound::setGroupVolume(SOUND_MUSIC, 0.5f);
```

An instance has volume, pitch, pan, looping, pause, seek and its position. Sound stops while a phone app is in the background. Under the autopilot the mixer plays into nothing and advances 16 ms a frame, so runs stay repeatable; `HYDROGEN_SOUND=device` (or `silent`) overrides that. See `examples/Demo/src/TestSound.h`.

## Shaders

Shaders are written in GLSL ES 1.00 style (`attribute`, `varying`, `texture2D`, `gl_FragColor`, plain uniforms). `hydrogen shaders` compiles every program listed in a `shaders.json` to SPIR-V, MSL and HLSL, with a table of uniforms, samplers and vertex inputs, into a C++ source file:

```sh
hydrogen shaders examples/Demo/shaders/shaders.json
```

It uses [glslang](https://github.com/KhronosGroup/glslang) and [SPIRV-Cross](https://github.com/KhronosGroup/SPIRV-Cross), which the first build of the tool downloads into `tools/hydrogen/third_party/` (pinned versions, SHA-256 checked). The engine's own shaders are rebuilt with `cmake --build <build folder> --target hydrogen_shaders`.

The generated files are committed, so these tools are only needed when a shader changes. The HLSL goes to a `<name>_hlsl` folder next to the generated source, and Windows builds compile it to DXIL; apps get this for every `*_shaders.cpp` they list in `hydrogen_add_app`. Register your own programs with `ShaderProgram::addShaders` and use them with `UberShaderProgram::init("name")` or `ShaderProgram::create("name")`; see `examples/Demo/shaders`. Uniforms are set by name with `IVideoDriver::setUniform`.

## Automated runs

`HYDROGEN_AUTOPILOT` scripts input and screenshots by frame number. Time advances 16 ms per frame, so runs are repeatable:

```sh
HYDROGEN_AUTOPILOT="20 click 480 320; 70 shot /tmp/hello.tga; 71 quit" ./HelloWorld
```

Commands: `click x y`, `move x y`, `key NAME`, `text STR`, `shot PATH`, `quit` (see `engine/src/hydrogen/core/Autopilot.h`).

The autopilot also seeds `Random::global()` with 1 (or with `HYDROGEN_SEED`). `Random` (PCG32) gives the same numbers on every platform, so a scripted run draws the same screens on macOS, Windows and Android; use it instead of `rand()`, and draw each number in its own statement, because the order in which function arguments are evaluated differs between compilers.

Android apps have no environment, so there the script is read once from `autopilot.txt` in the app's files folder, and relative screenshot paths are written next to it:

```sh
F=/sdcard/Android/data/org.hydrogen.match3/files
echo "90 shot match3.tga; 91 quit" | adb shell "cat > $F/autopilot.txt; chmod 666 $F/autopilot.txt"
adb shell am start -n org.hydrogen.match3/org.libsdl.app.SDLActivity
adb pull $F/match3.tga
```

## Building from source

Requirements: CMake 3.24+, a C++20 compiler and SDL3 3.2+.

Every example (`HelloWorld`, `Match3`, `Demo`, `DemoBox2D`, `Game/part1` to `part5`) has a CMake project in `proj.cmake` that builds the engine along with it. Run an example from its `data` folder so it finds its resources.

### macOS

```sh
brew install cmake sdl3
cmake -S examples/HelloWorld/proj.cmake -B build/HelloWorld
cmake --build build/HelloWorld
cd examples/HelloWorld/data && ../../../build/HelloWorld/HelloWorld
```

### Windows

Requirements: Visual Studio 2022 or later with the C++ workload (MSVC and the Windows SDK) and CMake 3.24+. From a Developer Command Prompt, with SDL built from its source tree:

```bat
cmake -S examples\HelloWorld\proj.cmake -B build\HelloWorld -G Ninja -DCMAKE_BUILD_TYPE=Release -DHYDROGEN_SDL_SOURCE=C:/path/to/SDL3
cmake --build build\HelloWorld
cd examples\HelloWorld\data && ..\..\..\build\HelloWorld\HelloWorld.exe
```

- `HYDROGEN_SDL_SOURCE` can be left out when an SDL3 package is found through `CMAKE_PREFIX_PATH`.
- `SDL3.dll` is copied next to the executable.
- The shaders are compiled to DXIL during the build with `dxc` from the Windows SDK. Without it the build uses Vulkan. Set the `SDL_GPU_DRIVER` hint to `vulkan` to pick Vulkan anyway.

### Android

Requirements: JDK 17, the Android SDK (platform 36), NDK 30 and CMake 3.24+.

```sh
cd platform/android
./gradlew installDebug -Pexample=Match3
```

- `-Pexample` picks the example to package (default `HelloWorld`; `Game/part5` works too). Its `data` folder becomes the APK's assets.
- SDL is built from source with the app. The first build downloads the release into `platform/android/sdl/` and checks its SHA-256; `-Psdl=/path/to/SDL` uses an existing tree instead.
- Set the SDK path with `ANDROID_HOME` or `sdk.dir` in `local.properties`, and `cmake.dir` there if CMake is not the SDK's own.

On phones the game fills the screen. The window size passed to `core::init` picks the orientation: wider than tall locks to landscape.

## License

MIT, see [license.txt](license.txt). Hydrogen started as a fork of [Oxygine](https://github.com/oxygine/oxygine-framework), Copyright (c) 2011-2013 Denis Muratshin. stb_image, stb_truetype, stb_vorbis and json.h are public domain, miniaudio is public domain or MIT No Attribution. The Nunito font in the Demo is under the SIL Open Font License, see `examples/Demo/data/fonts/Nunito-OFL.txt`.
