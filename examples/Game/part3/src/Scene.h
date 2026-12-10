#pragma once
#include "hydrogen.h"
#include <vector>
using namespace hydrogen;

DECLARE_SMART(Scene, spScene);
class Scene: public Object
{
public:
    Scene();

    void changeScene(spScene next);

    spActor getView() const {return _view;}

    spActor _view;
};



