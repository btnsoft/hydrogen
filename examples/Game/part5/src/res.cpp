#include "res.h"

namespace res
{
    Resources ui;

    void load()
    {
        ui.loadFile("res.json");
    }

    void free()
    {
        ui.free();

    }
}