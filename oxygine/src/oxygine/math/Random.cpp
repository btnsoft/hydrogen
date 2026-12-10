#include "Random.h"
#include <time.h>

namespace oxygine
{
    Random& Random::global()
    {
        static Random rng((uint64_t)time(0));
        return rng;
    }
}
