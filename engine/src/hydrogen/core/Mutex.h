#pragma once
#include "../hydrogen-include.h"
#include <mutex>

namespace hydrogen
{
    class Mutex
    {
    public:
        Mutex(bool recursive = false);
        ~Mutex();

        void lock();
        void unlock();

    private:
        Mutex(const Mutex&) {}
        void operator = (const Mutex&) {}

        // always recursive: a plain mutex locked twice from one thread would deadlock
        std::recursive_mutex _handle;
    };

    class MutexAutoLock
    {
    public:
        MutexAutoLock(Mutex& m): _m(m) {_m.lock();}
        ~MutexAutoLock() {_m.unlock();}

    private:
        Mutex& _m;
    };
}
