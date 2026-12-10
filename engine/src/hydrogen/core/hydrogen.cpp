#include "hydrogen.h"
#include "Mutex.h"
#include "STDFileSystem.h"
#include "ThreadDispatcher.h"
#include "VideoDriver.h"
#include "log.h"
#include "../Image.h"
#include "../Input.h"
#include "../InputText.h"
#include "../KeyEvent.h"
#include "../MaterialCache.h"
#include "../PointerState.h"
#include "../PostProcess.h"
#include "../STDRenderDelegate.h"
#include "../actor/DebugActor.h"
#include "../actor/Stage.h"
#include "../actor/TextField.h"
#include "../res/CreateResourceContext.h"
#include "../res/ResAtlas.h"
#include "../res/ResBuffer.h"
#include "../res/ResFontBM.h"
#include "../res/ResFontTTF.h"
#include "../sound/ResSound.h"
#include "../sound/Sound.h"
#include "../res/Resources.h"
#include "gpu/VideoDriverGPU.h"
#include <stdio.h>

#if   __ANDROID__
#include <jni.h>
#elif __APPLE__
#include <TargetConditionals.h>
#endif

#include <filesystem>

#include <thread>
#include "Autopilot.h"

#include <SDL3/SDL.h>
#include <stdio.h>



#if TARGET_OS_IPHONE || defined(__ANDROID__)
#   define HANDLE_FOCUS_LOST 1
#else
#   define HANDLE_FOCUS_LOST 0
#endif

#define LOST_RESET_CONTEXT 0



#if defined(__arm__)
#if defined(__ARM_ARCH_7A__)
#if defined(__ARM_NEON__)
#if defined(__ARM_PCS_VFP)
#define ABI "armeabi-v7a/NEON (hard-float)"
#else
#define ABI "armeabi-v7a/NEON"
#endif
#else
#if defined(__ARM_PCS_VFP)
#define ABI "armeabi-v7a (hard-float)"
#else
#define ABI "armeabi-v7a"
#endif
#endif
#else
#define ABI "armeabi"
#endif
#elif defined(__i386__)
#define ABI "x86"
#elif defined(__x86_64__)
#define ABI "x86_64"
#elif defined(__mips64)  /* mips64el-* toolchain defines __mips__ too */
#define ABI "mips64"
#elif defined(__mips__)
#define ABI "mips"
#elif defined(__aarch64__)
#define ABI "arm64-v8a"
#else
#define ABI "unknown"
#endif

namespace hydrogen
{
    static ThreadDispatcher _threadMessages;
    static ThreadDispatcher _uiMessages;

    bool _useTouchAPI = false;

    bool _renderEnabled = true;

    static SDL_Window* _window = 0;
    static SDL_GPUDevice* _device = 0;
    static SDL_GPUPresentMode _presentMode = SDL_GPU_PRESENTMODE_VSYNC;
    // Android takes the window's surface away while the app is in the background: the window is
    // given back to the GPU device then, and claimed again (with a new surface) when the app returns
    static bool _windowReleased = false;

#if __ANDROID__
    // Runs as the event is queued: SDL blocks the app right after queueing DID_ENTER_BACKGROUND,
    // before the main loop could see it
    static bool SDLCALL lifecycleWatch(void*, SDL_Event* event)
    {
        if (!_device || !_window)
            return true;
        if (event->type == SDL_EVENT_DID_ENTER_BACKGROUND && !_windowReleased)
        {
            if (IVideoDriver::instance)
                static_cast<VideoDriverGPU*>(IVideoDriver::instance)->finish();
            SDL_WaitForGPUIdle(_device);
            SDL_ReleaseWindowFromGPUDevice(_device, _window);
            _windowReleased = true;
        }
        else if (event->type == SDL_EVENT_WILL_ENTER_FOREGROUND && _windowReleased)
        {
            if (SDL_ClaimWindowForGPUDevice(_device, _window))
            {
                SDL_SetGPUSwapchainParameters(_device, _window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, _presentMode);
                _windowReleased = false;
            }
            else
                logs::error("can't claim the window again: %s", SDL_GetError());
        }
        return true;
    }
#endif

    static core::init_desc desc;
    Point _qtFixedSize(0, 0);

    spEventDispatcher _dispatcher;

    static std::thread::id _mainThread;

    namespace key
    {
        void update();
    }

    namespace core
    {
        static bool active = true;
        static bool focus = true;

