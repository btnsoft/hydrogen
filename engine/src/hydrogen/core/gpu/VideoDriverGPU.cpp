#include "VideoDriverGPU.h"
#include "NativeTextureGPU.h"
#include "../log.h"
#include "../../Image.h"
#include "../../math/Color.h"
#include "../Autopilot.h"
#include <stdlib.h>
#include <string.h>

namespace hydrogen
{
    static const SDL_GPUTextureFormat TARGET_FORMAT = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;

    void VertexDeclarationGPU::init(bvertex_format fmt)
    {
        bformat = fmt;
        int i = 0;
        int offset = 0;
        Element* dest = elements;

        if (fmt & VERTEX_POSITION)
        {
            strcpy(dest->name, "position");
            dest->format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
            dest->offset = offset;
            offset += sizeof(float) * 3;
            ++i;
            ++dest;
        }

        if (fmt & VERTEX_COLOR)
        {
            strcpy(dest->name, "color");
            dest->format = SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM;
            dest->offset = offset;
            offset += 4;
            ++i;
            ++dest;
        }

        static const SDL_GPUVertexElementFormat floats[] =
        {
            SDL_GPU_VERTEXELEMENTFORMAT_INVALID,
            SDL_GPU_VERTEXELEMENTFORMAT_FLOAT,
            SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,
            SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,
            SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4,
        };

        int numTexCoords = numTextureCoordinates(fmt);
        for (int j = 0; j < numTexCoords; ++j)
        {
            int coordSize = texCoordSize(j, fmt);
            if (j == 0)
                strcpy(dest->name, "uv");
            else
                snprintf(dest->name, sizeof(dest->name), "uv%d", j + 1);
            dest->format = floats[coordSize];
            dest->offset = offset;
            offset += sizeof(float) * coordSize;
            ++i;
            ++dest;
        }

        int userSize = userDataSize(fmt);
        if (userSize > 0)
        {
            strcpy(dest->name, "user");
            dest->format = floats[userSize];
            dest->offset = offset;
            offset += sizeof(float) * userSize;
            ++i;
            ++dest;
        }

        numElements = i;
        size = offset;
    }

    bool VideoDriverGPU::Pipeline::operator < (const Pipeline& p) const
    {
        if (program != p.program)
            return program < p.program;
        if (format != p.format)
            return format < p.format;
        if (primitive != p.primitive)
            return primitive < p.primitive;
        return blend < p.blend;
    }

    VideoDriverGPU::VideoDriverGPU(SDL_GPUDevice* device, SDL_Window* window):
        _device(device), _window(window), _cmd(0),
        _backbuffer(0), _backbufferW(0), _backbufferH(0),
        _program(0), _scissorEnabled(false), _blendEnabled(false), _blendSrc(BT_ONE), _blendDest(BT_ZERO),
        _recordedTarget(0), _pendingUploads(0),
        _vertexBuffer(0), _vertexCapacity(0), _indexBuffer(0), _indexCapacity(0), _transfer(0), _transferCapacity(0)
    {
        _shaderFormat = SDL_GetGPUShaderFormats(device);
        memset(_samplers, 0, sizeof(_samplers));

        _windowRT = new NativeTextureGPU(this);
        _rt = _windowRT;
        ensureBackbuffer();

        // bound when a shader samples a unit with no texture
        _white = new NativeTextureGPU(this);
        unsigned int white = 0xFFFFFFFF;
        _white->init(ImageData(1, 1, 4, TF_R8G8B8A8, &white), false);
    }

    VideoDriverGPU::~VideoDriverGPU()
    {
        finish();
        SDL_WaitForGPUIdle(_device);

        for (std::map<Pipeline, SDL_GPUGraphicsPipeline*>::iterator i = _pipelines.begin(); i != _pipelines.end(); ++i)
            if (i->second)
                SDL_ReleaseGPUGraphicsPipeline(_device, i->second);
        _pipelines.clear();

        // programs and textures still alive (globals, leaks) must not touch the device after it is destroyed
        std::set<ShaderProgram*> programs;
        programs.swap(_programs);
        for (std::set<ShaderProgram*>::iterator i = programs.begin(); i != programs.end(); ++i)
        {
            ShaderProgram* p = *i;
            if (p->vsHandle)
                SDL_ReleaseGPUShader(_device, (SDL_GPUShader*)p->vsHandle);
            if (p->fsHandle)
                SDL_ReleaseGPUShader(_device, (SDL_GPUShader*)p->fsHandle);
            p->vsHandle = 0;
            p->fsHandle = 0;
        }

        for (int i = 0; i < 4; ++i)
            if (_samplers[i])
                SDL_ReleaseGPUSampler(_device, _samplers[i]);

        for (int i = 0; i < ShaderProgram::MAX_SAMPLERS; ++i)
            _textures[i] = 0;
        _white = 0;
        _rt = 0;
        _windowRT = 0;

        std::set<NativeTextureGPU*> textures;
        textures.swap(_liveTextures);
        for (std::set<NativeTextureGPU*>::iterator i = textures.begin(); i != textures.end(); ++i)
            (*i)->detach();

        if (_vertexBuffer)
            SDL_ReleaseGPUBuffer(_device, _vertexBuffer);
        if (_indexBuffer)
            SDL_ReleaseGPUBuffer(_device, _indexBuffer);
        if (_transfer)
            SDL_ReleaseGPUTransferBuffer(_device, _transfer);
        if (_backbuffer)
            SDL_ReleaseGPUTexture(_device, _backbuffer);
    }

