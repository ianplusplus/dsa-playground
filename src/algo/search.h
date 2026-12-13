#ifndef SEARCH_H
#define SEARCH_H

#include <stddef.h>

/* Optional observer: called before each probe with the current search
 * window [lo, hi] (inclusive) and the index being examined. */
typedef void (*ProbeFn)(size_t lo, size_t probe, size_t hi, void *user);

/* Each returns the index of key, or -1.  *probes receives the number of
 * elements examined (may be NULL). */
long search_linear(const int *a, size_t n, int key, size_t *probes, ProbeFn fn, void *user);
long search_binary(const int *a, size_t n, int key, size_t *probes, ProbeFn fn, void *user);
long search_interpolation(const int *a, size_t n, int key, size_t *probes, ProbeFn fn, void *user);

#endif
