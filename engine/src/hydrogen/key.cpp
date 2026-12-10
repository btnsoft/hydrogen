#include "key.h"
#include <SDL3/SDL_keyboard.h>
#include <algorithm>

namespace hydrogen
{
    namespace key
    {
        int _counter = 0;

        const int KEYS = 280;
        unsigned char _keys[KEYS];

        void init()
        {
            if (!_counter)
                memset(_keys, 0, sizeof(_keys));

            _counter++;
        }

        void release()
        {
            _counter--;
            HY_ASSERT(_counter >= 0);
        }

        void update()
        {
            if (!_counter)
                return;

            int num = 0;
            const bool* data = SDL_GetKeyboardState(&num);
            num = std::min(num, KEYS);
            memcpy(_keys, data, num);
        }


        bool wasPressed(keycode key)
        {
            HY_ASSERT(_counter);
            const bool* data = SDL_GetKeyboardState(0);
            return data[key] && !_keys[key];
        }

        bool wasReleased(keycode key)
        {
            HY_ASSERT(_counter);
            const bool* data = SDL_GetKeyboardState(0);
            return !data[key] && _keys[key];
        }

        bool isPressed(keycode key)
        {
            const bool* data = SDL_GetKeyboardState(0);
            return data[key] != 0;
        }
    }
}