    spNativeTexture VideoDriverGPU::createTexture()
    {
        return new NativeTextureGPU(this);
    }

    SDL_GPUCommandBuffer* VideoDriverGPU::getCommandBuffer()
    {
        if (!_cmd)
        {
            _cmd = SDL_AcquireGPUCommandBuffer(_device);
            if (!_cmd)
                logs::error("SDL_AcquireGPUCommandBuffer: %s", SDL_GetError());
        }
        return _cmd;
    }

    void VideoDriverGPU::ensureBackbuffer()
    {
        int w = 0, h = 0;
        SDL_GetWindowSizeInPixels(_window, &w, &h);
        if (w <= 0 || h <= 0)
            return;
        if (_backbuffer && w == _backbufferW && h == _backbufferH)
            return;

        flush();
        if (_backbuffer)
            SDL_ReleaseGPUTexture(_device, _backbuffer);

        SDL_GPUTextureCreateInfo info;
        SDL_zero(info);
        info.type = SDL_GPU_TEXTURETYPE_2D;
        info.format = TARGET_FORMAT;
        info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
        info.width = w;
        info.height = h;
        info.layer_count_or_depth = 1;
        info.num_levels = 1;
        _backbuffer = SDL_CreateGPUTexture(_device, &info);
        if (!_backbuffer)
        {
            logs::error("can't create the window backbuffer %dx%d: %s", w, h, SDL_GetError());
            _backbufferW = _backbufferH = 0;
            return;
        }
        _backbufferW = w;
        _backbufferH = h;

        // start black instead of whatever memory the GPU hands out
        SDL_GPUColorTargetInfo ct;
        SDL_zero(ct);
        ct.texture = _backbuffer;
        ct.load_op = SDL_GPU_LOADOP_CLEAR;
        ct.store_op = SDL_GPU_STOREOP_STORE;
        ct.clear_color.a = 1;
        SDL_EndGPURenderPass(SDL_BeginGPURenderPass(getCommandBuffer(), &ct, 1, 0));
    }

    void VideoDriverGPU::beginFrame()
    {
        ensureBackbuffer();
    }

    void VideoDriverGPU::submit()
    {
        flush();
        if (_cmd)
            SDL_SubmitGPUCommandBuffer(_cmd);
        _cmd = 0;
        _pendingUploads = 0;
    }

    void VideoDriverGPU::uploaded(unsigned int bytes)
    {
        _pendingUploads += bytes;
        // loading many atlases in one frame would otherwise keep all of their staging copies until present
        if (_pendingUploads > 32 * 1024 * 1024)
            submit();
    }

    SDL_GPUTexture* VideoDriverGPU::currentTarget(int* w, int* h) const
    {
        if (_rt == _windowRT || !_rt)
        {
            if (w) *w = _backbufferW;
            if (h) *h = _backbufferH;
            return _backbuffer;
        }
        if (w) *w = _rt->getWidth();
        if (h) *h = _rt->getHeight();
        return _rt->getTexture();
    }

    SDL_GPUSampler* VideoDriverGPU::getSampler(bool linear, bool clamp)
    {
        int i = (linear ? 1 : 0) | (clamp ? 2 : 0);
        if (!_samplers[i])
        {
            SDL_GPUSamplerCreateInfo info;
            SDL_zero(info);
            info.min_filter = info.mag_filter = linear ? SDL_GPU_FILTER_LINEAR : SDL_GPU_FILTER_NEAREST;
            info.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
            SDL_GPUSamplerAddressMode mode = clamp ? SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE : SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
            info.address_mode_u = info.address_mode_v = info.address_mode_w = mode;
            _samplers[i] = SDL_CreateGPUSampler(_device, &info);
        }
        return _samplers[i];
    }

    // ---- state

    void VideoDriverGPU::getViewport(Rect& r) const
    {
        r = _viewport;
    }

    bool VideoDriverGPU::getScissorRect(Rect& r) const
    {
        r = _scissor;
        return _scissorEnabled;
    }

    spNativeTexture VideoDriverGPU::getRenderTarget() const
    {
        return _rt;
    }

