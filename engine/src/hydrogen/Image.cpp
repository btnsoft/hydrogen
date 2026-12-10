#include "Image.h"
#include "core/ImageDataOperations.h"
#include "core/file.h"
#include "core/log.h"
#include "math/Rect.h"
#include "utils/ImageUtils.h"
#include <stdint.h>



#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STBI_FAILURE_USERMSG
#include "stb/stb_image.h"

//#define  LOGD(...)  logs::messageln(__VA_ARGS__)
#define  LOGD(...)

namespace hydrogen
{


    bool loadImageNotSupported(Image& mt, void* data, int nSize, bool premultiplied, TextureFormat format)
    {
        return false;
    }

    bool isPngSource(const unsigned char* data, size_t size)
    {
        return data[0] == 0x89 && data[1] == 'P' && data[2] == 'N' && data[3] == 'G';
    }


    struct pkm_header
    {
        char id[3];
        short version;
        short type;
        unsigned short width;
        unsigned short height;
        unsigned short original_width;
        unsigned short original_height;
    };


    struct pvr_header2
    {
        uint32_t headerLength;
        uint32_t height;
        uint32_t width;
        uint32_t numMipmaps;
        uint32_t flags;
        uint32_t dataLength;
        uint32_t bpp;
        uint32_t bitmaskRed;
        uint32_t bitmaskGreen;
        uint32_t bitmaskBlue;
        uint32_t bitmaskAlpha;
        uint32_t pvrTag;
        uint32_t numSurfs;
    } PVRTexHeader;

    struct pvr_header
    {
        uint32_t version;
        uint32_t flags;
        uint32_t formatA;
        uint32_t formatB;
        uint32_t color_space;
        uint32_t channel_type;
        uint32_t height;
        uint32_t width;
        uint32_t depth;
        uint32_t num_surfaces;
        uint32_t num_faces;
        uint32_t num_mips;
        uint32_t meta_data_size;
    };

#pragma pack(push, 1)
    struct tga_header
    {
        char  idlength;
        char  colourmaptype;
        char  datatypecode;
        short int colourmaporigin;
        short int colourmaplength;
        char  colourmapdepth;
        short int x_origin;
        short int y_origin;
        short width;
        short height;
        char  bitsperpixel;
        char  imagedescriptor;
    };
#pragma pack(pop)

    unsigned short swapByteOrder(unsigned short us)
    {
        return (us >> 8) | (us << 8);
    }

    ImageType getImageType(const void* Data, size_t size)
    {
        const unsigned char* data = (const unsigned char*)Data;
        const unsigned int& dt = *((unsigned int*)data);
        if (isPngSource(data, size))
            return IT_PNG;
        if (data[0] == 0xFF && data[1] == 0xD8 && data[2] == 0xFF)
            return IT_JPEG;
        if (data[0] == 'P' && data[1] == 'K' && data[2] == 'M')
            return IT_PKM;
        if (dt == 0x03525650)
            return IT_PVR;
        if (data[0] == 0 && data[1] == 0 && data[2] == 2)
            return IT_TGA;

        if ((&dt)[11] == 0x21525650)
            return IT_PVR2;

        return IT_UNKNOWN;
    }

    int int32FromNetworkByteOrder(const unsigned char* bf)
    {
        return bf[3] | (bf[2] << 8) | (bf[1] << 16) | (bf[0] << 24);
    }

