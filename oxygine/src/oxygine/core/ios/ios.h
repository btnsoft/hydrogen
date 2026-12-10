#pragma once
#include "../ImageData.h"
#include <string>

namespace oxygine
{
    namespace file
    {
        std::string getSupportFolder();
    }

    class Image;



    void iosGetMemoryUsage(size_t& a);
    void iosNavigate(const char*);

    int64 iosGetFreeDiskspace();
}
