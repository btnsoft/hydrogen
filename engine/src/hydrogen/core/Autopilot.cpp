#include "Autopilot.h"
#include "../math/Random.h"
#include "hydrogen.h"
#include "VideoDriver.h"
#include "log.h"
#include "../Image.h"
#include <stdio.h>
#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string>
#include <vector>

namespace hydrogen
{
    namespace autopilot
    {
        // marks events created by the autopilot
        static const SDL_MouseID autopilotMouse = 0x41504D;
        static const SDL_KeyboardID autopilotKeyboard = 0x41504B;

        struct command
        {
            int frame;
            std::string name;
            std::string args;
        };

        static std::vector<command> _commands;
        static bool _active = false;
        static int _frame = 0;
        static std::string _shot;

        static std::string trim(const std::string& s)
        {
            size_t a = s.find_first_not_of(" \t\n");
            size_t b = s.find_last_not_of(" \t\n");
            return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
        }

        // Android apps get no environment: the script is read (once) from autopilot.txt in the app's
        // external files folder, and relative screenshot paths are written there
        static std::string _shotFolder;

        static std::string readScript()
        {
            const char* env = getenv("HYDROGEN_AUTOPILOT");
            if (env && *env)
                return env;
#ifdef __ANDROID__
            const char* folder = SDL_GetAndroidExternalStoragePath();
            if (!folder)
                return std::string();
            std::string path = std::string(folder) + "/autopilot.txt";
            size_t size = 0;
            char* data = (char*)SDL_LoadFile(path.c_str(), &size);
            if (!data)
                return std::string();
            std::string script(data, size);
            SDL_free(data);
            SDL_RemovePath(path.c_str());
            _shotFolder = std::string(folder) + "/";
            return script;
#else
            return std::string();
#endif
        }

        void init()
        {
            std::string s = readScript();
            for (char& ch : s)
                if (ch == '\n' || ch == '\r')
                    ch = ';';
            if (trim(s).empty())
                return;

            _active = true;
            // the same random numbers on every run and every platform
            const char* seed = getenv("HYDROGEN_SEED");
            Random::global().setSeed(seed && *seed ? strtoull(seed, 0, 10) : 1);
            size_t pos = 0;
            while (pos <= s.size())
            {
                size_t end = s.find(';', pos);
                if (end == std::string::npos)
                    end = s.size();
                std::string item = trim(s.substr(pos, end - pos));
                pos = end + 1;
                if (item.empty())
                    continue;

                command c;
                size_t sp = item.find(' ');
                c.frame = atoi(item.substr(0, sp).c_str());
                std::string rest = sp == std::string::npos ? std::string() : trim(item.substr(sp));
                sp = rest.find(' ');
                c.name = rest.substr(0, sp);
                c.args = sp == std::string::npos ? std::string() : trim(rest.substr(sp));
                _commands.push_back(c);
            }
            logs::messageln("autopilot: %d commands", (int)_commands.size());
        }

        bool active()
        {
            return _active;
        }

        timeMS frameTime()
        {
            return (timeMS)_frame * 16;
        }

        static SDL_WindowID windowID()
        {
            return SDL_GetWindowID(core::getWindow());
        }

        static void mouseButton(float x, float y, bool down)
        {
            SDL_Event ev;
            SDL_zero(ev);
            ev.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
            ev.button.windowID = windowID();
            ev.button.which = autopilotMouse;
            ev.button.button = SDL_BUTTON_LEFT;
            ev.button.down = down;
            ev.button.clicks = 1;
            ev.button.x = x;
            ev.button.y = y;
            SDL_PushEvent(&ev);
        }

        static void mouseMove(float x, float y)
        {
            SDL_Event ev;
            SDL_zero(ev);
            ev.type = SDL_EVENT_MOUSE_MOTION;
            ev.motion.windowID = windowID();
            ev.motion.which = autopilotMouse;
            ev.motion.x = x;
            ev.motion.y = y;
            SDL_PushEvent(&ev);
        }

        static void key(const char* name, bool down)
        {
            SDL_Scancode sc = SDL_GetScancodeFromName(name);
            if (sc == SDL_SCANCODE_UNKNOWN)
            {
                logs::warning("autopilot: unknown key '%s'", name);
                return;
            }
            SDL_Event ev;
            SDL_zero(ev);
            ev.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
            ev.key.windowID = windowID();
            ev.key.which = autopilotKeyboard;
            ev.key.scancode = sc;
            ev.key.key = SDL_GetKeyFromScancode(sc, SDL_KMOD_NONE, false);
            ev.key.down = down;
            SDL_PushEvent(&ev);
        }

