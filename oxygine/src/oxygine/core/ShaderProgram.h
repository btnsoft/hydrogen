#pragma once
#include "../oxygine-include.h"
#include "Object.h"
#include "ShaderData.h"
#include <vector>

namespace oxygine
{
    /**
    A compiled shader program variant (see tools/compile_shaders.py).
    Uniform values are kept per program, as in OpenGL: they stay set until changed.
    */
    class ShaderProgram: public Object
    {
    public:
        enum {MAX_SAMPLERS = 8};

        ShaderProgram(const ShaderVariantDesc* desc);
        ~ShaderProgram();

        /**creates a variant of a registered program, see addShaders; returns 0 if not found*/
        static ShaderProgram* create(const char* name, int flags = 0);

        /**registers compiled programs, the data must stay alive*/
        static void addShaders(const ShaderProgramDesc* programs, int count);
        static const ShaderProgramDesc* findShaders(const char* name);

        const ShaderVariantDesc* getDesc() const { return _desc; }

        /**writes a uniform by name into the vertex and/or fragment uniform data; false if the program has no such uniform*/
        bool setUniform(const char* name, const void* data, int elementSize, int count);
        /**for samplers: which texture unit (IVideoDriver::setTexture) the sampler reads*/
        bool setSamplerUnit(const char* name, int unit);

        std::vector<unsigned char> vsUniforms;
        std::vector<unsigned char> fsUniforms;
        int samplerUnits[MAX_SAMPLERS];  // by fragment sampler binding

        // owned by the video driver
        void* vsHandle;
        void* fsHandle;

    private:
        const ShaderVariantDesc* _desc;
    };
}
