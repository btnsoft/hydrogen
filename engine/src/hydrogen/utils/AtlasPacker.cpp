#include "AtlasPacker.h"
#include "AtlasBuilder.h"
#include "../core/ImageDataOperations.h"
#include "../core/log.h"
#include <stdint.h>

namespace hydrogen
{
    // hit test masks have a bit per HIT_TEST_DOWNSCALE x HIT_TEST_DOWNSCALE pixels
    int HIT_TEST_DOWNSCALE = 4;

    namespace
    {
        int roundUp(int numToRound, int multiple)
        {
            if (multiple == 0)
                return numToRound;
            int remainder = numToRound % multiple;
            if (remainder == 0)
                return numToRound;
            return numToRound + multiple - remainder;
        }

        const int ALIGN = sizeof(int32_t);
        const int BITS = ALIGN * 8;

        template <class P>
        int readAlpha(const unsigned char* data)
        {
            P pd;
            Pixel p;
            pd.getPixel(data, p);
            return p.a;
        }
    }

    void makeAlpha(const ImageData& srcImage, Rect& bounds, std::vector<unsigned char>& alpha, HitTestData& adata, bool hittest)
    {
        // read each pixel in the image's own format: a 4-byte read of 3-byte RGB runs past the buffer
        int (*alphaAt)(const unsigned char*) = 0;
#define FORMAT_CASE(FRM) case TF_##FRM: alphaAt = readAlpha<Pixel##FRM>; break
        ALL_FORMATS_SWITCH(srcImage.format);
#undef FORMAT_CASE
        if (!alphaAt)
            alphaAt = readAlpha<PixelR8G8B8A8>;

        int w = srcImage.w;
        int h = srcImage.h;

        size_t pos = alpha.size();
        adata.data = reinterpret_cast<unsigned char*>(pos);
        adata.w = roundUp(w, HIT_TEST_DOWNSCALE) / HIT_TEST_DOWNSCALE;
        adata.h = roundUp(h, HIT_TEST_DOWNSCALE) / HIT_TEST_DOWNSCALE;

        int lineInts = roundUp(adata.w, BITS) / BITS;
        int destPitch = lineInts * ALIGN;
        int size = adata.h * destPitch;
        alpha.resize(pos + size);

        const unsigned char* srcRow = srcImage.data;
        int srcStep = srcImage.bytespp;
        int srcPitch = srcImage.pitch;
        unsigned char* destRow = &alpha[pos];
        adata.pitch = destPitch;

        int minX = w;
        int minY = h;
        int maxX = 0;
        int maxY = 0;
        bool hasAlpha = false;

        for (int y = 0; y != h; y += 1)
        {
            const unsigned char* srcLine = srcRow;
            int32_t* destLine = reinterpret_cast<int32_t*>(destRow);
            bool lineWithAlpha = false;

            for (int x = 0; x != w; x += 1)
            {
                if (alphaAt(srcLine) > 5)
                {
                    hasAlpha = true;
                    int dx = x / HIT_TEST_DOWNSCALE;
                    int n = dx / BITS;
                    int b = dx % BITS;
                    destLine[n] |= 1 << b;
                    lineWithAlpha = true;
                    if (x > maxX)
                        maxX = x;
                    else if (x < minX)
                        minX = x;
                }
                srcLine += srcStep;
            }

            if (lineWithAlpha)
            {
                if (minY == h)
                    minY = y;
                maxY = y;
            }

            if (y % HIT_TEST_DOWNSCALE == HIT_TEST_DOWNSCALE - 1)
                destRow += destPitch;
            srcRow += srcPitch;
        }

        //if image is transparent
        if (minX == w && maxX == 0)
        {
            minX = 0;
            maxX = 0;
        }
        if (minY == h && maxY == 0)
        {
            minY = 0;
            maxY = 0;
        }

        bounds = Rect(minX, minY, maxX - minX + 1, maxY - minY + 1);

        if (!hasAlpha || !hittest)
        {
            alpha.resize(pos);
            adata = HitTestData();
        }
    }

