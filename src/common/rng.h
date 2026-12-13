/*
 * rng.h - Deterministic random numbers and test-data patterns.
 *
 * Our own generator (instead of rand()) means every run, on every OS,
 * produces the same "random" data for the same seed, so benchmark
 * results are reproducible and comparable.
 */
#ifndef RNG_H
#define RNG_H

#include <stddef.h>
#include <stdint.h>

void     rng_seed(uint64_t seed);
uint32_t rng_next(void);
int      rng_range(int lo, int hi);          /* inclusive on both ends */
void     rng_shuffle(int *a, size_t n);      /* Fisher-Yates shuffle   */

/* Input shapes.  Many algorithms behave very differently on each. */
typedef enum {
    PAT_RANDOM,         /* distinct keys in random order              */
    PAT_SORTED,         /* distinct keys, ascending                   */
    PAT_REVERSED,       /* distinct keys, descending                  */
    PAT_NEARLY_SORTED,  /* ascending with ~5% of elements out of place */
    PAT_FEW_UNIQUE,     /* only 10 distinct values, random order       */
    PAT_COUNT
} Pattern;

const char *pattern_name(Pattern p);

/* Fills a[0..n) with keys drawn from {1, 5, 9, ..., 4n-3} (step 4, so that
 * values like 2, 3 or 4 are guaranteed misses when searching). */
void pattern_fill(int *a, size_t n, Pattern p);

#endif