    const VertexDeclaration* VideoDriverGPU::getVertexDeclaration(bvertex_format fmt) const
    {
        return _vdeclarations.get(fmt);
    }

    void VideoDriverGPU::setScissorRect(const Rect* r)
    {
        _scissorEnabled = r != 0;
        if (r)
            _scissor = *r;
    }

    void VideoDriverGPU::setDefaultSettings()
    {
        _scissorEnabled = false;
        _blendEnabled = false;
    }

    void VideoDriverGPU::setViewport(const Rect& viewport)
    {
        _viewport = viewport;
    }

    void VideoDriverGPU::setRenderTarget(spNativeTexture rt)
    {
        _rt = rt ? safeSpCast<NativeTextureGPU>(rt) : _windowRT;
    }

    void VideoDriverGPU::setShaderProgram(ShaderProgram* p)
    {
        _program = p;
    }

    void VideoDriverGPU::setTexture(int sampler, spNativeTexture t)
    {
        if (sampler < 0 || sampler >= ShaderProgram::MAX_SAMPLERS)
        {
            logs::error("texture unit %d is out of range", sampler);
            return;
        }
        _textures[sampler] = t;
    }

    void VideoDriverGPU::setState(STATE state, unsigned int value)
    {
        if (state == STATE_BLEND)
            _blendEnabled = value != 0;
        // face culling is never enabled by the engine
    }

    void VideoDriverGPU::setBlendFunc(BLEND_TYPE src, BLEND_TYPE dest)
    {
        _blendSrc = src;
        _blendDest = dest;
    }

    void VideoDriverGPU::begin(const Rect& viewport, const Color* color)
    {
        _viewport = viewport;
        _scissorEnabled = false;
        if (color)
            clear(*color);
    }

    void VideoDriverGPU::clear(const Color& color)
    {
        int w = 0, h = 0;
        SDL_GPUTexture* target = currentTarget(&w, &h);
        if (!target)
            return;
        Vector4 c = color.toVector();

        Command cmd;
        memset(&cmd, 0, sizeof(cmd));
        cmd.type = Command::TARGET;
        cmd.target = target;
        cmd.clear = true;
        cmd.clearColor.r = c.x;
        cmd.clearColor.g = c.y;
        cmd.clearColor.b = c.z;
        cmd.clearColor.a = c.w;
        cmd.scissorRect.w = w;
        cmd.scissorRect.h = h;
        _commands.push_back(cmd);
        _keepAlive.push_back(_rt);
        _recordedTarget = target;
    }

    // ---- uniforms

    void VideoDriverGPU::setUniform(const char* id, const Vector4* v, int num)
    {
        if (_program)
            _program->setUniform(id, v, sizeof(Vector4), num);
    }

    void VideoDriverGPU::setUniform(const char* id, const Vector3* v, int num)
    {
        if (_program)
            _program->setUniform(id, v, sizeof(Vector3), num);
    }

    void VideoDriverGPU::setUniform(const char* id, const Vector2* v, int num)
    {
        if (_program)
            _program->setUniform(id, v, sizeof(Vector2), num);
    }

    void VideoDriverGPU::setUniform(const char* id, const Matrix* v, int num)
    {
        if (_program)
            _program->setUniform(id, v, sizeof(Matrix), num);
    }

    void VideoDriverGPU::setUniform(const char* id, float v)
    {
        if (_program)
            _program->setUniform(id, &v, sizeof(float), 1);
    }

    void VideoDriverGPU::setUniformInt(const char* id, int v)
    {
        if (!_program)
            return;
        if (!_program->setSamplerUnit(id, v))
            _program->setUniform(id, &v, sizeof(int), 1);
    }

    // ---- shaders and pipelines

    SDL_GPUShader* VideoDriverGPU::createShader(const ShaderStageDesc& stage, SDL_GPUShaderStage type)
    {
        SDL_GPUShaderCreateInfo info;
        SDL_zero(info);
        if ((_shaderFormat & SDL_GPU_SHADERFORMAT_DXIL) && stage.dxil)
        {
            info.format = SDL_GPU_SHADERFORMAT_DXIL;
            info.code = stage.dxil;
            info.code_size = stage.dxilSize;
            info.entrypoint = "main";
        }
        else if (_shaderFormat & SDL_GPU_SHADERFORMAT_MSL)
        {
            info.format = SDL_GPU_SHADERFORMAT_MSL;
            info.code = (const Uint8*)stage.msl;
            info.code_size = stage.mslSize;
            info.entrypoint = "main0";
        }
        else if (_shaderFormat & SDL_GPU_SHADERFORMAT_SPIRV)
        {
            info.format = SDL_GPU_SHADERFORMAT_SPIRV;
            info.code = stage.spirv;
            info.code_size = stage.spirvSize;
            info.entrypoint = "main";
        }
        else
        {
            logs::error("the GPU device takes none of the compiled shader formats");
            return 0;
        }
        info.stage = type;
        info.num_samplers = stage.numSamplers;
        info.num_uniform_buffers = stage.uniformBlockSize ? 1 : 0;

        SDL_GPUShader* shader = SDL_CreateGPUShader(_device, &info);
        if (!shader)
            logs::error("SDL_CreateGPUShader: %s", SDL_GetError());
        return shader;
    }

