#pragma once
#include "../hydrogen-include.h"
#include "../core/file.h"

namespace hydrogen
{
    class ImageData;
    /**
    supported formats = "tga"
    */
    void saveImage(const ImageData& im, const char* path, const char* format = "tga");
}