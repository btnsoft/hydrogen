#include "Mutex.h"

namespace hydrogen
{
    Mutex::Mutex(bool recursive)
    {
    }

    Mutex::~Mutex()
    {
    }

    void Mutex::lock()
    {
        _handle.lock();
    }

    void Mutex::unlock()
    {
        _handle.unlock();
    }
}