    static SDL_GPUBlendFactor blendFactor(IVideoDriver::BLEND_TYPE t)
    {
        switch (t)
        {
            case IVideoDriver::BT_ZERO: return SDL_GPU_BLENDFACTOR_ZERO;
            case IVideoDriver::BT_ONE: return SDL_GPU_BLENDFACTOR_ONE;
            case IVideoDriver::BT_SRC_COLOR: return SDL_GPU_BLENDFACTOR_SRC_COLOR;
            case IVideoDriver::BT_ONE_MINUS_SRC_COLOR: return SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_COLOR;
            case IVideoDriver::BT_SRC_ALPHA: return SDL_GPU_BLENDFACTOR_SRC_ALPHA;
            case IVideoDriver::BT_ONE_MINUS_SRC_ALPHA: return SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
            case IVideoDriver::BT_DST_ALPHA: return SDL_GPU_BLENDFACTOR_DST_ALPHA;
            case IVideoDriver::BT_DST_COLOR: return SDL_GPU_BLENDFACTOR_DST_COLOR;
            case IVideoDriver::BT_ONE_MINUS_DST_ALPHA: return SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_ALPHA;
            case IVideoDriver::BT_ONE_MINUS_DST_COLOR: return SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_COLOR;
        }
        return SDL_GPU_BLENDFACTOR_ONE;
    }

    SDL_GPUGraphicsPipeline* VideoDriverGPU::getPipeline(const VertexDeclarationGPU* decl, SDL_GPUPrimitiveType primitive)
    {
        Pipeline key;
        key.program = _program;
        key.format = decl->bformat;
        key.primitive = primitive;
        key.blend = _blendEnabled ? (1 + ((unsigned int)_blendSrc << 8) + (unsigned int)_blendDest) : 0;

        std::map<Pipeline, SDL_GPUGraphicsPipeline*>::iterator it = _pipelines.find(key);
        if (it != _pipelines.end())
            return it->second;

        const ShaderVariantDesc* desc = _program->getDesc();
        if (!_program->vsHandle)
            _program->vsHandle = createShader(desc->vs, SDL_GPU_SHADERSTAGE_VERTEX);
        if (!_program->fsHandle)
            _program->fsHandle = createShader(desc->fs, SDL_GPU_SHADERSTAGE_FRAGMENT);
        if (!_program->vsHandle || !_program->fsHandle)
        {
            // remember the failure so it is reported once, not on every draw
            _pipelines[key] = 0;
            return 0;
        }
        _programs.insert(_program);

        SDL_GPUVertexBufferDescription vb;
        SDL_zero(vb);
        vb.slot = 0;
        vb.pitch = decl->size;
        vb.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;

        SDL_GPUVertexAttribute attributes[8];
        int numAttributes = 0;
        for (int i = 0; i < desc->numInputs; ++i)
        {
            const ShaderInputDesc& in = desc->inputs[i];
            const VertexDeclarationGPU::Element* el = 0;
            for (int j = 0; j < decl->numElements; ++j)
                if (!strcmp(decl->elements[j].name, in.name))
                    el = &decl->elements[j];
            if (!el)
            {
                logs::error("vertex format has no '%s' for the shader", in.name);
                continue;
            }
            SDL_GPUVertexAttribute& a = attributes[numAttributes++];
            a.location = in.location;
            a.buffer_slot = 0;
            a.format = el->format;
            a.offset = el->offset;
        }

        SDL_GPUColorTargetDescription target;
        SDL_zero(target);
        target.format = TARGET_FORMAT;
        if (_blendEnabled)
        {
            SDL_GPUColorTargetBlendState& b = target.blend_state;
            b.enable_blend = true;
            b.src_color_blendfactor = b.src_alpha_blendfactor = blendFactor(_blendSrc);
            b.dst_color_blendfactor = b.dst_alpha_blendfactor = blendFactor(_blendDest);
            b.color_blend_op = b.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
        }

        SDL_GPUGraphicsPipelineCreateInfo info;
        SDL_zero(info);
        info.vertex_shader = (SDL_GPUShader*)_program->vsHandle;
        info.fragment_shader = (SDL_GPUShader*)_program->fsHandle;
        info.vertex_input_state.vertex_buffer_descriptions = &vb;
        info.vertex_input_state.num_vertex_buffers = 1;
        info.vertex_input_state.vertex_attributes = attributes;
        info.vertex_input_state.num_vertex_attributes = numAttributes;
        info.primitive_type = primitive;
        info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
        info.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
        info.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
        // depth clamping is not requested at device creation, so clip
        info.rasterizer_state.enable_depth_clip = true;
        info.target_info.color_target_descriptions = &target;
        info.target_info.num_color_targets = 1;

        SDL_GPUGraphicsPipeline* pipeline = SDL_CreateGPUGraphicsPipeline(_device, &info);
        if (!pipeline)
            logs::error("SDL_CreateGPUGraphicsPipeline: %s", SDL_GetError());
        _pipelines[key] = pipeline;
        return pipeline;
    }

