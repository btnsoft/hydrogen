#pragma once
#include "../pugixml/pugixml.hpp"
#include <string>

namespace oxygine
{
    /** Reads a resource list in JSON.

        {
          "resources": [
            { "type": "atlas", "folder": "images", "format": "8888",
              "images": ["button.png", { "file": "anim.png", "cols": 8 }] },
            { "type": "font", "file": "fonts/main.fnt" },
            { "type": "ttfont", "id": "main", "file": "fonts/Nunito.ttf", "size": 24 }
          ]
        }

        Each entry is one resource; "type" is a registered resource type (atlas, font, sdfont,
        ttfont, buffer, starling). Paths are relative to the list file; "folder" is prepended to
        the entry's "file" and to the files of its "images". Every other key is a resource
        attribute, readable with Resource::getAttribute.

        The list is turned into the node tree the resource types read. tools/resbuild/json_resources.py
        does the same for oxyresbuild; keep the two in step. */
    namespace jsonres
    {
        /** Fills doc from the JSON text. folder is the list file's folder. On failure returns
            false and describes the problem in error. */
        bool read(const char* text, size_t size, const std::string& folder, pugi::xml_document& doc, std::string& error);
    }
}
