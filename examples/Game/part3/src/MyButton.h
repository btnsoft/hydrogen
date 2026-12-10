#pragma once
#include "hydrogen.h"
using namespace hydrogen;

DECLARE_SMART(MyButton, spMyButton);
class MyButton: public Sprite
{
public:
    MyButton();

private:
    void onEvent(Event*);
};