        void focusLost()
        {
            mc().removeUnused();

            if (!LOST_RESET_CONTEXT)
                return;

        }

        void focusAcquired()
        {
            if (!LOST_RESET_CONTEXT)
                return;

        }

        bool isMainThread()
        {
            return _mainThread == std::this_thread::get_id();
        }




        void updateUIMessages()
        {
            ThreadDispatcher::peekMessage msg;
            while (_uiMessages.peek(msg, true)) {}
        }

        void init2();

        void init0()
        {
            if (!_dispatcher)
                _dispatcher = new EventDispatcher;
        }

        int init(init_desc* desc_ptr)
        {
            std::string t;

#ifdef HY_DEBUG
            t += "HY_DEBUG ";
#endif

#ifdef NDEBUG
            t += "NDEBUG ";
#endif

#ifdef _DEBUG
            t += "_DEBUG ";
#endif

#ifdef DEBUG
            t += "DEBUG ";
#endif

            t += "arch " + std::string(ABI);

            logs::messageln("build settings %s", t.c_str());

            init0();

            logs::messageln("initialize hydrogen");
            if (desc_ptr)
                desc = *desc_ptr;


            focus = true;
            active = true;



            logs::messageln("SDL build");
            autopilot::init();


            SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, desc.allow_screensaver ? "1" : "0");

            if (!SDL_Init(SDL_INIT_VIDEO))
            {
                logs::error("SDL_Init failed: %s", SDL_GetError());
                return -1;
            }


            SDL_WindowFlags flags = 0;

#if TARGET_OS_IPHONE
            flags |= SDL_WINDOW_BORDERLESS;
            flags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;
#elif __ANDROID__
            flags |= SDL_WINDOW_RESIZABLE;//fix for latest SDL, related with new setOrientationBis java function
            flags |= SDL_WINDOW_FULLSCREEN;
            flags |= SDL_WINDOW_BORDERLESS;
#else
            if (!desc.show_window)
                flags |= SDL_WINDOW_HIDDEN;
            // scripted runs render off screen without popping up a window; HYDROGEN_SHOW=1 shows it
            if (autopilot::active() && !getenv("HYDROGEN_SHOW"))
                flags |= SDL_WINDOW_HIDDEN;

            if (desc.borderless)
                flags |= SDL_WINDOW_BORDERLESS;

            if (desc.resizable)
                flags |= SDL_WINDOW_RESIZABLE;
#endif

            //SDL_DisplayMode mode;
            //SDL_GetCurrentDisplayMode(0, &mode);
            //logs::messageln("display mode: %d %d", mode.w, mode.h);

            if (desc.w == -1 && desc.h == -1)
            {
                desc.w = 960;
                desc.h = 640;
            }

            if (desc.fullscreen)
                flags |= SDL_WINDOW_FULLSCREEN;


            PreCreateWindowEvent ev;
            ev.flags = (int)flags;
            _dispatcher->dispatchEvent(&ev);

            flags = (SDL_WindowFlags)ev.flags;


#if TARGET_OS_IPHONE
            //ios bug workaround
            //flags &= ~SDL_WINDOW_FULLSCREEN;
#endif

#if TARGET_OS_IPHONE || defined(__ANDROID__)
            // phones take the whole screen; the requested size only picks the orientation
            if (desc.w > 0 && desc.h > 0 && !SDL_GetHint(SDL_HINT_ORIENTATIONS))
                SDL_SetHint(SDL_HINT_ORIENTATIONS, desc.w > desc.h ? "LandscapeLeft LandscapeRight" : "Portrait PortraitUpsideDown");
            desc.w = -1;
            desc.h = -1;
#endif

            logs::messageln("creating window %d %d", desc.w, desc.h);

            _window = SDL_CreateWindow(desc.title, desc.w, desc.h, flags);

            if (!_window)
            {
                logs::error("can't create window: %s", SDL_GetError());
                return -1;
            }
            // shaders are compiled ahead of time to SPIR-V (Vulkan), MSL (Metal) and, in Windows builds, DXIL (Direct3D 12)
            SDL_PropertiesID props = SDL_CreateProperties();
            SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_SPIRV_BOOLEAN, true);
            SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_MSL_BOOLEAN, true);
#ifdef HYDROGEN_DXIL
            SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_SHADERS_DXIL_BOOLEAN, true);
            // Direct3D 12 first on Windows, unless SDL_GPU_DRIVER names a driver
            bool pickD3D12 = !SDL_GetHint(SDL_HINT_GPU_DRIVER);
            if (pickD3D12)
                SDL_SetStringProperty(props, SDL_PROP_GPU_DEVICE_CREATE_NAME_STRING, "direct3d12");
