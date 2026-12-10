# Guide

Screen sizes, resources, fonts and sound.

## Screen sizes

A game is laid out once, at a design size of its choosing, and scaled to whatever screen it runs on:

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

