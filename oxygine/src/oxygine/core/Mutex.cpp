#include "Mutex.h"

namespace oxygine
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
