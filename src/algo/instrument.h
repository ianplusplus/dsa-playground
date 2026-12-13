/*
 * instrument.h - The tiny helpers that sort.c and select.c use to
 * touch the array:
 *
 *     lt(c, x, y, i, j)   is x < y ?        (x came from a[i], y from a[j])
 *     swap_at(c, a, i, j) swap a[i] and a[j]
 *     put(c, a, i, v)     a[i] = v
 *     mark_final(c, i)    a[i] is in its final place (for the animation)
 *     mark_range(c, i, j) only a[i..j] is still in play  (for selection)
 *
 * With ctx == NULL they compile down to the plain operation.  With a
 * context they also count work and notify the visualizer.
 */
#ifndef INSTRUMENT_H
#define INSTRUMENT_H

#include "algo/sort.h"

static inline int lt(SortCtx *c, int x, int y, size_t i, size_t j)
{
    if (c) {
        c->compares++;
        if (c->on_event) c->on_event(c, SORT_EV_COMPARE, i, j);
    }
    return x < y;
}

static inline void swap_at(SortCtx *c, int *a, size_t i, size_t j)
{
    int t = a[i]; a[i] = a[j]; a[j] = t;
    if (c) {
        c->writes += 2;
        if (c->on_event) c->on_event(c, SORT_EV_SWAP, i, j);
    }
}

static inline void put(SortCtx *c, int *a, size_t i, int v)
{
    a[i] = v;
    if (c) {
        c->writes++;
        if (c->on_event) c->on_event(c, SORT_EV_WRITE, i, i);
    }
}

static inline void mark_final(SortCtx *c, size_t i)
{
    if (c && c->on_event) c->on_event(c, SORT_EV_FINAL, i, i);
}

static inline void mark_range(SortCtx *c, size_t i, size_t j)
{
    if (c && c->on_event) c->on_event(c, SORT_EV_RANGE, i, j);
}

#endif
