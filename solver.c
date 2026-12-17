/*
 * solver.c - Infer cache parameters using only hit/miss observations.
 */
#include "solver.h"

/* A second pass is all hits exactly when the first pass fit. Even a
 * random eviction must leave at least one of these distinct blocks out. */
static int fits(int count, uint32_t stride)
{
    cache_flush();
    for (int i = 0; i < count; ++i)
        cache_load(i * stride);
    for (int i = 0; i < count; ++i)
        if (!cache_load(i * stride))
            return 0;
    return 1;
}

static int detect_policy(int E, uint32_t stride)
{
    if (E == 1)
        return POLICY_LRU;

    int possible_lru = 1, possible_fifo = 1;
    for (int trial = 0; trial < 48; ++trial) {
        cache_flush();
        for (int i = 0; i < E; ++i)
            cache_load(i * stride);
        cache_load(0);
        cache_load(E * stride);

        /* FIFO evicts block 0. LRU evicts block 1 after the touch.
         * If 0 misses, reloading it changes the set, so stop this trial. */
        if (!cache_load(0)) {
            possible_lru = 0;
        } else {
            possible_fifo = 0;
            if (cache_load(stride))
                possible_lru = 0;
        }
        if (!possible_lru && !possible_fifo)
            return POLICY_RANDOM;
    }
    return possible_lru ? POLICY_LRU : POLICY_FIFO;
}

void solve(void)
{
    int b = 0, s = 1, E = 1;

    cache_flush();
    cache_load(0);
    while (b < 7 && cache_load(1u << b))
        ++b;

    /* The largest possible set index has nine bits. */
    uint32_t stride = 1u << (b + 9);
    while (E < 16 && fits(E + 1, stride))
        ++E;

    /* E+1 blocks fit until the stride maps them all to set zero. */
    while (s < 9 && fits(E + 1, 1u << (b + s)))
        ++s;

    cache_flush();
    cache_store(0);
    int write_allocate = cache_load(0);
    int policy = detect_policy(E, stride);
    report(b, s, E, policy, write_allocate);
}
