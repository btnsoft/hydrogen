<p align="center"><img src="assets/logo.webp" alt="Hydrogen" width="320"></p>

# Hydrogen

A 2D game engine in C++20 for desktop and mobile, drawn through SDL3's GPU API (Metal, Direct3D 12, Vulkan).

- Scene graph with sprites, text, buttons, masks and post-processing
- Tweens for every property
- Atlases, TexturePacker and Aseprite exports, TTF and bitmap fonts
- Sound with streaming, groups and fades
- One layout scaled to any screen
- An autopilot that plays the game from a script and takes screenshots

Runs on macOS, Windows 10+ and Android 7+. iOS is not set up yet.

## Start

```sh
hydrogen new mygame
cmake -S mygame -B mygame/build && cmake --build mygame/build
cd mygame/data && ../build/mygame
```

```cpp
spSprite hero = new Sprite;
hero->setResAnim(res.getResAnim("hero"));
hero->addTween(Actor::TweenX(800), 2000, -1, true);
getStage()->addChild(hero);
```

The examples show the rest: `HelloWorld`, `Match3`, `Demo`, `DemoBox2D` and `Game/part1` to `part5`.

## Docs

- [Building from source](docs/building.md): macOS, Windows, Android, SDK package
- [Guide](docs/guide.md): screen sizes, resources, fonts, sound
- [The hydrogen tool](docs/tool.md): projects, atlases, shaders
- [Automated runs](docs/autopilot.md)

## License

MIT, see [license.txt](license.txt). Started as a fork of [Oxygine](https://github.com/oxygine/oxygine-framework). Third-party code: stb (public domain), miniaudio (MIT-0), json.h (public domain).