    void AtlasPacker::pack(const JsonValue& list, const std::function<std::string(const std::string&)>& resolve, const Options& opt)
    {
        pages.clear();
        images.clear();
        hitTest.clear();

        spImage page;
        AtlasBuilder builder;

        auto finish = [&]()
        {
            if (!page)
                return;
            Rect bounds = builder.getBounds();
            int w = bounds.getRight();
            int h = bounds.getBottom();
            int aw = w % 4;
            aw = aw ? w + 4 - aw : w;
            spImage cropped = new Image;
            cropped->init(page->lock().getRect(Rect(0, 0, aw, h)));
            pages.push_back(cropped);
            page = 0;
        };

        for (JsonValue image : list)
        {
            images.push_back(Packed());
            Packed& packed = images.back();
            packed.image = image;
            packed.file = image.isString() ? image.asString() : image["file"].asString();
            if (packed.file.empty())
                continue;

            bool trim = image["trim"].asBool(true);
            bool extend = image["extend"].asBool(true);
            Point offset = extend ? Point(2, 2) : Point(0, 0);

            Image mt;
            file::buffer bf;
            file::read(resolve(packed.file), bf);
            mt.init(bf, opt.premultiply, opt.format);
            ImageData im = mt.lock();
            if (!im.w)
                continue;

            int rows = image["rows"].asInt();
            int frame_width = image["frame_width"].asInt();
            int columns = image["cols"].asInt();
            int frame_height = image["frame_height"].asInt();
            if (!rows)
                rows = 1;
            if (!columns)
                columns = 1;
            if (frame_width)
                columns = im.w / frame_width;
            else
                frame_width = im.w / columns;
            if (frame_height)
                rows = im.h / frame_height;
            else
                frame_height = im.h / rows;

            packed.columns = columns;
            packed.rows = rows;
            packed.frameSize = Point(frame_width, frame_height);

            for (int y = 0; y < rows; ++y)
            {
                for (int x = 0; x < columns; ++x)
                {
                    ImageData srcImage_ = im.getRect(Rect(x * frame_width, y * frame_height, frame_width, frame_height));

                    HitTestData adata;
                    Rect bounds(0, 0, srcImage_.w, srcImage_.h);
                    if (trim)
                        makeAlpha(srcImage_, bounds, hitTest, adata, opt.hitTest);
                    ImageData src = srcImage_.getRect(bounds);

                    if (!page)
                    {
                        page = new Image;
                        page->init(opt.width, opt.height, opt.format);
                        page->fillZero();
                        builder.clean();
                        builder.init(opt.width, opt.height);
                    }

                    Rect dest(0, 0, 0, 0);
                    if (!builder.add(page.get(), src, dest, offset))
                    {
                        finish();
                        page = new Image;
                        page->init(opt.width, opt.height, opt.format);
                        page->fillZero();
                        builder.clean();
                        builder.init(opt.width, opt.height);
                        bool s = builder.add(page.get(), src, dest, offset);
                        HY_ASSERT(s);
                        if (!s)
                            logs::error("'%s' does not fit in a %dx%d atlas", packed.file.c_str(), opt.width, opt.height);
                    }

                    if (extend)
                    {
                        //duplicate image edges
                        Image& mt = *page;
                        ImageData tmp;

                        if (bounds.getY() == 0 && dest.pos.y != 0)
                        {
                            tmp = mt.lock(Rect(dest.pos.x, dest.pos.y - 1, src.w, 1));
                            operations::copy(src.getRect(Rect(0, 0, src.w, 1)), tmp);
                        }
                        if (bounds.getHeight() == im.h && dest.getBottom() != mt.getHeight())
                        {
                            tmp = mt.lock(Rect(dest.pos.x, dest.pos.y + src.h, src.w, 1));
                            operations::copy(src.getRect(Rect(0, src.h - 1, src.w, 1)), tmp);
                        }
                        if (bounds.getX() == 0 && dest.pos.x != 0)
                        {
                            tmp = mt.lock(Rect(dest.pos.x - 1, dest.pos.y, 1, src.h));
                            operations::copy(src.getRect(Rect(0, 0, 1, src.h)), tmp);
                        }
                        if (bounds.getWidth() == im.w && dest.getRight() != mt.getWidth())
                        {
                            tmp = mt.lock(Rect(dest.pos.x + src.w, dest.pos.y, 1, src.h));
                            operations::copy(src.getRect(Rect(src.w - 1, 0, 1, src.h)), tmp);
                        }
                    }

                    Frame fr;
                    fr.page = (int)pages.size();
                    fr.rect = dest;
                    fr.offset = bounds.pos;
                    if (adata.pitch)
                    {
                        fr.hitTest = (int)reinterpret_cast<size_t>(adata.data);
                        fr.mask = adata;
                        fr.mask.data = 0;
                    }
                    packed.frames.push_back(fr);
                }
            }
        }
        finish();
    }
}
