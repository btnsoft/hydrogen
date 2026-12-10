#include "res.h"

namespace res
{
    Resources ui;

    void load()
    {
        //load our resources
        ui.loadFile("res.json");
    }

    void free()
    {
        //unload
        ui.free();
    }
}