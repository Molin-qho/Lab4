#include "solver.h"

void solve(void)
{
    int b = 0;
    int s = 9;
    int E = 16;
    int write_allocate = 0;
    int policy = POLICY_LRU;
    int i, n, candidate, trial, evicted;
    int miss0 = 0, miss1 = 0;
    const int TRIALS = 192;

    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b)) {
        b++;
    }

    {
        uint32_t stride = 1u << (b + 9);

        for (n = 1; n <= 16; n++) {
            evicted = 0;

            for (trial = 0; trial < TRIALS; trial++) {
                cache_flush();
                cache_load(0);

                for (i = 1; i <= n; i++) {
                    cache_load((uint32_t)i * stride);
                }

                if (!cache_load(0)) {
                    evicted = 1;
                    break;
                }
            }

            if (evicted) {
                E = n;
                break;
            }
        }
    }

    for (candidate = 1; candidate <= 9; candidate++) {
        uint32_t stride = 1u << (b + candidate);
        evicted = 0;

        for (trial = 0; trial < TRIALS; trial++) {
            cache_flush();
            cache_load(0);

            for (i = 1; i <= E; i++) {
                cache_load((uint32_t)i * stride);
            }

            if (!cache_load(0)) {
                evicted = 1;
                break;
            }
        }

        if (evicted) {
            s = candidate;
            break;
        }
    }

    cache_flush();
    cache_store(0);
    write_allocate = cache_load(0);

    if (E > 1) {
        uint32_t stride = 1u << (b + s);

        for (trial = 0; trial < TRIALS; trial++) {
            cache_flush();

            for (i = 0; i < E; i++) {
                cache_load((uint32_t)i * stride);
            }

            cache_load(0);
            cache_load((uint32_t)E * stride);

            if (!cache_load(0)) {
                miss0++;
            }
        }

        for (trial = 0; trial < TRIALS; trial++) {
            cache_flush();

            for (i = 0; i < E; i++) {
                cache_load((uint32_t)i * stride);
            }

            cache_load(0);
            cache_load((uint32_t)E * stride);

            if (!cache_load(stride)) {
                miss1++;
            }
        }

        if (miss0 == 0 && miss1 == TRIALS) {
            policy = POLICY_LRU;
        } else if (miss0 == TRIALS && miss1 == 0) {
            policy = POLICY_FIFO;
        } else {
            policy = POLICY_RANDOM;
        }
    }

    report(b, s, E, policy, write_allocate);
}