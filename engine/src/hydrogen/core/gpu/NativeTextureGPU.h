#pragma once
#include "../../hydrogen-include.h"
#include "../NativeTexture.h"
#include <SDL3/SDL_gpu.h>
#include <vector>

namespace hydrogen
{
    class VideoDriverGPU;

    /**
    A texture on the SDL3 GPU API. Pixels are always stored as RGBA8; other
    formats are converted when uploaded, getFormat() still reports the original one.
    */
    class NativeTextureGPU: public NativeTexture
    {
    public:
        NativeTextureGPU(VideoDriverGPU* driver);
        ~NativeTextureGPU();

        void init(nativeTextureHandle id, int w, int h, TextureFormat tf) override;
        void init(int w, int h, TextureFormat tf, bool renderTarget) override;
        void init(const ImageData& src, bool sysMemCopy) override;
        void release() override;
        void swap(NativeTexture*) override;

        nativeTextureHandle getHandle() const override { return (nativeTextureHandle)_texture; }
        int getWidth() const override { return _width; }
        int getHeight() const override { return _height; }
        TextureFormat getFormat() const override { return _format; }

        ImageData lock(lock_flags, const Rect* src) override;
        void unlock() override;
        void setLinearFilter(bool enable) override { _linear = enable; }
        void setClamp2Edge(bool clamp2edge) override { _clamp = clamp2edge; }
        void updateRegion(int x, int y, const ImageData& data) override;
        void apply(const Rect* rect = 0) override {}

        SDL_GPUTexture* getTexture() const { return _texture; }
        /**the driver is going away: release the GPU texture and forget the driver*/
        void detach();
        SDL_GPUSampler* getSampler() const;

    protected:
        void* _getRestorableObject() override { return this; }
        void upload(int x, int y, const ImageData& src);

        VideoDriverGPU* _driver;
        SDL_GPUDevice* _device;     // outlives the driver
        SDL_GPUTexture* _texture;
        bool _owned;
        TextureFormat _format;
        int _width;
        int _height;
        bool _linear;
        bool _clamp;

        std::vector<unsigned char> _data;
        int _lockFlags;
        Rect _lockRect;
    };
}
