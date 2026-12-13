#ifndef WEIGHTED_MEDIAN_H
#define WEIGHTED_MEDIAN_H

#include <stddef.h>

typedef struct {
    int value;
    int weight;      /* must be > 0 */
} WeightedItem;

/* Snapshot passed to the optional hook so the demo can draw each round. */
enum { WM_ROUND_START, WM_PARTITIONED, WM_DONE };
typedef struct {
    int                 phase;         /* WM_*                                       */
    const WeightedItem *items;
    size_t              n;
    size_t              lo, hi;        /* items still in play                        */
    long long           below;         /* weight of discarded items left of lo       */
    long long           target;        /* answer = first value whose cumulative       */
    long long           total;         /*   weight reaches target (= ceil(total / 2)) */
    int                 pivot;         /* WM_PARTITIONED: pivot value                */
    size_t              eq_lo, eq_hi;  /* WM_PARTITIONED: items equal to the pivot   */
    long long           w_less, w_equal; /* weight of items < pivot / == pivot       */
    int                 answer;        /* WM_DONE                                    */
} WMedianState;
typedef void (*WMedianHook)(const WMedianState *state, void *user);

typedef enum { WM_PIVOT_LAST, WM_PIVOT_MEDIAN3, WM_PIVOT_MEDIAN_OF_MEDIANS, WM_PIVOT_RANDOM } WMedianPivot;

/* All return the (lower) weighted median and may reorder `items`. */
int wmedian_sort_scan(WeightedItem *items, size_t n);
int wmedian_select(WeightedItem *items, size_t n, WMedianPivot rule, WMedianHook hook, void *user);

/* Total cost sum(weight * |x - value|): what the weighted median minimizes. */
long long wmedian_cost(const WeightedItem *items, size_t n, long long x);

#endif
