#pragma once
#include "hydrogen.h"
using namespace hydrogen;
using namespace std;

DECLARE_SMART(MyButton, spMyButton);
class MyButton: public Sprite
{
public:
    MyButton();

    void setText(const string& txt);

private:
    void onEvent(Event*);

    spTextField _text;
};