#endif
#ifdef HY_DEBUG
            SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_DEBUGMODE_BOOLEAN, true);
#endif
            // the renderer needs none of the optional features; asking for them rules out many older Android devices
            SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_CLIP_DISTANCE_BOOLEAN, false);
            SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_DEPTH_CLAMPING_BOOLEAN, false);
            SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_INDIRECT_DRAW_FIRST_INSTANCE_BOOLEAN, false);
            SDL_SetBooleanProperty(props, SDL_PROP_GPU_DEVICE_CREATE_FEATURE_ANISOTROPY_BOOLEAN, false);
            _device = SDL_CreateGPUDeviceWithProperties(props);
#ifdef HYDROGEN_DXIL
            if (!_device && pickD3D12)
            {
                logs::warning("no Direct3D 12 device (%s), trying the others", SDL_GetError());
                SDL_ClearProperty(props, SDL_PROP_GPU_DEVICE_CREATE_NAME_STRING);
                _device = SDL_CreateGPUDeviceWithProperties(props);
            }
#endif
            SDL_DestroyProperties(props);
            if (!_device || !SDL_ClaimWindowForGPUDevice(_device, _window))
            {
                // there is no other renderer to fall back to: tell the user instead of restarting forever
                std::string msg = std::string("This device's graphics driver is not supported (Metal, Direct3D 12 or Vulkan is required).\n\n") + SDL_GetError();
                logs::error("can't create gpu device: %s", SDL_GetError());
                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, desc.title, msg.c_str(), _window);
                if (_device)
                    SDL_DestroyGPUDevice(_device);
                _device = 0;
                SDL_DestroyWindow(_window);
                _window = 0;
                return -1;
            }
            logs::messageln("gpu driver: %s", SDL_GetGPUDeviceDriver(_device));

            SDL_GPUPresentMode present = SDL_GPU_PRESENTMODE_VSYNC;
            // the autopilot's time is 16 ms a frame whatever the clock says: run as fast as it can
            if (!desc.vsync || autopilot::active())
            {
                if (SDL_WindowSupportsGPUPresentMode(_device, _window, SDL_GPU_PRESENTMODE_IMMEDIATE))
                    present = SDL_GPU_PRESENTMODE_IMMEDIATE;
                else if (SDL_WindowSupportsGPUPresentMode(_device, _window, SDL_GPU_PRESENTMODE_MAILBOX))
                    present = SDL_GPU_PRESENTMODE_MAILBOX;
            }
            _presentMode = present;
            SDL_SetGPUSwapchainParameters(_device, _window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, present);
#if __ANDROID__
            SDL_AddEventWatch(lifecycleWatch, nullptr);
#endif


#if __ANDROID__ || TARGET_OS_IPHONE
            //if (SDL_GetNumTouchDevices() > 0)
            _useTouchAPI = true;