    void VideoDriverGPU::releaseShaderProgram(ShaderProgram* p)
    {
        // recorded draws may still use it
        flush();

        for (std::map<Pipeline, SDL_GPUGraphicsPipeline*>::iterator i = _pipelines.begin(); i != _pipelines.end();)
        {
            if (i->first.program == p)
            {
                if (i->second)
                    SDL_ReleaseGPUGraphicsPipeline(_device, i->second);
                _pipelines.erase(i++);
            }
            else
                ++i;
        }

        if (p->vsHandle)
            SDL_ReleaseGPUShader(_device, (SDL_GPUShader*)p->vsHandle);
        if (p->fsHandle)
            SDL_ReleaseGPUShader(_device, (SDL_GPUShader*)p->fsHandle);
        p->vsHandle = 0;
        p->fsHandle = 0;
        _programs.erase(p);

        if (_program == p)
            _program = 0;
    }

    // ---- drawing

    void VideoDriverGPU::draw(PRIMITIVE_TYPE pt, const VertexDeclaration* decl, const void* verticesData, unsigned int verticesDataSize)
    {
        addDraw(pt, decl, verticesData, verticesDataSize, 0, 0);
    }

    void VideoDriverGPU::draw(PRIMITIVE_TYPE pt, const VertexDeclaration* decl, const void* verticesData, unsigned int verticesDataSize, const unsigned short* indicesData, unsigned int numIndices)
    {
        addDraw(pt, decl, verticesData, verticesDataSize, indicesData, numIndices);
    }

