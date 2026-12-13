/*
 * select.c - Finding the k-th smallest element (median, percentiles, top-k)
 *
 * THE QUESTION
 *   "What is the median?"  "What are the 10 cheapest flights?"  Sorting
 *   answers it in O(n log n), but sorting does far more work than needed:
 *   we only care where ONE position ends up.
 *
 * QUICKSELECT (Hoare, 1961)
 *   Partition around a pivot exactly like quicksort.  Afterwards the pivot
 *   sits in its final position p.  If k < p the answer is on the left, if
 *   k > p it is on the right, and we simply IGNORE the other side.
 *
 *     quicksort:    recurse into BOTH halves  -> n + 2(n/2) + 4(n/4)... = O(n log n)
 *     quickselect:  recurse into ONE half     -> n + n/2 + n/4 + ...    = O(n)
 *
 *   Same weakness as quicksort: a bad pivot (e.g. the last element of
 *   sorted input) only peels off one element per round -> O(n^2).
 *
 * MEDIAN OF MEDIANS (Blum, Floyd, Pratt, Rivest, Tarjan, 1973)
 *   Choose a pivot that is GUARANTEED to be decent:
 *     1. split the range into groups of 5 and find each group's median
 *     2. recursively select the median of those n/5 medians
 *   That pivot is larger than ~30% and smaller than ~30% of the elements,
 *   so every round discards at least 30%: worst case O(n).  The constant
 *   factor is large, so in practice it is slower than quickselect on
 *   ordinary data.  Libraries use "introselect": quickselect, falling back
 *   to median of medians only if progress stalls.
 *
 * TOP-K WITH A HEAP
 *   Keep the k smallest values seen so far in a MAX-heap of size k.  Each
 *   new value either is ignored (bigger than the heap's max) or replaces
 *   the max.  O(n log k) time, O(k) memory, single pass: ideal for streams.
 *
 * COUNTING SELECTION
 *   For small integer ranges: tally each value, walk the tally until k
 *   values have been passed.  O(n + range), no comparisons at all.
 *
 * DUPLICATES
 *   All partitions here are 3-WAY ("Dutch national flag"): < pivot, == pivot,
 *   > pivot.  If k lands in the "==" block we are done immediately, so
 *   inputs with many equal values are fast (and median of medians keeps its
 *   O(n) guarantee).  Compare with the 2-way quicksort in sort.c, which
 *   degrades on few-unique data.
 */
#include "algo/select.h"
#include "algo/instrument.h"
#include "common/util.h"

#include <string.h>

typedef enum { PIVOT_LAST, PIVOT_MEDIAN3, PIVOT_MEDIAN_OF_MEDIANS } PivotRule;

static size_t select_range(int *a, size_t lo, size_t hi, size_t k, PivotRule rule, SortCtx *c);

/*
 * 3-way partition of a[lo..hi] around value v.  Afterwards:
 *     a[lo .. *lt_out-1]       < v
 *     a[*lt_out .. *gt_out]   == v
 *     a[*gt_out+1 .. hi]       > v
 */
static void partition3(int *a, size_t lo, size_t hi, int v, SortCtx *c,
                       size_t *lt_out, size_t *gt_out)
{
    size_t less_end = lo, i = lo, more_start = hi;   /* the three blocks' borders */
    while (i <= more_start) {
        if (lt(c, a[i], v, i, i)) {                 /* smaller: grow the left block  */
            if (less_end != i) swap_at(c, a, less_end, i);
            less_end++;
            i++;
        } else if (lt(c, v, a[i], i, i)) {          /* larger: send to the right end */
            swap_at(c, a, i, more_start);
            if (more_start == 0) break;
            more_start--;
        } else {                                    /* equal: leave in the middle    */
            i++;
        }
    }
    *lt_out = less_end;
    *gt_out = more_start;
}

/* Index of the median of a[lo], a[mid], a[hi] (moves nothing). */
static size_t median3_index(const int *a, size_t lo, size_t hi, SortCtx *c)
{
    size_t mid = lo + (hi - lo) / 2;
    int x = a[lo], y = a[mid], z = a[hi];
    if (lt(c, x, y, lo, mid)) {
        if (lt(c, y, z, mid, hi)) return mid;          /* x < y < z */
        return lt(c, x, z, lo, hi) ? hi : lo;          /* y is max  */
    }
    if (lt(c, x, z, lo, hi)) return lo;                /* y <= x < z */
    return lt(c, y, z, mid, hi) ? hi : mid;            /* x is max  */
}

/* Insertion sort of a tiny range (a group of <= 5 elements). */
static void sort_small(int *a, size_t lo, size_t hi, SortCtx *c)
{
    for (size_t i = lo + 1; i <= hi; i++) {
        int key = a[i];
        size_t j = i;
        while (j > lo && lt(c, key, a[j - 1], j, j - 1)) {
            put(c, a, j, a[j - 1]);
            j--;
        }
        put(c, a, j, key);
    }
}

