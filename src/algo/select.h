#ifndef SELECT_H
#define SELECT_H

#include <stddef.h>
#include "algo/sort.h"     /* SortCtx: the same counting/observer context */
#include "ds/heap.h"

/*
 * "Selection": find the k-th smallest element (k counts from 0, so k = 0
 * is the minimum and k = n/2 is the median) WITHOUT fully sorting.
 *
 * The three partition-based functions rearrange `a` so that afterwards
 *     a[0..k-1] <= a[k] <= a[k+1..n-1]
 * which means a[0..k] are also the k+1 smallest values (in no order).
 * Pass ctx = NULL for full speed, or a SortCtx to count/watch the work.
 * Requires k < n (returns 0 otherwise).
 */
int select_quick_naive(int *a, size_t n, size_t k, SortCtx *ctx);     /* last element as pivot */
int select_quick_median3(int *a, size_t n, size_t k, SortCtx *ctx);   /* median-of-three pivot */
int select_median_of_medians(int *a, size_t n, size_t k, SortCtx *ctx); /* worst case O(n)     */

/* Counting selection: tally values, walk the tally to position k.
 * O(n + range).  Does not modify `a`. */
int select_counting(const int *a, size_t n, size_t k);

/*
 * Top-k with a heap: the k smallest values, written to out[0..k-1] in
 * ascending order (so out[k-1] is the k-th smallest).  Reads `a` once,
 * front to back, keeping only k values in memory: it also works on a
 * stream too big to store.  Returns how many values were written.
 */
enum { TOPK_PUSH, TOPK_REPLACE, TOPK_SKIP };
typedef void (*TopKStep)(size_t i, int value, int action, const MinHeap *heap, void *user);
size_t select_topk_heap(const int *a, size_t n, size_t k, int *out, TopKStep step, void *user);

#endif