        static void text(const std::string& str)
        {
            SDL_Event ev;
            SDL_zero(ev);
            ev.type = SDL_EVENT_TEXT_INPUT;
            ev.text.windowID = windowID();
            // SDL frees nothing for pushed events: keep the string alive
            static std::vector<std::string> keep;
            keep.push_back(str);
            ev.text.text = keep.back().c_str();
            SDL_PushEvent(&ev);
        }

        void update(bool& quit)
        {
            if (!_active)
                return;

            for (size_t i = 0; i < _commands.size(); ++i)
            {
                const command& c = _commands[i];
                if (c.frame != _frame)
                    continue;

                logs::messageln("autopilot frame %d: %s %s", _frame, c.name.c_str(), c.args.c_str());
                float x = 0, y = 0;
                if (c.name == "click" && sscanf(c.args.c_str(), "%f %f", &x, &y) == 2)
                {
                    mouseMove(x, y);
                    mouseButton(x, y, true);
                    mouseButton(x, y, false);
                }
                else if (c.name == "move" && sscanf(c.args.c_str(), "%f %f", &x, &y) == 2)
                    mouseMove(x, y);
                else if (c.name == "key")
                {
                    key(c.args.c_str(), true);
                    key(c.args.c_str(), false);
                }
                else if (c.name == "text")
                    text(c.args);
                else if (c.name == "shot")
                    _shot = (c.args[0] == '/' ? std::string() : _shotFolder) + c.args;
                else if (c.name == "quit")
                    quit = true;
                else
                    logs::warning("autopilot: bad command '%s %s'", c.name.c_str(), c.args.c_str());
            }
            _frame++;
        }

        bool acceptEvent(const SDL_Event& ev)
        {
            if (!_active)
                return true;

            switch (ev.type)
            {
                case SDL_EVENT_MOUSE_MOTION:
                    return ev.motion.which == autopilotMouse;
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                case SDL_EVENT_MOUSE_BUTTON_UP:
                    return ev.button.which == autopilotMouse;
                case SDL_EVENT_MOUSE_WHEEL:
                    return ev.wheel.which == autopilotMouse;
                case SDL_EVENT_KEY_DOWN:
                case SDL_EVENT_KEY_UP:
                    return ev.key.which == autopilotKeyboard;
                case SDL_EVENT_FINGER_DOWN:
                case SDL_EVENT_FINGER_UP:
                case SDL_EVENT_FINGER_MOTION:
                    return false;
                default:
                    return true;
            }
        }

        void frameRendered()
        {
            if (_shot.empty())
                return;

            Image im;
            FILE* fh = 0;
            if (!IVideoDriver::instance->readPixels(im))
                logs::error("autopilot: can't read pixels");
            else if (!(fh = fopen(_shot.c_str(), "wb")))
                logs::error("autopilot: can't write %s", _shot.c_str());
            else
            {
                // uncompressed 32-bit TGA, top-left origin
                ImageData d = im.lock();
                unsigned char header[18] = {0};
                header[2] = 2;
                header[12] = d.w & 0xFF; header[13] = (d.w >> 8) & 0xFF;
                header[14] = d.h & 0xFF; header[15] = (d.h >> 8) & 0xFF;
                header[16] = 32;
                header[17] = 0x28; // 8 alpha bits, top-left origin
                fwrite(header, 1, sizeof(header), fh);
                std::vector<unsigned char> row(d.w * 4);
                for (int y = 0; y < d.h; ++y)
                {
                    const unsigned char* src = d.data + y * d.pitch;
                    for (int x = 0; x < d.w; ++x)
                    {
                        row[x * 4 + 0] = src[x * 4 + 2];
                        row[x * 4 + 1] = src[x * 4 + 1];
                        row[x * 4 + 2] = src[x * 4 + 0];
                        row[x * 4 + 3] = 255;
                    }
                    fwrite(&row[0], 1, row.size(), fh);
                }
                fclose(fh);
                logs::messageln("autopilot: saved %s", _shot.c_str());
            }
            _shot.clear();
        }
    }
}