    void VideoDriverGPU::addDraw(PRIMITIVE_TYPE pt, const VertexDeclaration* decl_, const void* verticesData, unsigned int verticesDataSize,
                                 const unsigned short* indices, unsigned int numIndices)
    {
        HY_ASSERT(verticesDataSize > 0);
        HY_ASSERT((verticesDataSize % decl_->size) == 0);

        if (!_program)
        {
            logs::error("draw without a shader program");
            return;
        }

        const VertexDeclarationGPU* decl = static_cast<const VertexDeclarationGPU*>(decl_);
        unsigned int numVertices = verticesDataSize / decl->size;
        unsigned int count = indices ? numIndices : numVertices;

        // line loops and triangle fans don't exist on modern GPUs: turn them into indexed strips and lists
        SDL_GPUPrimitiveType primitive = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        std::vector<unsigned short> converted;
        switch (pt)
        {
            case PT_POINTS: primitive = SDL_GPU_PRIMITIVETYPE_POINTLIST; break;
            case PT_LINES: primitive = SDL_GPU_PRIMITIVETYPE_LINELIST; break;
            case PT_LINE_STRIP: primitive = SDL_GPU_PRIMITIVETYPE_LINESTRIP; break;
            case PT_TRIANGLES: primitive = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST; break;
            case PT_TRIANGLE_STRIP: primitive = SDL_GPU_PRIMITIVETYPE_TRIANGLESTRIP; break;
            case PT_LINE_LOOP:
                primitive = SDL_GPU_PRIMITIVETYPE_LINESTRIP;
                for (unsigned int i = 0; i < count; ++i)
                    converted.push_back(indices ? indices[i] : (unsigned short)i);
                if (count)
                    converted.push_back(indices ? indices[0] : 0);
                break;
            case PT_TRIANGLE_FAN:
                primitive = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
                for (unsigned int i = 1; i + 1 < count; ++i)
                {
                    converted.push_back(indices ? indices[0] : 0);
                    converted.push_back(indices ? indices[i] : (unsigned short)i);
                    converted.push_back(indices ? indices[i + 1] : (unsigned short)(i + 1));
                }
                break;
            default:
                HY_ASSERT(!"unknown primitive type");
                return;
        }
        if (!converted.empty())
        {
            indices = &converted.front();
            count = numIndices = (unsigned int)converted.size();
        }
        if (!count)
            return;

        int tw = 0, th = 0;
        SDL_GPUTexture* target = currentTarget(&tw, &th);
        if (!target)
            return;

        Command cmd;
        memset(&cmd, 0, sizeof(cmd));
        cmd.type = Command::DRAW;

        if (_scissorEnabled)
        {
            // keep it inside the target, Metal and Vulkan reject anything else
            int x0 = std::max(_scissor.getX(), 0);
            int y0 = std::max(_scissor.getY(), 0);
            int x1 = std::min(_scissor.getRight(), tw);
            int y1 = std::min(_scissor.getBottom(), th);
            if (x1 <= x0 || y1 <= y0)
                return;
            cmd.scissor = true;
            cmd.scissorRect.x = x0;
            cmd.scissorRect.y = y0;
            cmd.scissorRect.w = x1 - x0;
            cmd.scissorRect.h = y1 - y0;
        }
        else
        {
            cmd.scissorRect.w = tw;
            cmd.scissorRect.h = th;
        }

        cmd.pipeline = getPipeline(decl, primitive);
        if (!cmd.pipeline)
            return;

        if (target != _recordedTarget)
        {
            Command t;
            memset(&t, 0, sizeof(t));
            t.type = Command::TARGET;
            t.target = target;
            t.scissorRect.w = tw;
            t.scissorRect.h = th;
            _commands.push_back(t);
            _keepAlive.push_back(_rt);
            _recordedTarget = target;
        }

        cmd.viewport.x = (float)_viewport.getX();
        cmd.viewport.y = (float)_viewport.getY();
        cmd.viewport.w = (float)_viewport.getWidth();
        cmd.viewport.h = (float)_viewport.getHeight();
        cmd.viewport.min_depth = 0;
        cmd.viewport.max_depth = 1;

        // uniforms are copied as they are now
        cmd.vsUniformsSize = (unsigned int)_program->vsUniforms.size();
        cmd.vsUniforms = (unsigned int)_uniforms.size();
        _uniforms.insert(_uniforms.end(), _program->vsUniforms.begin(), _program->vsUniforms.end());
        cmd.fsUniformsSize = (unsigned int)_program->fsUniforms.size();
        cmd.fsUniforms = (unsigned int)_uniforms.size();
        _uniforms.insert(_uniforms.end(), _program->fsUniforms.begin(), _program->fsUniforms.end());

        const ShaderStageDesc& fs = _program->getDesc()->fs;
        cmd.numSamplers = fs.numSamplers;
        for (int b = 0; b < fs.numSamplers; ++b)
        {
            int unit = _program->samplerUnits[b];
            NativeTextureGPU* t = unit >= 0 && unit < ShaderProgram::MAX_SAMPLERS ? safeCast<NativeTextureGPU*>(_textures[unit].get()) : 0;
            if (!t || !t->getTexture())
                t = _white.get();
            cmd.samplers[b].texture = t->getTexture();
            cmd.samplers[b].sampler = t->getSampler();
            _keepAlive.push_back(t);
        }

        // vertex data, 16-byte aligned so every format can be bound at its offset
        size_t vo = (_vertices.size() + 15) & ~(size_t)15;
        _vertices.resize(vo + verticesDataSize);
        memcpy(&_vertices[vo], verticesData, verticesDataSize);
        cmd.vertexOffset = (unsigned int)vo;

        cmd.count = count;
        cmd.indexed = indices != 0;
        if (indices)
        {
            cmd.firstIndex = (unsigned int)_indices.size();
            _indices.insert(_indices.end(), indices, indices + numIndices);
        }

        _commands.push_back(cmd);
        _debugAddPrimitives(pt, count);
    }

    void VideoDriverGPU::reserve(SDL_GPUBuffer*& buffer, unsigned int& capacity, unsigned int size, SDL_GPUBufferUsageFlags usage)
    {
        if (buffer && capacity >= size)
            return;
        if (buffer)
            SDL_ReleaseGPUBuffer(_device, buffer);
        capacity = std::max(size, capacity * 2);
        capacity = std::max(capacity, 64u * 1024u);
        SDL_GPUBufferCreateInfo info;
        SDL_zero(info);
        info.usage = usage;
        info.size = capacity;
        buffer = SDL_CreateGPUBuffer(_device, &info);
        if (!buffer)
        {
            logs::error("SDL_CreateGPUBuffer(%u): %s", capacity, SDL_GetError());
            capacity = 0;
        }
    }

    void VideoDriverGPU::dropRecorded()
    {
        _commands.clear();
        _vertices.clear();
        _indices.clear();
        _uniforms.clear();
        _keepAlive.clear();
        _recordedTarget = 0;
    }