    bool getImageInfo(const void* Data, size_t size, const char* name, ImageType& type, int& width, int& height)
    {
        const unsigned char* data = reinterpret_cast<const unsigned char*>(Data);

        type = IT_UNKNOWN;
        width = 0;
        height = 0;

        type = getImageType(data, size);

        switch (type)
        {
            case IT_PNG:
                width = int32FromNetworkByteOrder(data + 16);
                height = int32FromNetworkByteOrder(data + 20);
                break;

            case IT_PVR:
            {
                const pvr_header* header = (const pvr_header*)data;
                width = header->width;
                height = header->height;
            }
            break;
            case IT_PVR2:
            {
                const pvr_header2* header = (const pvr_header2*)data;
                width = header->width;
                height = header->height;
            }
            break;
            case IT_PKM:
            {
                const pkm_header* header = (const pkm_header*)data;
                width = swapByteOrder(header->width);
                height = swapByteOrder(header->height);
            }
            break;
            case IT_TGA:
            {
                const tga_header* header = (const tga_header*)data;
                width = header->width;
                height = header->height;
            }
            break;
            default:
                logs::error("unknown file format to read size");
                return false;
        }

        return true;
    }

    // PNG and JPEG are decoded with stb_image into RGBA8, then converted to the requested format.
    static bool loadStbImage(Image& mt, void* data, int size, bool premultiplied, TextureFormat format)
    {
        int w = 0, h = 0, comp = 0;
        stbi_uc* pixels = stbi_load_from_memory((const stbi_uc*)data, size, &w, &h, &comp, 4);
        if (!pixels)
        {
            logs::warning("can't decode image: %s", stbi_failure_reason());
            return false;
        }

        TextureFormat destFormat = format;
        if (destFormat == TF_UNDEFINED || destFormat == TF_L8 || destFormat == TF_A8L8 || destFormat == TF_R8G8B8)
            destFormat = TF_R8G8B8A8;

        mt.init(w, h, destFormat);
        ImageData src(w, h, w * 4, TF_R8G8B8A8, pixels);
        ImageData dest = mt.lock();

        if (premultiplied)
        {
            operations::op_premultipliedAlpha op;
            operations::applyOperation(op, src, dest);
        }
        else
            operations::blit(src, dest);

        stbi_image_free(pixels);
        return true;
    }

    cbLoadImageFromBuffer _loadPngImage = loadStbImage;
    cbLoadImageFromBuffer _loadJpegImage = loadStbImage;
    cbLoadImageFromBuffer _loadCustomImage = loadImageNotSupported;



    void setJpegImageLoader(cbLoadImageFromBuffer cb)
    {
        _loadJpegImage = cb;
    }

    void setPngImageLoader(cbLoadImageFromBuffer cb)
    {
        _loadPngImage = cb;
    }

    void setCustomImageLoader(cbLoadImageFromBuffer cb)
    {
        _loadCustomImage = cb;
    }

    bool loadPngImage(Image& mt, void* pData, int nDatalen, bool premultiplied, TextureFormat format)
    {
        bool s = _loadPngImage(mt, pData, nDatalen, premultiplied, format);
        return s;
    }

    bool loadJpegImage(Image& mt, void* pData, int nDatalen, bool premultiplied, TextureFormat format)
    {
        bool s = _loadJpegImage(mt, pData, nDatalen, premultiplied, format);
        return s;
    }


    Image::Image(): _offset(0)
    {

    }

    Image::~Image()
    {

    }

    void Image::cleanup()
    {
        _buffer.clear();
        _image = ImageData();
    }

    void Image::convert(Image& dest, TextureFormat format)
    {
        dest.init(getWidth(), getHeight(), format);
        ImageData src = lock();
        ImageData dst = dest.lock();

        operations::blit(src, dst);
    }

    void Image::fill_zero()
    {
        if (_buffer.empty())
            return;
        memset(&_buffer.front(), 0, _buffer.size());
    }

    void Image::fill(unsigned int val)
    {
        if (_buffer.empty())
            return;
        memset(&_buffer.front(), val, _buffer.size());
    }