/*
 * Median-of-medians pivot for a[lo..hi]:
 *   sort each group of 5, move each group's median to the front of the
 *   range, then recursively SELECT the median of those medians.
 * Returns the index where that pivot now sits.
 */
static size_t mom_pivot(int *a, size_t lo, size_t hi, SortCtx *c)
{
    size_t n = hi - lo + 1;
    if (n <= 5) {
        sort_small(a, lo, hi, c);
        return lo + (n - 1) / 2;
    }
    size_t medians = 0;
    for (size_t g = lo; g <= hi; g += 5) {
        size_t end = g + 4 <= hi ? g + 4 : hi;
        sort_small(a, g, end, c);                       /* step 1: group medians */
        size_t med = g + (end - g) / 2;
        if (lo + medians != med) swap_at(c, a, lo + medians, med);
        medians++;
        if (end == hi) break;
    }
    size_t mid = lo + (medians - 1) / 2;                /* step 2: median of them */
    select_range(a, lo, lo + medians - 1, mid, PIVOT_MEDIAN_OF_MEDIANS, c);
    return mid;
}

/*
 * The shared quickselect loop: narrow [lo, hi] until position k is known.
 * Iterative, so even an O(n^2) run uses no extra stack.  The only
 * difference between the three public functions is the pivot rule.
 */
static size_t select_range(int *a, size_t lo, size_t hi, size_t k, PivotRule rule, SortCtx *c)
{
    while (lo < hi) {
        mark_range(c, lo, hi);

        size_t p = rule == PIVOT_LAST    ? hi
                 : rule == PIVOT_MEDIAN3 ? median3_index(a, lo, hi, c)
                 :                         mom_pivot(a, lo, hi, c);
        mark_range(c, lo, hi);                      /* MoM may have zoomed in; restore */

        size_t lt_end, gt_start;
        partition3(a, lo, hi, a[p], c, &lt_end, &gt_start);

        if (k < lt_end)        hi = lt_end - 1;     /* answer is among the smaller ones */
        else if (k > gt_start) lo = gt_start + 1;   /* answer is among the larger ones  */
        else { lo = hi = k; break; }                /* k landed in the == block: done   */
    }
    mark_final(c, k);
    return k;
}

int select_quick_naive(int *a, size_t n, size_t k, SortCtx *c)
{
    if (n == 0 || k >= n) return 0;
    return a[select_range(a, 0, n - 1, k, PIVOT_LAST, c)];
}

int select_quick_median3(int *a, size_t n, size_t k, SortCtx *c)
{
    if (n == 0 || k >= n) return 0;
    return a[select_range(a, 0, n - 1, k, PIVOT_MEDIAN3, c)];
}

int select_median_of_medians(int *a, size_t n, size_t k, SortCtx *c)
{
    if (n == 0 || k >= n) return 0;
    return a[select_range(a, 0, n - 1, k, PIVOT_MEDIAN_OF_MEDIANS, c)];
}

int select_counting(const int *a, size_t n, size_t k)
{
    if (n == 0 || k >= n) return 0;
    int lo = a[0], hi = a[0];
    for (size_t i = 1; i < n; i++) {
        if (a[i] < lo) lo = a[i];
        if (a[i] > hi) hi = a[i];
    }
    size_t range = (size_t)((long long)hi - lo + 1);
    size_t *count = xcalloc(range, sizeof *count);
    for (size_t i = 0; i < n; i++) count[a[i] - lo]++;

    size_t seen = 0, v = 0;
    for (; v < range; v++) {                 /* walk until we pass position k */
        seen += count[v];
        if (seen > k) break;
    }
    free(count);
    return (int)((long long)v + lo);
}

/*
 * Our MinHeap always surfaces the SMALLEST key.  We need the LARGEST of
 * the kept values on top (it is the one to evict), so we store each value
 * negated: the smallest -x is the largest x.  (Fine for our inputs; a
 * production version would use a max-heap or a comparator, since -INT_MIN
 * overflows.)
 */
size_t select_topk_heap(const int *a, size_t n, size_t k, int *out, TopKStep step, void *user)
{
    if (k == 0) return 0;
    MinHeap h;
    heap_init(&h);
    for (size_t i = 0; i < n; i++) {
        int x = a[i], neg_max;
        if (h.size < k) {
            heap_push(&h, -x, 0);                          /* not full yet: keep it */
            if (step) step(i, x, TOPK_PUSH, &h, user);
        } else if (heap_peek(&h, &neg_max), x < -neg_max) {
            heap_pop(&h, NULL, NULL);                      /* evict the current max */
            heap_push(&h, -x, 0);
            if (step) step(i, x, TOPK_REPLACE, &h, user);
        } else if (step) {
            step(i, x, TOPK_SKIP, &h, user);               /* too big: ignore */
        }
    }
    size_t count = h.size;
    int neg;
    for (size_t i = count; i-- > 0; ) {                    /* pops come out largest first */
        heap_pop(&h, &neg, NULL);
        out[i] = -neg;
    }
    heap_free(&h);
    return count;
}
