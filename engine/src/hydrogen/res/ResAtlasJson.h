#pragma once
#include "ResAtlas.h"
#include <string>
#include <vector>

namespace hydrogen
{
    /**
    An atlas packed ahead of time, in the JSON format of TexturePacker and Aseprite (Hash or Array,
    or Phaser 3's multi-atlas with a "textures" array):

        { "type": "atlas", "file": "player.json" }

    Frames become animations by their "frameTags" (Aseprite) or, without tags, by name: "run_0.png",
    "run_1.png" and "run 2" make the animation "run". Rotated frames are not supported.
    `hydrogen atlas` writes this format too, for the atlases of a resource list, with two extra keys
    the others ignore: a tag's "columns", and a frame's "hitTest" (its alpha mask, base64).
    */
    class ResAtlasJson: public ResAtlas
    {
    public:
        /** file: the JSON; images: the "images" of the list entry it was packed from, or empty */
        bool init(CreateResourceContext& context, const std::string& file, const JsonValue& images);

    private:
        std::vector<std::vector<unsigned char>> _hitTest;   // one buffer per frame that has a mask
    };
}
