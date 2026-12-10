#include "ShaderProgram.h"
#include "VideoDriver.h"
#include "log.h"
#include <string.h>

namespace hydrogen
{
    struct ShaderSet
    {
        const ShaderProgramDesc* programs;
        int count;
    };

    static std::vector<ShaderSet>& shaderSets()
    {
        static std::vector<ShaderSet> sets;
        return sets;
    }

    void ShaderProgram::addShaders(const ShaderProgramDesc* programs, int count)
    {
        ShaderSet s = {programs, count};
        shaderSets().push_back(s);
    }

    const ShaderProgramDesc* ShaderProgram::findShaders(const char* name)
    {
        std::vector<ShaderSet>& sets = shaderSets();
        for (size_t i = 0; i < sets.size(); ++i)
            for (int j = 0; j < sets[i].count; ++j)
                if (!strcmp(sets[i].programs[j].name, name))
                    return &sets[i].programs[j];
        return 0;
    }

    ShaderProgram* ShaderProgram::create(const char* name, int flags)
    {
        const ShaderProgramDesc* p = findShaders(name);
        if (!p)
        {
            logs::error("shader program '%s' not found", name);
            return 0;
        }
        if (flags < 0 || flags >= (1 << p->numFlags))
        {
            logs::error("shader program '%s' has no variant %d (it has %d flags)", name, flags, p->numFlags);
            return 0;
        }
        return new ShaderProgram(&p->variants[flags]);
    }

    ShaderProgram::ShaderProgram(const ShaderVariantDesc* desc): vsHandle(0), fsHandle(0), _desc(desc)
    {
        vsUniforms.resize(desc->vs.uniformBlockSize);
        fsUniforms.resize(desc->fs.uniformBlockSize);
        // an unset sampler reads texture unit 0, as in OpenGL
        for (int i = 0; i < MAX_SAMPLERS; ++i)
            samplerUnits[i] = 0;
    }

    ShaderProgram::~ShaderProgram()
    {
        if (IVideoDriver::instance)
            IVideoDriver::instance->releaseShaderProgram(this);
    }

    static bool write(const ShaderStageDesc& stage, std::vector<unsigned char>& block, const char* name, const void* data, int elementSize, int count)
    {
        for (int i = 0; i < stage.numUniforms; ++i)
        {
            const ShaderUniformDesc& u = stage.uniforms[i];
            if (strcmp(u.name, name))
                continue;

            // room for one element: the array stride, or up to the next uniform (or the end of the block)
            unsigned int room = u.stride;
            if (!room)
            {
                unsigned int next = (unsigned int)block.size();
                for (int k = 0; k < stage.numUniforms; ++k)
                    if (stage.uniforms[k].offset > u.offset && stage.uniforms[k].offset < next)
                        next = stage.uniforms[k].offset;
                room = next - u.offset;
            }
            if ((unsigned int)elementSize > room)
            {
                logs::error("uniform '%s' is smaller than the %d bytes written to it", name, elementSize);
                return true;
            }

            int n = count < (int)u.count ? count : (int)u.count;
            for (int j = 0; j < n; ++j)
            {
                unsigned int offset = u.offset + j * u.stride;
                if (offset + elementSize > block.size())
                    break;
                memcpy(&block[offset], (const char*)data + j * elementSize, elementSize);
            }
            return true;
        }
        return false;
    }

    bool ShaderProgram::setUniform(const char* name, const void* data, int elementSize, int count)
    {
        bool a = write(_desc->vs, vsUniforms, name, data, elementSize, count);
        bool b = write(_desc->fs, fsUniforms, name, data, elementSize, count);
        return a || b;
    }

    bool ShaderProgram::setSamplerUnit(const char* name, int unit)
    {
        const ShaderStageDesc& fs = _desc->fs;
        for (int i = 0; i < fs.numSamplers; ++i)
        {
            if (!strcmp(fs.samplers[i].name, name))
            {
                unsigned int binding = fs.samplers[i].binding;
                if (binding >= MAX_SAMPLERS || unit < 0 || unit >= MAX_SAMPLERS)
                {
                    logs::error("sampler '%s': binding %u or unit %d is out of range", name, binding, unit);
                    return true;
                }
                samplerUnits[binding] = unit;
                return true;
            }
        }
        return false;
    }
}
