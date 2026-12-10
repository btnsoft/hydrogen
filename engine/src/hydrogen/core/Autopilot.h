#pragma once
#include "../hydrogen-include.h"

union SDL_Event;

namespace hydrogen
{
    /**
    Scripted input and screenshots for automated testing, driven by the
    HYDROGEN_AUTOPILOT environment variable. Commands are separated by ';',
    each starts with the frame number it runs on:

        HYDROGEN_AUTOPILOT="30 click 90 458; 60 key RETURN; 90 text hello; 120 shot out.tga; 121 quit"

    click x y   left click at window coordinates (points)
    move x y    move the mouse
    key NAME    press and release a key (SDL scancode name)
    text STR    send text input
    shot PATH   save the rendered frame as TGA
    quit        quit the application

    While the autopilot runs, real mouse, keyboard and touch events are ignored.
    On Android the script is read from autopilot.txt in the app's external files folder
    (/sdcard/Android/data/<package>/files, deleted once read; newlines also separate commands),
    and relative screenshot paths are written to that folder.
    */
    namespace autopilot
    {
        void init();
        bool active();
        /**while active, time advances by 16 ms per frame so runs are repeatable*/
        timeMS frameTime();

        /**called once per frame from core::update, pushes the frame's events*/
        void update(bool& quit);
        /**false for real input events while the autopilot runs*/
        bool acceptEvent(const SDL_Event& ev);
        /**called before the frame is presented*/
        void frameRendered();
    }
}
