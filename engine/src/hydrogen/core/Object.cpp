#include "Object.h"
#include "Mutex.h"
#include "log.h"
#include "../utils/stringUtils.h"
#include <algorithm>
#include <stdio.h>
#include <string.h>
#include <typeinfo>
#include "../EventDispatcher.h"

namespace hydrogen
{
    ObjectBase::__createdObjects&   ObjectBase::__getCreatedObjects()
    {
        static __createdObjects __objects;
        return __objects;
    }

    int ObjectBase::_lastID = 0;
    int ObjectBase::_assertCtorID = -1;
    int ObjectBase::_assertDtorID = -1;
    bool _tracingLeaks = false;



    //Mutex mutexDebugList;

    Mutex& getMutex()
    {
        static Mutex mutex;
        return mutex;
    }

    std::string* ObjectBase::__getName() const
    {
#if DYNAMIC_OBJECT_NAME
        if (!__name)
        {
            __name = new std::string;
        }
        return __name;
#else
        return &__name;
#endif
    }

    const std::string& ObjectBase::getName() const
    {
        return *__getName();
    }

    bool ObjectBase::isName(const std::string& name) const
    {
        return isName(name.c_str());
    }

    bool ObjectBase::isName(const char* name) const
    {
#if DYNAMIC_OBJECT_NAME
        if (__name && !strcmp(__name->c_str(), name))
            return true;
#else
        if (__name == name)
            return true;
#endif
        return false;
    }

    void ObjectBase::setName(const std::string& name)
    {
        std::string* n = __getName();
        *n = name;
    }

    ObjectBase::ObjectBase(const ObjectBase& src): __id(0), __name(0)
    {
        __addToDebugList(this);

        __userData64 = src.__userData64;
#if DYNAMIC_OBJECT_NAME
        if (src.__name)
            setName(*src.__name);
#else
        setName(src.__name);
#endif
        __generateID();
    }

    void ObjectBase::__removeFromDebugList()
    {
        __removeFromDebugList(this);
    }

    void ObjectBase::__generateID()
    {
        __id = ++_lastID;

        //HY_ASSERT(__id != 266);
#ifdef HY_DEBUG
        HY_ASSERT(_assertCtorID != __id);
#endif
    }

    ObjectBase::ObjectBase(bool assignID): __id(0)
    {
        __userData64 = 0;

#if DYNAMIC_OBJECT_NAME
        __name = 0;
#endif
        __addToDebugList(this);

        if (assignID)
            __generateID();
    }

    void ObjectBase::showAssertInCtor(int id)
    {
        _assertCtorID = id;
    }

    void ObjectBase::showAssertInDtor(int id)
    {
        _assertDtorID = id;
    }

    void ObjectBase::__freeName() const
    {
#if DYNAMIC_OBJECT_NAME
        if (__name)
        {
            delete __name;
            __name = nullptr;
        }
#else
        __name.clear();
#endif
    }

    ObjectBase::~ObjectBase()
    {
#ifdef HY_DEBUG
        HY_ASSERT(_assertDtorID != __id);
#endif

#ifdef HYDROGEN_DEBUG_TRACE_LEAKS
        __removeFromDebugList(this);
#endif

        __freeName();
    }

    void ObjectBase::__startTracingLeaks()
    {
        _tracingLeaks = true;
    }

    void ObjectBase::__stopTracingLeaks()
    {
        _tracingLeaks = false;
    }

    void ObjectBase::__addToDebugList(ObjectBase* base)
    {
#ifdef HYDROGEN_DEBUG_TRACE_LEAKS
        if (_tracingLeaks)
        {
            MutexAutoLock m(getMutex());
            base->__traceLeak = true;
            __getCreatedObjects().push_back(base);
        }
#endif
    }

    void ObjectBase::__removeFromDebugList(ObjectBase* base)
    {
#ifdef HYDROGEN_DEBUG_TRACE_LEAKS
        if (_tracingLeaks)
        {
            MutexAutoLock m_(getMutex());
            if (base->__traceLeak)
            {
                base->__traceLeak = false;
                __createdObjects& objs = __getCreatedObjects();
                __createdObjects::iterator i = std::find(objs.begin(), objs.end(), base);
                HY_ASSERT(i != objs.end());
                objs.erase(i);
            }
        }
#endif
    }

    void ObjectBase::dumpObject() const
    {
        const Object* o = dynamic_cast<const Object*>(this);
        std::string name;

        char refs[16] = "-";
        if (o)
        {
            safe_sprintf(refs, "%d", o->_ref_counter);
#if DYNAMIC_OBJECT_NAME
            if (o->__name)
                name = *o->__name;
#else
            name = o->__name;
#endif
        }


        int cbs = 0;
        if (o && o->_ref_counter)
        {
            const EventDispatcher* ed = dynamic_cast<const EventDispatcher*>(o);
            if (ed)
                cbs = ed->getListenersCount();
        }

        logs::messageln("id = %d, name = '%s', typeid = '%s', callbacks = '%d' refs = %s", this->__id, name.c_str(), typeid(*this).name(), cbs, refs);
    }

    void ObjectBase::dumpCreatedObjects()
    {
#ifdef HYDROGEN_DEBUG_TRACE_LEAKS
        MutexAutoLock m(getMutex());

        logs::messageln("\n\n\nallocated objects:");
        int n = 0;
        __createdObjects& objs = __getCreatedObjects();
        for (__createdObjects::iterator i = objs.begin(); i != objs.end(); ++i)
        {
            ObjectBase* object = *i;
            //logs::message("%d)", n);
            object->dumpObject();

            ++n;
        }
        logs::message("total: %d -----------------------------\n\n\n", (int)objs.size());
#endif
    }

    Object::Object(const Object& src): ObjectBase(src)
    {
#ifdef HY_DEBUG
        __check = 0xABCDEFAB;
#endif
    }

    Object::Object(bool assignUniqueID): ObjectBase(assignUniqueID)
    {
#ifdef HY_DEBUG
        __check = 0xABCDEFAB;
#endif
    }
#ifdef HY_DEBUG
    void Object::__doCheck()
    {
        HY_ASSERT(this);
        HY_ASSERT(__check == 0xABCDEFAB);
    }
#endif
}