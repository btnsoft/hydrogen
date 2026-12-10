#pragma once
#include "../hydrogen-include.h"
#include "../PostProcess.h"

namespace hydrogen
{
    class TweenGlow : public TweenProxy
    {
    public:
        TweenGlow(const Color& color, const PostProcessOptions& opt = PostProcessOptions());
    };
}