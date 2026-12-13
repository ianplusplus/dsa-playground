#ifndef SORT_H
#define SORT_H

#include <stddef.h>

/* Events reported to an optional observer (the animation uses these). */
typedef enum {
    SORT_EV_COMPARE,   /* about to compare positions i and j            */
    SORT_EV_SWAP,      /* positions i and j were just swapped           */
    SORT_EV_WRITE,     /* position i was just overwritten               */
    SORT_EV_FINAL,     /* position i now holds its final sorted value   */
    SORT_EV_RANGE      /* only positions i..j are still in play (select) */
} SortEvent;

/*
 * Pass NULL for the fastest possible sort (used by the benchmarks).
 * Pass a SortCtx to count work, and optionally set on_event to watch it.
 */
typedef struct SortCtx {
    unsigned long long compares;
    unsigned long long writes;          /* a swap counts as 2 writes */
    void (*on_event)(struct SortCtx *ctx, SortEvent ev, size_t i, size_t j);
    void *user;
} SortCtx;

typedef void (*SortFn)(int *a, size_t n, SortCtx *ctx);

void sort_bubble(int *a, size_t n, SortCtx *ctx);
void sort_selection(int *a, size_t n, SortCtx *ctx);
void sort_insertion(int *a, size_t n, SortCtx *ctx);
void sort_shell(int *a, size_t n, SortCtx *ctx);
void sort_merge(int *a, size_t n, SortCtx *ctx);
void sort_quick_naive(int *a, size_t n, SortCtx *ctx);
void sort_quick_median3(int *a, size_t n, SortCtx *ctx);
void sort_heap(int *a, size_t n, SortCtx *ctx);
void sort_counting(int *a, size_t n, SortCtx *ctx);
void sort_radix(int *a, size_t n, SortCtx *ctx);

/* A catalogue so menus and benchmarks can loop over every algorithm. */
typedef enum {
    SORT_ID_BUBBLE, SORT_ID_SELECTION, SORT_ID_INSERTION, SORT_ID_SHELL,
    SORT_ID_MERGE, SORT_ID_QUICK_NAIVE, SORT_ID_QUICK_MEDIAN3, SORT_ID_HEAP,
    SORT_ID_COUNTING, SORT_ID_RADIX, SORT_ID_COUNT
} SortId;

typedef struct {
    const char *name;
    const char *function;   /* C function name, to find it in sort.c */
    SortFn      fn;
    const char *best, *average, *worst, *space;
    int         stable;     /* equal keys keep their relative order */
    const char *note;
} SortAlgo;

extern const SortAlgo SORT_ALGOS[SORT_ID_COUNT];

#endif
