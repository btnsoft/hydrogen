#pragma once
#include "../hydrogen-include.h"
#include "../PostProcess.h"

namespace hydrogen
{
    class TweenOutline : public TweenProxy
    {
    public:
        TweenOutline(const Color& color, const PostProcessOptions& opt = PostProcessOptions());
    };
}