#include "Random.h"
#include <time.h>

namespace hydrogen
{
    Random& Random::global()
    {
        static Random rng((uint64_t)time(0));
        return rng;
    }
}
