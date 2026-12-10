#include "ImageUtils.h"
#include "../Image.h"
#include "../core/ImageData.h"

namespace hydrogen
{
    void saveImage(const ImageData& im_, const char* path, const char* format)
    {
        Image src;
        src.init(im_);
        Image dest;
        src.convert(dest, TF_B8G8R8A8);
        const ImageData& im = dest.lock();

        file::handle h = file::open(path, "wb");
        file::autoClose ac(h);
        char header[18] = { 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

        header[12] = im.w & 0xFF;
        header[13] = (im.w >> 8) & 0xFF;
        header[14] = (im.h) & 0xFF;
        header[15] = (im.h >> 8) & 0xFF;
        header[16] = im.bytespp * 8;
        file::write(h, header, 18);

        const unsigned char* end = im.data + im.w * im.h * im.bytespp;
        int line = im.w * im.bytespp;

        for (int y = 0; y < im.h; ++y)
        {
            end -= line;
            file::write(h, end, line);
        }
    }
}