    bool Image::init(file::buffer& buffer, bool premultiplied, TextureFormat format)
    {
        cleanup();

        if (buffer.getSize())
        {
            ImageType type = getImageType(buffer.getData(), buffer.getSize());
            switch (type)
            {
                case IT_PNG:
                    if (loadPngImage(*this, (void*)buffer.getData(), buffer.getSize(), premultiplied, format))
                        return true;
                    break;
                case IT_JPEG:
                    if (loadJpegImage(*this, (void*)buffer.getData(), buffer.getSize(), premultiplied, format))
                        return true;
                    break;
                case IT_PKM:
                {
                    const pkm_header* header = (const pkm_header*)buffer.getData();
                    _image.w = swapByteOrder(header->width);
                    _image.h = swapByteOrder(header->height);
                    int or_w = swapByteOrder(header->original_width);
                    int or_h = swapByteOrder(header->original_height);
                    HY_ASSERT(_image.w == or_w && _image.h == or_h);

                    _image.bytespp = 0;
                    _image.format = TF_ETC1;
                    _offset = sizeof(pkm_header);
                    _image.pitch = int(buffer.getSize() - _offset) / _image.h;
                    _buffer.swap(buffer.data);
                }
                return true;
                case IT_PVR:
                {
                    const pvr_header* header = (const pvr_header*)buffer.getData();
                    _image.w = header->width;
                    _image.h = header->height;
                    _image.bytespp = 0;

                    TextureFormat tf = TF_UNDEFINED;
                    switch (header->formatA)
                    {
                        case 0:
                            tf = TF_PVRTC_2RGB;
                            break;
                        case 1:
                            tf = TF_PVRTC_2RGBA;
                            break;
                        case 2:
                            tf = TF_PVRTC_4RGB;
                            break;
                        case 3:
                            tf = TF_PVRTC_4RGBA;
                            break;
                        case 4:
                            tf = TF_PVRTCII_2;
                            break;
                        case 5:
                            tf = TF_PVRTCII_4;
                            break;
                        case 6:
                            tf = TF_ETC1;
                            break;
                        case 23:
                            tf = TF_ETC2;
                            break;
                        default:
                            HY_ASSERT(!"unknown header format");
                    }
                    _image.format = tf;
                    _offset = sizeof(*header) + header->meta_data_size;
                    _image.pitch = int(buffer.getSize() - _offset) / _image.h;
                    _buffer.swap(buffer.data);
                    return true;
                }
                break;
                case IT_PVR2:
                {
                    const pvr_header2* header = (const pvr_header2*)buffer.getData();
                    _image.w = header->width;
                    _image.h = header->height;
                    _image.bytespp = 0;


                    TextureFormat tf = TF_UNDEFINED;

                    int ff = header->flags & 0xff;
                    switch (ff)
                    {
                        case 16:
                            tf = TF_R4G4B4A4;
                            break;
                        case 17:
                            tf = TF_R5G5B5A1;
                            break;
                        case 18:
                            tf = TF_R8G8B8A8;
                            break;
                        case 19:
                            tf = TF_R5G6B5;
                            break;
                        case 21:
                            tf = TF_R8G8B8;
                            break;
                        case 24:
                            tf = header->bitmaskAlpha ? TF_PVRTC_2RGBA : TF_PVRTC_2RGB;
                            break;
                        case 25:
                            tf = header->bitmaskAlpha ? TF_PVRTC_4RGBA : TF_PVRTC_4RGB;
                            break;
                        default:
                            logs::error("unknown pvr2 flag format");
                    }

                    _image.format = tf;
                    _offset = sizeof(*header);
                    _image.pitch = int(buffer.getSize() - _offset) / _image.h;
                    _buffer.swap(buffer.data);
                    return true;

                }
                break;
                case IT_TGA:
                {
                    const tga_header* header = (const tga_header*)buffer.getData();
                    if (header->bitsperpixel == 32)
                    {
                        int pitch = header->width * 4;

                        ImageData src;
                        if (!(header->imagedescriptor & 32))
                        {
                            src = ImageData(header->width, header->height, -pitch, TF_B8G8R8A8, (char*)buffer.getData() + sizeof(tga_header) + (header->height - 1) * pitch);
                        }
                        else
                        {
                            src = ImageData(header->width, header->height, pitch, TF_B8G8R8A8, (char*)buffer.getData() + sizeof(tga_header));
                        }

                        init(header->width, header->height, format);

                        if (premultiplied)
                        {
                            operations::op_premultipliedAlpha op;
                            ImageData dest = lock();
                            applyOperation(op, src, dest);
                        }
                        else
                        {
                            updateRegion(0, 0, src);
                        }

                        return true;
//                      saveImage(lock(), "test.png", "png");
                    }
                    else
                    {
                        logs::warning("tga 32bpp only supported");
                    }
                    break;
                }
                break;

                case IT_UNKNOWN:
                {
                    if (_loadCustomImage(*this, (void*)buffer.getData(), buffer.getSize(), premultiplied, format))
                        return true;
                }
                break;
                default:
                    break;
            }
        }

        logs::warning("Image. can't unpack data unknown file format");

        init(16, 16, TF_R8G8B8A8);
        fillZero();

        return false;
    }