#endif


            init2();

            return 1;
        }


        void init2()
        {

            _mainThread = std::this_thread::get_id();

            if (!_dispatcher)
                _dispatcher = new EventDispatcher;


            file::init(desc.companyName, desc.appName);


            Point size = getDisplaySize();
            logs::messageln("display size: %d %d", size.x, size.y);

            IVideoDriver::instance = new VideoDriverGPU(_device, _window);



            IVideoDriver::instance->setDefaultSettings();


            rsCache().setDriver(IVideoDriver::instance);


            STDRenderer::initialize();

            Resources::registerResourceType(ResAtlas::create, "atlas");
            Resources::registerResourceType(ResBuffer::create, "buffer");
            Resources::registerResourceType(ResFontBM::create, "font");
            Resources::registerResourceType(ResFontBM::createSD, "sdfont");
            Resources::registerResourceType(ResFontTTF::create, "ttfont");
            Resources::registerResourceType(ResSound::create, "sound");
            {
                // HYDROGEN_SOUND=device or silent overrides the default: silent under the autopilot
                const char* s = getenv("HYDROGEN_SOUND");
                bool silent = autopilot::active();
                if (s && !strcmp(s, "device"))
                    silent = false;
                if (s && !strcmp(s, "silent"))
                    silent = true;
                sound::init(silent);
            }

            STDRenderer::instance = new STDRenderer;
            if (!STDRenderDelegate::instance)
                STDRenderDelegate::instance = new STDRenderDelegate;
            Material::null       = new NullMaterialX;
            Material::current = Material::null;

            STDRenderer::current = STDRenderer::instance;


#ifdef HY_DEBUG
            DebugActor::initialize();
            TextField::setDefaultFont(DebugActor::resSystem->getResFont("system"));
#endif
            Point ds = getDisplaySize();
            logs::messageln("hydrogen initialized, drawable size: %d %d", ds.x, ds.y);
        }

        Vector2 convertTouch(SDL_Event& ev)
        {
            Point size = getDisplaySize();
            return Vector2(ev.tfinger.x * size.x, ev.tfinger.y * size.y);
        }



        bool isActive()
        {
            return active;
        }

        bool hasFocus()
        {
            return focus;
        }

        spEventDispatcher getDispatcher()
        {
            return _dispatcher;
        }


        SDL_GPUDevice* getGPUDevice()
        {
            return _device;
        }

        SDL_Window* getWindow()
        {
            return _window;
        }

        bool isReady2Render()
        {
            if (!_renderEnabled)
                return false;
            return STDRenderer::isReady();
        }

        bool  beginRendering(window w)
        {
            if (!_renderEnabled)
                return false;

            SDL_Window* wnd = w;
            if (!wnd)
            {
                if (!focus)
                {
                    //logs::messageln("!focus");
                    return false;
                }

                wnd = _window;
            }


            // nothing to draw into while the app is in the background
            if (wnd == _window && _windowReleased)
                return false;

            if (wnd == _window)
                static_cast<VideoDriverGPU*>(IVideoDriver::instance)->beginFrame();

            bool ready = STDRenderer::isReady();
            if (ready)
            {
                rsCache().reset();
                IVideoDriver::_stats.start = getTimeMS();
                updatePortProcessItems();
                rsCache().reset();
            }
            else
            {
                logs::messageln("!ready");
            }

            return ready;
        }

        void swapDisplayBuffers(window w)
        {


            SDL_Window* wnd = w;
            if (!wnd)
                wnd = _window;
            VideoDriverGPU* driver = static_cast<VideoDriverGPU*>(IVideoDriver::instance);
            if (driver && wnd == _window)
            {
                autopilot::frameRendered();
                driver->present();
            }

            IVideoDriver::_stats.duration = getTimeMS() - IVideoDriver::_stats.start;
            //sleep(1000/50);
        }

        spStage getStageByWindow(SDL_WindowID windowID)
        {
            SDL_Window* wnd = SDL_GetWindowFromID(windowID);
            if (!wnd)
                return getStage();

            spStage stage = Stage::getStageFromWindow(wnd);
            if (!stage)
                return getStage();

            return stage;
        }

        void SDL_handleEvent(SDL_Event& event, bool& done)
        {
            Input* input = &Input::instance;

            if (!autopilot::acceptEvent(event))
                return;




            Event ev(EVENT_SYSTEM);
            ev.userData = &event;
            _dispatcher->dispatchEvent(&ev);

            if (!ev.stopsPropagation)
                switch (event.type)
                {
                    case SDL_EVENT_QUIT:
                        logs::messageln("SDL_EVENT_QUIT");
                        done = true;
                        break;
                    case SDL_EVENT_WILL_ENTER_BACKGROUND:
                        sound::pause();
                        break;
                    case SDL_EVENT_DID_ENTER_FOREGROUND:
                        sound::resume();
                        break;
                    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                    {
                        // a stage with a design resolution keeps fitting the window
                        spStage stage = getStageByWindow(event.window.windowID);
                        if (stage && stage->getResolutionPolicy() != ResolutionPolicy::None)
                            stage->applyDesignResolution(Point(event.window.data1, event.window.data2));
                        break;
                    }
                    case SDL_EVENT_WINDOW_MINIMIZED:
                        active = false;
                        break;
                    case SDL_EVENT_WINDOW_RESTORED:
                        active = true;
                        break;
                    case SDL_EVENT_WINDOW_FOCUS_LOST:
                    case SDL_EVENT_WINDOW_FOCUS_GAINED:
                    {
                        bool newFocus = event.type == SDL_EVENT_WINDOW_FOCUS_GAINED;
                        if (focus != newFocus)
                        {
#if HANDLE_FOCUS_LOST
                            focus = newFocus;

                            if (focus)
                                focusAcquired();

                            logs::messageln("focus: %d", (int)focus);
                            Event ev(focus ? Stage::ACTIVATE : Stage::DEACTIVATE);

                            spStage stage = getStageByWindow(event.window.windowID);
                            if (stage)
                                stage->dispatchEvent(&ev);

                            mc().clear();

                            if (!focus)
                                focusLost();
#endif
                        }
                        break;
                    }
                    case SDL_EVENT_MOUSE_WHEEL:
                        input->sendPointerWheelEvent(getStageByWindow(event.wheel.windowID), Vector2(event.wheel.x, event.wheel.y), &input->_pointerMouse);
                        break;
                    case SDL_EVENT_KEY_DOWN:
                    {
                        KeyEvent ev(KeyEvent::KEY_DOWN, &event.key);
                        getStageByWindow(event.key.windowID)->dispatchEvent(&ev);
                    } break;
                    case SDL_EVENT_KEY_UP:
                    {
                        KeyEvent ev(KeyEvent::KEY_UP, &event.key);
                        getStageByWindow(event.key.windowID)->dispatchEvent(&ev);
                    } break;

                    case SDL_EVENT_MOUSE_MOTION:
                        // the autopilot drives touch devices with mouse events too
                        if (!_useTouchAPI || autopilot::active())
                            input->sendPointerMotionEvent(getStageByWindow(event.motion.windowID), event.motion.x, event.motion.y, 1.0f, &input->_pointerMouse);
                        break;
                    case SDL_EVENT_MOUSE_BUTTON_DOWN:
                    case SDL_EVENT_MOUSE_BUTTON_UP:
                    {
                        if (!_useTouchAPI || autopilot::active())
                        {
                            MouseButton b = MouseButton_Left;
                            switch (event.button.button)
                            {
                                case 1: b = MouseButton_Left; break;
                                case 2: b = MouseButton_Middle; break;
                                case 3: b = MouseButton_Right; break;
                            }

                            input->sendPointerButtonEvent(getStageByWindow(event.button.windowID), b, event.button.x, event.button.y, 1.0f,
                                                          event.type == SDL_EVENT_MOUSE_BUTTON_DOWN ? TouchEvent::TOUCH_DOWN : TouchEvent::TOUCH_UP, &input->_pointerMouse);
                        }
                    }
                    break;
                    case SDL_EVENT_FINGER_MOTION:
                    {

                        if (_useTouchAPI)
                        {
                            //logs::messageln("SDL_FINGERMOTION");
                            Vector2 pos = convertTouch(event);
                            PointerState* ps = input->getTouchByID((int64_t)event.tfinger.fingerID);
                            if (ps)
                                input->sendPointerMotionEvent(getStageByWindow(event.tfinger.windowID),
                                                              pos.x, pos.y, event.tfinger.pressure, ps);
                        }
                    }

                    break;
                    case SDL_EVENT_FINGER_DOWN:
                    case SDL_EVENT_FINGER_UP:
                    {
                        if (_useTouchAPI)
                        {
                            //logs::messageln("SDL_FINGER");
                            Vector2 pos = convertTouch(event);
                            PointerState* ps = input->getTouchByID((int64_t)event.tfinger.fingerID);
                            if (ps)
                                input->sendPointerButtonEvent(getStageByWindow(event.tfinger.windowID),
                                                              MouseButton_Touch,
                                                              pos.x, pos.y, event.tfinger.pressure,
                                                              event.type == SDL_EVENT_FINGER_DOWN ? TouchEvent::TOUCH_DOWN : TouchEvent::TOUCH_UP,
                                                              ps);
                        }
                    }
                    break;
                }

        }

        bool update()
        {
            key::update();

            Point ds = getDisplaySize();
            //logs::messageln("SDL_GL_GetDrawableSize: %d %d", ds.x, ds.y);

            timeMS duration = IVideoDriver::_stats.duration;
            IVideoDriver::_stats = IVideoDriver::Stats();
            IVideoDriver::_stats.duration = duration;

            ThreadDispatcher::peekMessage msg;
            while (_threadMessages.peek(msg, true)) {}


            //logs::messageln("update");

            bool done = false;
            autopilot::update(done);
            sound::update();
            SDL_Event event;
            while (SDL_PollEvent(&event))
            {
                SDL_handleEvent(event, done);
            }

            return done;

            return true;
        }

        void release()
        {
            logs::messageln("core::release");

            InputText::stopAnyInput();

            rsCache().reset();
            rsCache().setDriver(0);
            _threadMessages.clear();
            _uiMessages.clear();

            clearPostProcessItems();
            PostProcess::freeShaders();

            Event ev(EVENT_EXIT);
            _dispatcher->dispatchEvent(&ev);

            mc().clear();

            STDRenderer::release();
            delete STDRenderDelegate::instance;
            STDRenderDelegate::instance = 0;

            delete IVideoDriver::instance;
            IVideoDriver::instance = 0;

            Input::instance.cleanup();


            DebugActor::release();

            if (Stage::instance)
                Stage::instance->cleanup();
            Stage::instance = 0;
            file::free();


            Resources::unregisterResourceType("atlas");
            Resources::unregisterResourceType("buffer");
            Resources::unregisterResourceType("font");
            Resources::unregisterResourceType("sdfont");
            Resources::unregisterResourceType("ttfont");
            Resources::unregisterResourceType("sound");
            sound::release();



            if (_device)
            {
#if __ANDROID__
                SDL_RemoveEventWatch(lifecycleWatch, nullptr);
#endif
                if (!_windowReleased)
                    SDL_ReleaseWindowFromGPUDevice(_device, _window);
                _windowReleased = false;
                SDL_DestroyGPUDevice(_device);
                _device = 0;
            }
            SDL_DestroyWindow(_window);
            SDL_Quit();

            _dispatcher->removeAllEventListeners();
            _dispatcher = 0;
        }

        void execute(const char* str)
        {
            if (!SDL_OpenURL(str))
                logs::error("can't open '%s': %s", str, SDL_GetError());
        }

        std::string getPackage()
        {
#ifdef __ANDROID__
            // Activity.getPackageName() through the JNI environment SDL keeps
            std::string name;
            JNIEnv* env = (JNIEnv*)SDL_GetAndroidJNIEnv();
            jobject activity = (jobject)SDL_GetAndroidActivity();
            if (env && activity)
            {
                jclass cls = env->GetObjectClass(activity);
                jmethodID m = env->GetMethodID(cls, "getPackageName", "()Ljava/lang/String;");
                jstring str = m ? (jstring)env->CallObjectMethod(activity, m) : 0;
                if (str)
                {
                    const char* utf = env->GetStringUTFChars(str, 0);
                    name = utf;
                    env->ReleaseStringUTFChars(str, utf);
                    env->DeleteLocalRef(str);
                }
                env->DeleteLocalRef(cls);
                env->DeleteLocalRef(activity);
            }
            return name;
#else
            return "unknown";
#endif
        }

        void requestQuit()
        {
            logs::messageln("requestQuit");
            SDL_Event ev;
            ev.type = SDL_EVENT_QUIT;
            SDL_PushEvent(&ev);
        }

        ThreadDispatcher& getMainThreadDispatcher()
        {
            return _threadMessages;
        }

        ThreadDispatcher& getUiThreadMessages()
        {
            return _uiMessages;
        }


        Point getDisplaySize()
        {
            int w = 0;
            int h = 0;

            SDL_GetWindowSizeInPixels(_window, &w, &h);
            return Point(w, h);
        }
    }

    void handleErrorPolicy(error_policy ep, const char* format, ...)
    {
        va_list args;
        va_start(args, format);

        switch (ep)
        {
            case ep_show_error:
                logs::error_va(format, args);
                HY_ASSERT_NL(!"handleErrorPolicy error.");
                break;
            case ep_show_warning:
                logs::warning_va(format, args);
                break;
            case ep_ignore_error:
                break;
            default:
                HY_ASSERT(!"not implemented");
        }

        va_end(args);
    }

    bool    isNetworkAvailable()
    {
        return true;
    }

    int64 getFreeSpace(const char* fullpath /*= 0*/)
    {
        std::string path = fullpath ? fullpath : file::wfs().getFullPath("");
        if (path.empty())
            path = ".";
        std::error_code ec;
        std::filesystem::space_info info = std::filesystem::space(path, ec);
        if (ec)
            return std::numeric_limits<int64>::max();
        return (int64)info.available;
    }

    std::string     getLanguage()
    {
        // the user's first preferred language, e.g. "en" or "tr"
        std::string lang = "en";
        int count = 0;
        SDL_Locale** locales = SDL_GetPreferredLocales(&count);
        if (locales && count > 0 && locales[0]->language)
            lang = locales[0]->language;
        SDL_free(locales);
        return lang;
    }

    void    sleep(timeMS time)
    {
        SDL_Delay(time);
    }
}
