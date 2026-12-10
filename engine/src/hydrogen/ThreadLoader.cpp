#include "ThreadLoader.h"
#include "Event.h"
#include "actor/Stage.h"
#include "core/hydrogen.h"
#include "res/Resource.h"
#include "res/Resources.h"

namespace hydrogen
{
    ThreadLoader::ThreadLoader(): _threadDone(false)
    {
    }

    ThreadLoader::~ThreadLoader()
    {
        if (_thread.joinable())
        {
            if (_thread.get_id() != std::this_thread::get_id())
                _thread.join();
            else
                _thread.detach();
        }
    }


    void ThreadLoader::add(Resources* res)
    {
        _resources.push_back(res);
    }

    void ThreadLoader::add(Resource* res)
    {
        _ress.push_back(res);
    }

    void ThreadLoader::add(const std::function< void() >& v)
    {
        _funcs.push_back(v);
    }

    bool ThreadLoader::isCompleted()
    {
        return _threadDone;
    }

    void* ThreadLoader::_staticThreadFunc(void* t)
    {
        ThreadLoader* This = (ThreadLoader*)t;
        This->_threadFunc();
        return 0;
    }

    void ThreadLoader::load()
    {
        _threadFunc();
    }

    void ThreadLoader::unload()
    {
        for (resources::iterator i = _resources.begin(); i != _resources.end(); ++i)
        {
            Resources* res = *i;
            res->unload();
        }

        for (ress::iterator i = _ress.begin(); i != _ress.end(); ++i)
        {
            Resource* res = *i;
            res->unload();
        }
    }


    void ThreadLoader::threadDone(const ThreadDispatcher::message& msg)
    {
        ThreadLoader* tl = (ThreadLoader*)msg.cbData;

        tl->loaded(0);
    }

    void ThreadLoader::_load()
    {

        for (resources::iterator i = _resources.begin(); i != _resources.end(); ++i)
        {
            Resources* res = *i;
            res->load();
        }

        for (ress::iterator i = _ress.begin(); i != _ress.end(); ++i)
        {
            Resource* res = *i;
            //logs::messageln("loading res: %s", res->getName().c_str());
            res->load();
        }

        for (funcs::iterator i = _funcs.begin(); i != _funcs.end(); ++i)
        {
            (*i)();
        }
    }

    void ThreadLoader::_threadFunc()
    {
        _load();
        core::getMainThreadDispatcher().postCallback(0, 0, 0, threadDone, this);
    }

    void ThreadLoader::loaded(Event*)
    {
        _threadDone = true;
        Event ev(ThreadLoader::COMPLETE, true);
        dispatchEvent(&ev);
        releaseRef();
    }

    void ThreadLoader::start()
    {
        _threadDone = false;
        addRef();


        if (_thread.joinable()) // a previous load, keep it running as before
            _thread.detach();
        _thread = std::thread(_staticThreadFunc, this);
    }
}