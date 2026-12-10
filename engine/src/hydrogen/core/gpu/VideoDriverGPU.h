#pragma once
#include "../../hydrogen-include.h"
#include "../VideoDriver.h"
#include "../VertexDeclaration.h"
#include "../ShaderProgram.h"
#include <SDL3/SDL_gpu.h>
#include <map>
#include <set>
#include <vector>

namespace hydrogen
{
    DECLARE_SMART(NativeTextureGPU, spNativeTextureGPU);

    class VertexDeclarationGPU: public VertexDeclaration
    {
    public:
        void init(bvertex_format);

        struct Element
        {
            char name[16];
            SDL_GPUVertexElementFormat format;
            int offset;
        };
        Element elements[8];
    };

    /**
    Renderer on the SDL3 GPU API (Metal, Vulkan, Direct3D 12).

    It keeps OpenGL's conventions so the rest of the engine is unchanged:
    images are stored bottom row first (shaders flip clip-space Y, the window is
    flipped when presented), viewport and scissor rects use the same numbers,
    and uniforms are set by name and kept per program.

    Draw calls are recorded and replayed in flush(): all vertex and index data of
    a batch is uploaded at once, then the render passes are encoded.
    */
    class VideoDriverGPU: public IVideoDriver
    {
    public:
        VideoDriverGPU(SDL_GPUDevice* device, SDL_Window* window);
        ~VideoDriverGPU();

        SDL_GPUDevice* getDevice() const { return _device; }

        /**command buffer for the current frame, acquired on demand*/
        SDL_GPUCommandBuffer* getCommandBuffer();
        /**encodes the recorded draws into the command buffer*/
        void flush();
        /**flushes, submits and waits until the GPU is done*/
        void finish();
        /**presents the frame to the window*/
        void present();
        /**starts a frame: follows the window size before anything is drawn*/
        void beginFrame();
        /**submits what is encoded so far without waiting; keeps staging memory bounded during bulk uploads*/
        void submit();
        /**called after a texture upload of the given size*/
        void uploaded(unsigned int bytes);

        // textures and programs are released with the driver, so none outlives the GPU device
        void addTexture(NativeTextureGPU* t) { _liveTextures.insert(t); }
        void removeTexture(NativeTextureGPU* t) { _liveTextures.erase(t); }

        void reset() override {}
        void restore() override {}
        bool isReady() const override { return true; }
        spNativeTexture createTexture() override;

        void clear(const Color& color) override;
        void begin(const Rect& viewport, const Color* color) override;
        void draw(PRIMITIVE_TYPE pt, const VertexDeclaration* decl, const void* verticesData, unsigned int verticesDataSize) override;
        void draw(PRIMITIVE_TYPE pt, const VertexDeclaration* decl, const void* verticesData, unsigned int verticesDataSize, const unsigned short* indicesData, unsigned int numIndices) override;

        void getViewport(Rect& r) const override;
        bool getScissorRect(Rect&) const override;
        spNativeTexture getRenderTarget() const override;
        ShaderProgram* getShaderProgram() const override { return _program; }
        const VertexDeclaration* getVertexDeclaration(bvertex_format) const override;

        void setScissorRect(const Rect*) override;
        void setDefaultSettings() override;
        void setViewport(const Rect& viewport) override;
        void setRenderTarget(spNativeTexture) override;
        void setShaderProgram(ShaderProgram*) override;
        void setTexture(int sampler, spNativeTexture) override;
        void setState(STATE, unsigned int value) override;
        void setBlendFunc(BLEND_TYPE src, BLEND_TYPE dest) override;

        void setUniform(const char* id, const Vector4* v, int num) override;
        void setUniform(const char* id, const Vector3* v, int num) override;
        void setUniform(const char* id, const Vector2* v, int num) override;
        void setUniform(const char* id, const Matrix* v, int num) override;
        void setUniform(const char* id, float v) override;
        void setUniformInt(const char* id, int v) override;

