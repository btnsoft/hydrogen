#pragma once
#include "../hydrogen-include.h"
#include "../AnimationFrame.h"
#include "../Image.h"
#include "../json/JsonValue.h"
#include "../math/Rect.h"
#include <functional>
#include <string>
#include <vector>

namespace hydrogen
{
    /**
    Packs the "images" of an atlas entry into pages, on the CPU. Used when an atlas is loaded and
    by `hydrogen atlas`, so an atlas packed ahead of time is the one the engine would have made.
    */
    class AtlasPacker
    {
    public:
        struct Options
        {
            int width = 2048;
            int height = 2048;
            TextureFormat format = TF_R8G8B8A8;
            bool premultiply = true;    // the engine premultiplies; files keep straight alpha
            bool hitTest = true;
        };

        struct Frame
        {
            int page = 0;
            Rect rect;              // in the page
            Point offset;           // where rect goes in the untrimmed frame
            int hitTest = -1;       // offset of its alpha mask in hitTest, or -1
            HitTestData mask;       // w, h, pitch of the mask
        };

        struct Packed
        {
            JsonValue image;        // the entry of "images"
            std::string file;       // empty: an entry with no image
            int columns = 0;
            int rows = 0;
            Point frameSize;
            std::vector<Frame> frames;
        };

        /** resolve: the path of an image file named in the entry */
        void pack(const JsonValue& images, const std::function<std::string(const std::string&)>& resolve, const Options& opt);

        /** the pages, cropped to what they use (width rounded up to 4) */
        std::vector<spImage> pages;
        std::vector<Packed> images;
        /** alpha masks for hit tests: one bit per 4x4 pixels, rows padded to 32 bits */
        std::vector<unsigned char> hitTest;
    };

    /** reads the alpha of an image: its opaque bounds and, with hittest, its mask appended to alpha */
    void makeAlpha(const ImageData& srcImage, Rect& bounds, std::vector<unsigned char>& alpha, HitTestData& adata, bool hittest);
}
