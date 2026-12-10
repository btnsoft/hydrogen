#include "NativeTextureGPU.h"
#include "VideoDriverGPU.h"
#include "../ImageDataOperations.h"
#include "../log.h"
#include "../../Image.h"
#include <string.h>

namespace hydrogen
{
    NativeTextureGPU::NativeTextureGPU(VideoDriverGPU* driver): _driver(driver), _device(driver->getDevice()), _texture(0), _owned(false),
        _format(TF_UNDEFINED), _width(0), _height(0), _linear(true), _clamp(true), _lockFlags(0)
    {
        _driver->addTexture(this);
    }

    NativeTextureGPU::~NativeTextureGPU()
    {
        release();
        if (_driver)
            _driver->removeTexture(this);
    }

    void NativeTextureGPU::detach()
    {
        release();
        _driver = 0;
        _device = 0;
    }

    void NativeTextureGPU::init(int w, int h, TextureFormat tf, bool rt)
    {
        release();
        if (!_driver)
            return;

        if (isCompressedFormat(tf))
        {
            logs::error("compressed texture formats are not supported: %d", (int)tf);
            return;
        }

        SDL_GPUTextureCreateInfo info;
        SDL_zero(info);
        info.type = SDL_GPU_TEXTURETYPE_2D;
        info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | (rt ? SDL_GPU_TEXTUREUSAGE_COLOR_TARGET : 0);
        info.width = w;
        info.height = h;
        info.layer_count_or_depth = 1;
        info.num_levels = 1;
        _texture = SDL_CreateGPUTexture(_driver->getDevice(), &info);
        if (!_texture)
        {
            logs::error("can't create texture %dx%d: %s", w, h, SDL_GetError());
            return;
        }

        _owned = true;
        _width = w;
        _height = h;
        _format = tf;
        NativeTexture::created++;

        if (rt)
        {
            // new render targets start transparent black, as in the OpenGL renderer
            _driver->flush();
            SDL_GPUColorTargetInfo ct;
            SDL_zero(ct);
            ct.texture = _texture;
            ct.load_op = SDL_GPU_LOADOP_CLEAR;
            ct.store_op = SDL_GPU_STOREOP_STORE;
            SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(_driver->getCommandBuffer(), &ct, 1, 0);
            SDL_EndGPURenderPass(pass);
        }
    }

    void NativeTextureGPU::init(nativeTextureHandle id, int w, int h, TextureFormat tf)
    {
        release();
        _texture = (SDL_GPUTexture*)id;
        _owned = false;
        _width = w;
        _height = h;
        _format = tf;
    }

    void NativeTextureGPU::init(const ImageData& src, bool sysMemCopy)
    {
        init(src.w, src.h, src.format, false);
        if (_texture)
            upload(0, 0, src);
    }

    void NativeTextureGPU::release()
    {
        if (_texture && _owned && _device)
        {
            NativeTexture::created--;
            // draws still recorded may use it: encode them first. SDL then keeps the texture alive until
            // the GPU is done with it (Vulkan would otherwise free it right away)
            if (_driver)
                _driver->flush();
            SDL_ReleaseGPUTexture(_device, _texture);
        }
        _texture = 0;
        _owned = false;
        _data.clear();
        unreg();
    }

    void NativeTextureGPU::swap(NativeTexture* t)
    {
        NativeTextureGPU* nt = safeCast<NativeTextureGPU*>(t);
        std::swap(_texture, nt->_texture);
        std::swap(_owned, nt->_owned);
        std::swap(_format, nt->_format);
        std::swap(_width, nt->_width);
        std::swap(_height, nt->_height);
        std::swap(_linear, nt->_linear);
        std::swap(_clamp, nt->_clamp);
        _data.swap(nt->_data);
    }

    SDL_GPUSampler* NativeTextureGPU::getSampler() const
    {
        return _driver ? _driver->getSampler(_linear, _clamp) : 0;
    }

    void NativeTextureGPU::upload(int x, int y, const ImageData& src_)
    {
        if (!_texture || !_driver || src_.w <= 0 || src_.h <= 0)
            return;

        // convert to RGBA8 when needed
        ImageData src = src_;
        Image converted;
        if (src.format != TF_R8G8B8A8)
        {
            converted.init(src.w, src.h, TF_R8G8B8A8);
            ImageData dst = converted.lock();
            operations::blit(src, dst);
            src = dst;
        }

        unsigned int rowSize = src.w * 4;
        unsigned int size = rowSize * src.h;

        SDL_GPUDevice* device = _driver->getDevice();
        SDL_GPUTransferBufferCreateInfo tbi;
        SDL_zero(tbi);
        tbi.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        tbi.size = size;
        SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(device, &tbi);
        unsigned char* p = tb ? (unsigned char*)SDL_MapGPUTransferBuffer(device, tb, false) : 0;
        if (!p)
        {
            logs::error("can't upload a %dx%d texture region: %s", src.w, src.h, SDL_GetError());
            if (tb)
                SDL_ReleaseGPUTransferBuffer(device, tb);
            return;
        }
        for (int row = 0; row < src.h; ++row)
            memcpy(p + row * rowSize, src.data + row * src.pitch, rowSize);
        SDL_UnmapGPUTransferBuffer(device, tb);

        // keep the order of uploads and draws
        _driver->flush();
        SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(_driver->getCommandBuffer());
        SDL_GPUTextureTransferInfo from;
        SDL_zero(from);
        from.transfer_buffer = tb;
        from.pixels_per_row = src.w;
        from.rows_per_layer = src.h;
        SDL_GPUTextureRegion to;
        SDL_zero(to);
        to.texture = _texture;
        to.x = x;
        to.y = y;
        to.w = src.w;
        to.h = src.h;
        to.d = 1;
        SDL_UploadToGPUTexture(copy, &from, &to, false);
        SDL_EndGPUCopyPass(copy);
        SDL_ReleaseGPUTransferBuffer(device, tb);
        _driver->uploaded(size);
    }

    void NativeTextureGPU::updateRegion(int x, int y, const ImageData& data)
    {
        upload(x, y, data);
    }

    ImageData NativeTextureGPU::lock(lock_flags flags, const Rect* src)
    {
        HY_ASSERT(_lockFlags == 0);
        _lockFlags = flags;

        Rect r(0, 0, _width, _height);
        if (src)
            r = *src;
        HY_ASSERT(r.getRight() <= _width && r.getBottom() <= _height);
        _lockRect = r;

        int bpp = getBytesPerPixel(_format);
        if (_data.empty())
            _data.resize(_width * _height * bpp);

        ImageData im(_width, _height, _width * bpp, _format, &_data.front());
        return im.getRect(_lockRect);
    }

    void NativeTextureGPU::unlock()
    {
        if (!_lockFlags)
            return;

        if (_lockFlags & lock_write)
        {
            int bpp = getBytesPerPixel(_format);
            ImageData im(_width, _height, _width * bpp, _format, &_data.front());
            upload(_lockRect.getX(), _lockRect.getY(), im.getRect(_lockRect));
        }
        _lockFlags = 0;
    }
}