        bool readPixels(Image& dest) override;
        void releaseShaderProgram(ShaderProgram*) override;

        /**reads a texture back from the GPU, rows in GPU order*/
        bool download(SDL_GPUTexture* tex, int x, int y, int w, int h, std::vector<unsigned char>& out);

        SDL_GPUSampler* getSampler(bool linear, bool clamp);

    private:
        struct Pipeline
        {
            ShaderProgram* program;
            bvertex_format format;
            SDL_GPUPrimitiveType primitive;
            unsigned int blend;
            bool operator < (const Pipeline& p) const;
        };

        struct Command
        {
            enum Type {TARGET, DRAW} type;

            // TARGET
            SDL_GPUTexture* target;
            bool clear;
            SDL_FColor clearColor;

            // DRAW
            SDL_GPUGraphicsPipeline* pipeline;
            SDL_GPUViewport viewport;
            bool scissor;
            SDL_Rect scissorRect;
            unsigned int vsUniforms, vsUniformsSize;
            unsigned int fsUniforms, fsUniformsSize;
            SDL_GPUTextureSamplerBinding samplers[ShaderProgram::MAX_SAMPLERS];
            int numSamplers;
            unsigned int vertexOffset;
            unsigned int firstIndex;
            unsigned int count;
            bool indexed;
        };

        SDL_GPUShader* createShader(const ShaderStageDesc& stage, SDL_GPUShaderStage type);
        SDL_GPUGraphicsPipeline* getPipeline(const VertexDeclarationGPU* decl, SDL_GPUPrimitiveType primitive);
        void addDraw(PRIMITIVE_TYPE pt, const VertexDeclaration* decl, const void* verticesData, unsigned int verticesDataSize,
                     const unsigned short* indices, unsigned int numIndices);
        SDL_GPUTexture* currentTarget(int* w = 0, int* h = 0) const;
        void ensureBackbuffer();
        void reserve(SDL_GPUBuffer*& buffer, unsigned int& capacity, unsigned int size, SDL_GPUBufferUsageFlags usage);
        void dropRecorded();

        SDL_GPUDevice* _device;
        SDL_Window* _window;
        SDL_GPUShaderFormat _shaderFormat;
        SDL_GPUCommandBuffer* _cmd;

        SDL_GPUTexture* _backbuffer;
        int _backbufferW, _backbufferH;
        spNativeTextureGPU _windowRT;   // "no render target": the window
        spNativeTextureGPU _rt;
        spNativeTextureGPU _white;

        ShaderProgram* _program;
        spNativeTexture _textures[ShaderProgram::MAX_SAMPLERS];
        Rect _viewport;
        bool _scissorEnabled;
        Rect _scissor;
        bool _blendEnabled;
        BLEND_TYPE _blendSrc, _blendDest;

        // recorded frame
        std::vector<Command> _commands;
        std::vector<unsigned char> _vertices;
        std::vector<unsigned short> _indices;
        std::vector<unsigned char> _uniforms;
        SDL_GPUTexture* _recordedTarget;
        std::vector<spNativeTexture> _keepAlive;  // textures used by recorded commands
        unsigned int _pendingUploads;               // staging bytes held by the current command buffer
        std::set<NativeTextureGPU*> _liveTextures;
        std::set<ShaderProgram*> _programs;         // programs with GPU shaders

        SDL_GPUBuffer* _vertexBuffer;
        unsigned int _vertexCapacity;
        SDL_GPUBuffer* _indexBuffer;
        unsigned int _indexCapacity;
        SDL_GPUTransferBuffer* _transfer;
        unsigned int _transferCapacity;

        SDL_GPUSampler* _samplers[4];
        std::map<Pipeline, SDL_GPUGraphicsPipeline*> _pipelines;
        mutable VertexDeclarations<VertexDeclarationGPU> _vdeclarations;
    };
}
