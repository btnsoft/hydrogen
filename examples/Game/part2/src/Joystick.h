#pragma once
#include "hydrogen.h"
using namespace hydrogen;

DECLARE_SMART(Joystick, spController);
class Joystick: public Sprite
{
public:
    Joystick();

    bool getDirection(Vector2& dir) const;

private:
    void onEvent(Event* ev);
    bool _pressed;
    Vector2 _dir;

    spSprite _finger;
};