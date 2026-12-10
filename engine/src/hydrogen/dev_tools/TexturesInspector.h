#pragma once
#include "../hydrogen-include.h"
#include "../actor/Actor.h"
#include "../actor/Box9Sprite.h"

namespace hydrogen
{
    DECLARE_SMART(TexturesInspector, spTexturesInspector);
    class TexturesInspector: public Actor
    {
    public:
        TexturesInspector(const Vector2& size);
        ~TexturesInspector();
    };
}