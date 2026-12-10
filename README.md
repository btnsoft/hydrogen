<p align="center"><img src="assets/logo.webp" alt="Hydrogen" width="320"></p>

# Hydrogen

A 2D game engine in C++20 for desktop and mobile, drawn through SDL3's GPU API: Metal, Direct3D 12 or Vulkan. Games link the engine and SDL3, nothing else.

- Scene graph: sprites, text, buttons, nine-slice boxes, masks, render to texture, post-processing
- Tweens for every property, with easing, loops and callbacks
- Atlases, TexturePacker and Aseprite exports, TrueType, bitmap and distance field fonts
- Sound: WAV, MP3, FLAC, Ogg Vorbis, with streaming, groups and fades
- One layout scaled to any screen
- An autopilot that plays the game from a script and takes screenshots

| macOS | Windows 10+ | Android 7+ | iOS |
|---|---|---|---|
| Metal | Direct3D 12 / Vulkan | Vulkan | not set up yet |

## Start

```sh
hydrogen new mygame
cmake -S mygame -B mygame/build && cmake --build mygame/build
cd mygame/data && ../build/mygame
```

`hydrogen` comes in the SDK's `bin` folder. A project made from the SDK links the prebuilt engine, so a build compiles only the game. Other CMake projects use the SDK with `find_package(hydrogen)` and `hydrogen_add_app(mygame src/main.cpp)`.

```cpp
spSprite hero = new Sprite;
hero->setResAnim(res.getResAnim("hero"));
hero->addTween(Actor::TweenX(800), 2000, -1, true);   // back and forth, forever
getStage()->addChild(hero);
```

The examples show the rest: `HelloWorld`, `Match3`, `Demo` (one test per feature), `DemoBox2D` and `Game/part1` to `part5`.

## Screen sizes

```cpp
getStage()->setDesignResolution(Point(960, 640), ResolutionPolicy::ShowAll);
```

Positions and touches are in design units on every screen, and the stage follows when the window changes size.

| Policy | On a screen of another shape |
|---|---|
| `ShowAll` | all of it, as big as it fits, bars on two sides |
| `NoBorder` | fills the screen, the edges are cut off |
| `ExactFit` | stretched |
| `FixedHeight` / `FixedWidth` | one side fits, the stage grows or shrinks on the other |
| `None` | the screen in pixels (the default) |

## Resources

```json
{
  "$schema": "https://raw.githubusercontent.com/btnsoft/hydrogen/main/schema/res.schema.json",
  "resources": [
    { "type": "atlas", "folder": "images", "images": ["button.png", { "file": "walk.png", "cols": 8 }] },
    { "type": "atlas", "file": "images/hero.json" },
    { "type": "ttfont", "id": "main", "file": "fonts/Nunito.ttf", "size": 24 },
    { "type": "sound", "file": "sounds/music.ogg", "stream": true }
  ]
}
```

Loaded with `res.loadFile("res.json")`; paths are relative to the file.

- **Atlases** are packed when they load, or ahead of time with `hydrogen atlas`. `file` takes a TexturePacker or Aseprite JSON export; Aseprite tags become animations.
- **Fonts**: `ttfont` (TrueType/OpenType, sharp at any scale), `font` (BMFont text format), `sdfont` (distance field).
- **Sounds** are decoded on load; `"stream": true` decodes while playing, for music. `play()` returns an instance with volume, pitch, pan, fades and seek.

## The hydrogen tool

| Command | |
|---|---|
| `hydrogen new <folder>` | a new project |
| `hydrogen atlas data/res.json` | packs the atlases ahead of time, into `res.json.atlas/` |
| `hydrogen shaders shaders.json` | compiles GLSL to SPIR-V, MSL and HLSL in a C++ file |
| `hydrogen embed <folder> <out.cpp> <symbol>` | a folder compiled into the program |

## Autopilot

```sh
HYDROGEN_AUTOPILOT="20 click 480 320; 70 shot hello.tga; 71 quit" ./HelloWorld
```

Commands by frame number: `click`, `move`, `key`, `text`, `shot`, `quit`. Time advances 16 ms a frame and `Random` is seeded, so a run draws the same screens on every platform. On Android the script is read from `autopilot.txt` in the app's files folder.

## Building from source

Needs CMake 3.24+, a C++20 compiler and SDL3.

```sh
cmake -S . -B build -DHYDROGEN_BUILD_EXAMPLES=ON     # the engine with every example
cmake --build build
cd examples/Demo/data && ../../../build/examples/Demo/Demo
```

- **SDK**: `cmake --install build --prefix ~/hydrogen-sdk`
- **Windows**: from a Developer Command Prompt; `-DHYDROGEN_SDL_SOURCE=<SDL source>` builds SDL along. With `dxc` from the Windows SDK it runs on Direct3D 12, without it on Vulkan.
- **Android**: `cd platform/android && ./gradlew installDebug -Pexample=Match3` (JDK 17, Android SDK 36, NDK 30). `-Pgame=<folder>` packages a project made with `hydrogen new`.

## License

MIT, see [license.txt](license.txt). Started as a fork of [Oxygine](https://github.com/oxygine/oxygine-framework). stb, json.h and miniaudio are public domain; the Nunito font in the Demo is under the SIL Open Font License.