    void Image::init(const ImageData& src)
    {
        init(src.w, src.h, src.format);
        updateRegion(0, 0, src);
    }

    void Image::init(int w, int h, TextureFormat Format)
    {
        int bytesPerPixel = getBytesPerPixel(Format);
        int size = h * w * bytesPerPixel;
        _buffer.resize(size);
        _image = ImageData(w, h, w * bytesPerPixel, Format, size ? &_buffer.front() : 0);
    }



    int Image::getWidth() const
    {
        return _image.w;
    }

    int Image::getHeight() const
    {
        return _image.h;
    }

    const Point& Image::getSize() const
    {
        return *((Point*)&_image.w);
    }

    TextureFormat Image::getFormat() const
    {
        return _image.format;
    }

    ImageData Image::lock(lock_flags, const Rect* pRect)
    {
        Rect rect(0, 0, _image.w, _image.h);
        if (pRect)
        {
            rect = *pRect;
            HY_ASSERT(rect.getX() >= 0);
            HY_ASSERT(rect.getY() >= 0);
            HY_ASSERT(rect.getX() + rect.getWidth() <= _image.w);
            HY_ASSERT(rect.getY() + rect.getHeight() <= _image.h);
        }

        ImageData im = _image;

        void* ptr = 0;
        if (!_buffer.empty())//zero size image
            ptr = &_buffer.front() + rect.getX() * _image.bytespp + rect.getY() * _image.pitch + _offset;

        return ImageData(rect.getWidth(), rect.getHeight(), _image.pitch, _image.format, ptr);
    }

    ImageData Image::lock(const Rect* pRect)
    {
        return lock(lock_read | lock_write, pRect);
    }

    ImageData Image::lock(const Rect& rect)
    {
        return lock(lock_read | lock_write, &rect);
    }

    ImageData Image::lock(int x, int y, int w, int h)
    {
        return lock(Rect(x, y, w, h));
    }

    ImageData Image::lock(int x, int y)
    {
        return lock(Rect(x, y, _image.w - x, _image.h - y));
    }

    void Image::unlock()
    {

    }

    void Image::toPOT(Image& dest)
    {
        HY_ASSERT(this != &dest);
        dest.init(nextPOT(_image.w), nextPOT(_image.h), _image.format);
        dest.fillZero();
        dest.updateRegion(0, 0, _image);
    }

    void Image::updateRegion(int x, int y, const ImageData& src)
    {
        Rect r(x, y, src.w, src.h);
        ImageData dest = lock(&r);
        operations::blit(src, dest);
        unlock();
    }

    void Image::apply(const Rect*)
    {

    }


    void Image::swap(Image& r)
    {
        ImageData copy = _image;
        _image = r._image;
        r._image = copy;

        std::swap(_buffer, r._buffer);
    }
}
