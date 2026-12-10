#pragma once
#include "../hydrogen-include.h"
#include "Sprite.h"

namespace hydrogen
{
    DECLARE_SMART(ColorRectSprite, spColorRectSprite);

    class ColorRectSprite: public Sprite
    {
        INHERITED(Sprite);
    public:
        DECLARE_COPYCLONE_NEW(ColorRectSprite);
        ColorRectSprite();
        ~ColorRectSprite();


        void doRender(const RenderState&) override;

        RectF getDestRect() const override { return Actor::getDestRect(); }

    protected:
        void sizeChanged(const Vector2& size) override;
    };
}

