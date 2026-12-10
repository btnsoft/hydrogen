#include "ShaderProgram.h"
#include "VideoDriver.h"
#include "log.h"
#include <string.h>

namespace oxygine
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
        OX_ASSERT(flags >= 0 && flags < (1 << p->numFlags));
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

            int n = count < (int)u.count ? count : (int)u.count;
            for (int j = 0; j < n; ++j)
            {
                unsigned int offset = u.offset + j * u.stride;
                OX_ASSERT(offset + elementSize <= block.size());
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
                samplerUnits[fs.samplers[i].binding] = unit;
                return true;
            }
        }
        return false;
    }
}
