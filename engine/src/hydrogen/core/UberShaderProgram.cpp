#include "UberShaderProgram.h"
#include "NativeTexture.h"
#include "vertex.h"
#include "ShaderProgram.h"
#include "VideoDriver.h"
#include "../STDRenderer.h"

namespace hydrogen
{
    UberShaderProgramBase::UberShaderProgramBase()
    {

    }

    void UberShaderProgramBase::init(const char* programName)
    {
        _name = programName;

        reg(CLOSURE(this, &UberShaderProgramBase::_restore), 0);
    }

    UberShaderProgramBase::~UberShaderProgramBase()
    {
        releaseShaders();
    }

    void UberShaderProgramBase::_restore(Restorable*, void*)
    {

    }

    void UberShaderProgramBase::release()
    {
        releaseShaders();
        unreg();
    }

    ShaderProgram* UberShaderProgram::getShaderProgram(int flags)
    {
        shader& s = _shaders[flags];

        if (!s.program)
        {
            s.flags = flags;
            ShaderProgram* p = ShaderProgram::create(_name.c_str(), flags);
            if (!p)
                return 0;

            IVideoDriver* driver = IVideoDriver::instance;
            driver->setShaderProgram(p);
            driver->setUniformInt("base_texture", UberShaderProgram::SAMPLER_BASE);
            driver->setUniformInt("alpha_texture", UberShaderProgram::SAMPLER_ALPHA);
            driver->setUniformInt("mask_texture", UberShaderProgram::SAMPLER_MASK);

            s.program = p;
            rsCache().resetShader();
        }

        return s.program;
    }

    UberShaderProgram::UberShaderProgram()
    {

    }

    UberShaderProgram::~UberShaderProgram()
    {
        releaseShaders();
    }

    void UberShaderProgram::releaseShaders()
    {
        for (int i = 0; i < _SIZE; ++i)
        {
            shader& s = _shaders[i];
            delete s.program;
            s.program = 0;
        }
    }

    void UberShaderProgram::apply(IVideoDriver* driver, spNativeTexture base, spNativeTexture alpha)
    {
        driver->setTexture(UberShaderProgram::SAMPLER_BASE, base);

        if (alpha)
            driver->setTexture(UberShaderProgram::SAMPLER_ALPHA, alpha);
    }
}