    void VideoDriverGPU::flush()
    {
        if (_commands.empty())
            return;

        SDL_GPUCommandBuffer* cmdbuf = getCommandBuffer();
        if (!cmdbuf)
        {
            dropRecorded();
            return;
        }

        unsigned int vsize = (unsigned int)_vertices.size();
        unsigned int isize = (unsigned int)(_indices.size() * sizeof(unsigned short));
        unsigned int ioffset = (vsize + 15) & ~15u;
        unsigned int total = ioffset + isize;

        if (total)
        {
            if (vsize)
                reserve(_vertexBuffer, _vertexCapacity, vsize, SDL_GPU_BUFFERUSAGE_VERTEX);
            if (isize)
                reserve(_indexBuffer, _indexCapacity, isize, SDL_GPU_BUFFERUSAGE_INDEX);

            if (!_transfer || _transferCapacity < total)
            {
                if (_transfer)
                    SDL_ReleaseGPUTransferBuffer(_device, _transfer);
                _transferCapacity = std::max(total, _transferCapacity * 2);
                SDL_GPUTransferBufferCreateInfo tbi;
                SDL_zero(tbi);
                tbi.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
                tbi.size = _transferCapacity;
                _transfer = SDL_CreateGPUTransferBuffer(_device, &tbi);
                if (!_transfer)
                    _transferCapacity = 0;
            }

            unsigned char* p = _transfer ? (unsigned char*)SDL_MapGPUTransferBuffer(_device, _transfer, true) : 0;
            if (!p || (vsize && !_vertexBuffer) || (isize && !_indexBuffer))
            {
                // out of memory: skip this batch rather than crash
                logs::error("can't upload %u bytes of vertices: %s", total, SDL_GetError());
                dropRecorded();
                return;
            }
            if (vsize)
                memcpy(p, &_vertices[0], vsize);
            if (isize)
                memcpy(p + ioffset, &_indices[0], isize);
            SDL_UnmapGPUTransferBuffer(_device, _transfer);

            SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmdbuf);
            SDL_GPUTransferBufferLocation from;
            SDL_GPUBufferRegion to;
            if (vsize)
            {
                from.transfer_buffer = _transfer;
                from.offset = 0;
                to.buffer = _vertexBuffer;
                to.offset = 0;
                to.size = vsize;
                SDL_UploadToGPUBuffer(copy, &from, &to, true);
            }
            if (isize)
            {
                from.transfer_buffer = _transfer;
                from.offset = ioffset;
                to.buffer = _indexBuffer;
                to.offset = 0;
                to.size = isize;
                SDL_UploadToGPUBuffer(copy, &from, &to, true);
            }
            SDL_EndGPUCopyPass(copy);
        }

        SDL_GPURenderPass* pass = 0;
        SDL_GPUTexture* passTarget = 0;
        SDL_GPUGraphicsPipeline* boundPipeline = 0;

        for (size_t i = 0; i < _commands.size(); ++i)
        {
            const Command& c = _commands[i];
            if (c.type == Command::TARGET)
            {
                if (pass)
                    SDL_EndGPURenderPass(pass);
                pass = 0;
                passTarget = c.target;
                if (c.clear)
                {
                    SDL_GPUColorTargetInfo ct;
                    SDL_zero(ct);
                    ct.texture = c.target;
                    ct.load_op = SDL_GPU_LOADOP_CLEAR;
                    ct.store_op = SDL_GPU_STOREOP_STORE;
                    ct.clear_color = c.clearColor;
                    pass = SDL_BeginGPURenderPass(cmdbuf, &ct, 1, 0);
                    boundPipeline = 0;
                    if (isize)
                    {
                        SDL_GPUBufferBinding ib = {_indexBuffer, 0};
                        SDL_BindGPUIndexBuffer(pass, &ib, SDL_GPU_INDEXELEMENTSIZE_16BIT);
                    }
                }
                continue;
            }

            if (!pass)
            {
                SDL_GPUColorTargetInfo ct;
                SDL_zero(ct);
                ct.texture = passTarget;
                ct.load_op = SDL_GPU_LOADOP_LOAD;
                ct.store_op = SDL_GPU_STOREOP_STORE;
                pass = SDL_BeginGPURenderPass(cmdbuf, &ct, 1, 0);
                boundPipeline = 0;
                if (isize)
                {
                    SDL_GPUBufferBinding ib = {_indexBuffer, 0};
                    SDL_BindGPUIndexBuffer(pass, &ib, SDL_GPU_INDEXELEMENTSIZE_16BIT);
                }
            }

            if (c.pipeline != boundPipeline)
            {
                SDL_BindGPUGraphicsPipeline(pass, c.pipeline);
                boundPipeline = c.pipeline;
            }
            SDL_SetGPUViewport(pass, &c.viewport);
            SDL_SetGPUScissor(pass, &c.scissorRect);

            if (c.vsUniformsSize)
                SDL_PushGPUVertexUniformData(cmdbuf, 0, &_uniforms[c.vsUniforms], c.vsUniformsSize);
            if (c.fsUniformsSize)
                SDL_PushGPUFragmentUniformData(cmdbuf, 0, &_uniforms[c.fsUniforms], c.fsUniformsSize);
            if (c.numSamplers)
                SDL_BindGPUFragmentSamplers(pass, 0, c.samplers, c.numSamplers);

            SDL_GPUBufferBinding vb = {_vertexBuffer, c.vertexOffset};
            SDL_BindGPUVertexBuffers(pass, 0, &vb, 1);

            if (c.indexed)
                SDL_DrawGPUIndexedPrimitives(pass, c.count, 1, c.firstIndex, 0, 0);
            else
                SDL_DrawGPUPrimitives(pass, c.count, 1, 0, 0);
        }

