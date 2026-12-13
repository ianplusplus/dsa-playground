/*
 * rng.c - xorshift64* generator: tiny, fast, statistically decent.
 */
#include "common/rng.h"

static uint64_t g_state = 0x9E3779B97F4A7C15ULL;

void rng_seed(uint64_t seed)
{
    g_state = seed ? seed : 0x9E3779B97F4A7C15ULL;
}

uint32_t rng_next(void)
{
    g_state ^= g_state >> 12;
    g_state ^= g_state << 25;
    g_state ^= g_state >> 27;
    return (uint32_t)((g_state * 0x2545F4914F6CDD1DULL) >> 32);
}

int rng_range(int lo, int hi)
{
    uint32_t span = (uint32_t)(hi - lo) + 1u;
    return lo + (int)(rng_next() % span);
}

void rng_shuffle(int *a, size_t n)
{
    /* Fisher-Yates: walk backwards, swap each slot with a random earlier one */
    for (size_t i = n; i > 1; i--) {
        size_t j = rng_next() % i;
        int t = a[i - 1]; a[i - 1] = a[j]; a[j] = t;
    }
}

const char *pattern_name(Pattern p)
{
    switch (p) {
    case PAT_RANDOM:        return "random";
    case PAT_SORTED:        return "sorted";
    case PAT_REVERSED:      return "reversed";
    case PAT_NEARLY_SORTED: return "nearly sorted";
    case PAT_FEW_UNIQUE:    return "few unique";
    default:                return "?";
    }
}

void pattern_fill(int *a, size_t n, Pattern p)
{
    for (size_t i = 0; i < n; i++) a[i] = (int)(4 * i + 1);

    switch (p) {
    case PAT_RANDOM:
        rng_shuffle(a, n);
        break;
    case PAT_SORTED:
        break;
    case PAT_REVERSED:
        for (size_t i = 0; i < n / 2; i++) {
            int t = a[i]; a[i] = a[n - 1 - i]; a[n - 1 - i] = t;
        }
        break;
    case PAT_NEARLY_SORTED: {
        size_t swaps = n / 20 + 1;
        for (size_t s = 0; s < swaps && n > 1; s++) {
            size_t i = rng_next() % n;
            size_t j = (i + 1 + rng_next() % 8) % n;
            int t = a[i]; a[i] = a[j]; a[j] = t;
        }
        break;
    }
    case PAT_FEW_UNIQUE:
        for (size_t i = 0; i < n; i++) a[i] = 4 * rng_range(0, 9) + 1;
        break;
    default:
        break;
    }
}
