#pragma once
#include <stdint.h>

namespace hydrogen
{
    /**
    Random numbers that are the same on every platform: a given seed gives the same sequence
    on macOS, Windows, Android and iOS, unlike rand(). PCG32 (pcg-random.org).

        Random rng(42);
        int face = rng.nextInt(1, 6);
        float angle = rng.nextFloat(0, MATH_PI * 2);

    Random::global() is the engine's shared generator, used by scalar::randFloat too. It is
    seeded from the clock at startup, and with 1 when the autopilot runs (or with HYDROGEN_SEED
    when that is set), so scripted runs draw the same numbers every time. Use it from the main
    thread only; give other threads their own Random.
    */
    class Random
    {
    public:
        explicit Random(uint64_t seed = 1) { setSeed(seed); }

        void setSeed(uint64_t seed)
        {
            _state = 0;
            next();
            _state += seed;
            next();
        }

        // 32 random bits
        uint32_t next()
        {
            uint64_t old = _state;
            _state = old * 6364136223846793005ULL + 1442695040888963407ULL;
            uint32_t xorshifted = (uint32_t)(((old >> 18u) ^ old) >> 27u);
            uint32_t rot = (uint32_t)(old >> 59u);
            return (xorshifted >> rot) | (xorshifted << ((0u - rot) & 31u));
        }

        // [0, n), 0 when n <= 0
        int nextInt(int n)
        {
            if (n <= 0)
                return 0;
            return (int)(((uint64_t)next() * (uint32_t)n) >> 32);
        }

        // [lo, hi], both included
        int nextInt(int lo, int hi)
        {
            return lo + nextInt(hi - lo + 1);
        }

        // [0, 1)
        float nextFloat()
        {
            return (next() >> 8) * (1.0f / 16777216.0f);
        }

        // [lo, hi)
        float nextFloat(float lo, float hi)
        {
            return lo + nextFloat() * (hi - lo);
        }

        bool nextBool()
        {
            return (next() >> 31) != 0;
        }

        static Random& global();

    private:
        uint64_t _state;
    };
}