        if (pass)
            SDL_EndGPURenderPass(pass);

        dropRecorded();
    }

    void VideoDriverGPU::finish()
    {
        flush();
        if (!_cmd)
            return;
        SDL_GPUFence* fence = SDL_SubmitGPUCommandBufferAndAcquireFence(_cmd);
        _cmd = 0;
        _pendingUploads = 0;
        if (fence)
        {
            SDL_WaitForGPUFences(_device, true, &fence, 1);
            SDL_ReleaseGPUFence(_device, fence);
        }
    }

    void VideoDriverGPU::present()
    {
        if (autopilot::active() && !getenv("HYDROGEN_SHOW"))
        {
            // the window is hidden: render to the backbuffer only, one frame at a time
            finish();
            return;
        }
        flush();
        SDL_GPUCommandBuffer* cmdbuf = getCommandBuffer();
        if (!cmdbuf)
            return;

        SDL_GPUTexture* swapchain = 0;
        Uint32 w = 0, h = 0;
        if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmdbuf, _window, &swapchain, &w, &h))
            logs::error("SDL_WaitAndAcquireGPUSwapchainTexture: %s", SDL_GetError());

        if (swapchain && _backbuffer)
        {
            // the backbuffer is stored bottom row first, like an OpenGL framebuffer
            SDL_GPUBlitInfo blit;
            SDL_zero(blit);
            blit.source.texture = _backbuffer;
            blit.source.w = _backbufferW;
            blit.source.h = _backbufferH;
            blit.destination.texture = swapchain;
            blit.destination.w = w;
            blit.destination.h = h;
            blit.load_op = SDL_GPU_LOADOP_DONT_CARE;
            blit.flip_mode = SDL_FLIP_VERTICAL;
            blit.filter = SDL_GPU_FILTER_NEAREST;
            SDL_BlitGPUTexture(cmdbuf, &blit);
        }

        SDL_SubmitGPUCommandBuffer(cmdbuf);
        _cmd = 0;
        _pendingUploads = 0;
    }

    bool VideoDriverGPU::download(SDL_GPUTexture* tex, int x, int y, int w, int h, std::vector<unsigned char>& out)
    {
        if (!tex || w <= 0 || h <= 0)
            return false;

        flush();
        unsigned int size = w * h * 4;
        SDL_GPUTransferBufferCreateInfo tbi;
        SDL_zero(tbi);
        tbi.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
        tbi.size = size;
        SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(_device, &tbi);
        SDL_GPUCommandBuffer* cmdbuf = getCommandBuffer();
        if (!tb || !cmdbuf)
        {
            if (tb)
                SDL_ReleaseGPUTransferBuffer(_device, tb);
            return false;
        }

        SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmdbuf);
        SDL_GPUTextureRegion from;
        SDL_zero(from);
        from.texture = tex;
        from.x = x;
        from.y = y;
        from.w = w;
        from.h = h;
        from.d = 1;
        SDL_GPUTextureTransferInfo to;
        SDL_zero(to);
        to.transfer_buffer = tb;
        to.pixels_per_row = w;
        to.rows_per_layer = h;
        SDL_DownloadFromGPUTexture(copy, &from, &to);
        SDL_EndGPUCopyPass(copy);
        finish();

        const unsigned char* p = (const unsigned char*)SDL_MapGPUTransferBuffer(_device, tb, false);
        if (p)
        {
            out.assign(p, p + size);
            SDL_UnmapGPUTransferBuffer(_device, tb);
        }
        SDL_ReleaseGPUTransferBuffer(_device, tb);
        return p != 0;
    }

    bool VideoDriverGPU::readPixels(Image& dest)
    {
        std::vector<unsigned char> data;
        if (!download(_backbuffer, 0, 0, _backbufferW, _backbufferH, data))
            return false;

        dest.init(_backbufferW, _backbufferH, TF_R8G8B8A8);
        ImageData im = dest.lock();
        int row = _backbufferW * 4;
        // stored bottom row first
        for (int y = 0; y < _backbufferH; ++y)
            memcpy(im.data + y * im.pitch, &data[(_backbufferH - 1 - y) * row], row);
        return true;
    }
}
