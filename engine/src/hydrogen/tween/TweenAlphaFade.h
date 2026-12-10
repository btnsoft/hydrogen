#pragma once
#include "../hydrogen-include.h"
#include "Tween.h"
#include "../PostProcess.h"

namespace hydrogen
{
    class TweenAlphaFade: public TweenProxy
    {
    public:
        TweenAlphaFade(bool fadeIn, const PostProcessOptions& opt = PostProcessOptions());
    };
}