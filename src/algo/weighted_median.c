/*
 * weighted_median.c - The weighted median
 *
 * IDEA
 *   Every value carries a weight.  The weighted median is the value where
 *   the weight BALANCES: at most half the total weight sits on smaller
 *   values and at most half on larger ones.  With equal weights it is the
 *   ordinary median.
 *
 *     value:   2    5    9    14
 *     weight:  1    1    1    7          total 10, half 5
 *     cumulative: 1  2    3    10   ->  first to reach 5 is 14
 *
 *   The plain median of {2, 5, 9, 14} is 5 to 9, but the heavy 14 drags
 *   the weighted median all the way to 14.
 *
 * WHY IT MATTERS
 *   It minimizes  cost(x) = sum of weight_i * |x - value_i|.
 *   Picture houses along a road, value = position and weight = residents:
 *   the weighted median is where to put the shop so the total distance
 *   walked is smallest.  (The weighted MEAN minimizes squared distances
 *   instead, which is why one far-away heavy point drags the mean so much.)
 *   Also used for robust averaging (one wild outlier cannot move it far),
 *   weighted voting, and inside robust regression and image filters.
 *
 * THREE WAYS TO COMPUTE IT
 *   1. Sort, then scan: sort by value, add weights until reaching half.
 *      O(n log n).  Simplest.
 *   2. Weighted quickselect: partition by value like quickselect (select.c),
 *      but measure each side by its total WEIGHT instead of its count, and
 *      continue into the side that contains the halfway weight.  O(n)
 *      average; O(n^2) with consistently bad pivots.
 *   3. The same with a median-of-medians pivot: every round discards at
 *      least ~30% of the ITEMS, so the worst case is O(n).
 *
 * WHICH PIVOT?  (see the "weighted median of sorted data" benchmark)
 *   last item ..... sorted input makes every pivot the maximum: O(n^2).
 *   median-of-3 ... usually great, but it is a heuristic: on sorted input
 *                   the 3-way partition reshuffles the larger half into a
 *                   pattern where median-of-3 keeps choosing poor pivots, so
 *                   the cost jumps around wildly with n.
 *   random ........ no input can be bad on purpose: expected O(n) always.
 *   median of medians ... guaranteed O(n), larger constant factor.
 *
 * PRECISE DEFINITION USED HERE (the "lower" weighted median)
 *   The smallest value x such that the weight of all items <= x is at least
 *   half the total:  2 * weight(<= x) >= total.  If the weight splits
 *   exactly in half between two values, any point between them is equally
 *   good; we return the lower one.
 */
#include "algo/weighted_median.h"
#include "algo/select.h"
#include "common/rng.h"
#include "common/util.h"

#include <string.h>

static int cmp_value(const void *a, const void *b)
{
    int x = ((const WeightedItem *)a)->value, y = ((const WeightedItem *)b)->value;
    return (x > y) - (x < y);
}

/* ---------------- 1. sort, then scan ---------------- */

int wmedian_sort_scan(WeightedItem *items, size_t n)
{
    if (n == 0) return 0;
    long long total = 0;
    for (size_t i = 0; i < n; i++) total += items[i].weight;

    qsort(items, n, sizeof *items, cmp_value);

    long long running = 0;
    for (size_t i = 0; i < n; i++) {
        running += items[i].weight;
        if (2 * running >= total) return items[i].value;   /* reached half */
    }
    return items[n - 1].value;
}

/* ---------------- 2 + 3. weighted quickselect ---------------- */

static void swap_items(WeightedItem *a, size_t i, size_t j)
{
    WeightedItem t = a[i]; a[i] = a[j]; a[j] = t;
}

/* 3-way partition of items[lo..hi] by value around v (see select.c):
 * afterwards [lo, *lt) < v,  [*lt, *gt] == v,  (*gt, hi] > v. */
static void partition3(WeightedItem *a, size_t lo, size_t hi, int v, size_t *lt, size_t *gt)
{
    size_t less_end = lo, i = lo, more_start = hi;
    while (i <= more_start) {
        if (a[i].value < v) {
            swap_items(a, less_end++, i++);
        } else if (a[i].value > v) {
            swap_items(a, i, more_start);
            if (more_start == 0) break;
            more_start--;
        } else {
            i++;
        }
    }
    *lt = less_end;
    *gt = more_start;
}

/* Median of the values of up to 5 items (tiny insertion sort on a copy). */
static int median_of_group(const WeightedItem *a, size_t lo, size_t hi)
{
    int v[5];
    size_t m = hi - lo + 1;
    for (size_t i = 0; i < m; i++) {
        int key = a[lo + i].value;
        size_t j = i;
        while (j > 0 && v[j - 1] > key) { v[j] = v[j - 1]; j--; }
        v[j] = key;
    }
    return v[(m - 1) / 2];
}

/*
 * Median-of-medians pivot VALUE for items[lo..hi]: the median of each
 * group of 5, then the median of those medians, found with the guaranteed
 * O(n) select from select.c.  (The pivot ignores weights on purpose: the
 * guarantee is about discarding ITEMS, which is what bounds the work.)
 */
static int mom_pivot_value(const WeightedItem *a, size_t lo, size_t hi)
{
    size_t n = hi - lo + 1, groups = (n + 4) / 5;
    int *medians = xmalloc(groups * sizeof *medians);
    for (size_t g = 0; g < groups; g++) {
        size_t start = lo + 5 * g;
        size_t end = start + 4 <= hi ? start + 4 : hi;
        medians[g] = median_of_group(a, start, end);
    }
    int pivot = select_median_of_medians(medians, groups, (groups - 1) / 2, NULL);
    free(medians);
    return pivot;
}

static int median3_value(const WeightedItem *a, size_t lo, size_t hi)
{
    int x = a[lo].value, y = a[lo + (hi - lo) / 2].value, z = a[hi].value;
    if ((x <= y && y <= z) || (z <= y && y <= x)) return y;
    if ((y <= x && x <= z) || (z <= x && x <= y)) return x;
    return z;
}

static void report(WMedianHook hook, void *user, WMedianState *s, int phase)
{
    if (!hook) return;
    s->phase = phase;
    hook(s, user);
}

int wmedian_select(WeightedItem *a, size_t n, WMedianPivot rule, WMedianHook hook, void *user)
{
    if (n == 0) return 0;
    WMedianState s;
    memset(&s, 0, sizeof s);
    s.items = a;
    s.n = n;
    for (size_t i = 0; i < n; i++) s.total += a[i].weight;
    s.target = (s.total + 1) / 2;        /* ceil(total/2): 2*w >= total <=> w >= target */
    s.lo = 0;
    s.hi = n - 1;
    s.below = 0;                          /* weight already known to be smaller */

    for (;;) {
        report(hook, user, &s, WM_ROUND_START);
        if (s.lo == s.hi) { s.answer = a[s.lo].value; break; }

        int v = rule == WM_PIVOT_LAST    ? a[s.hi].value
              : rule == WM_PIVOT_MEDIAN3 ? median3_value(a, s.lo, s.hi)
              : rule == WM_PIVOT_RANDOM  ? a[s.lo + rng_next() % (s.hi - s.lo + 1)].value
              :                            mom_pivot_value(a, s.lo, s.hi);

        size_t lt, gt;
        partition3(a, s.lo, s.hi, v, &lt, &gt);

        /* The only real change from plain quickselect: weigh the sides. */
        long long w_less = 0, w_equal = 0;
        for (size_t i = s.lo; i < lt; i++)  w_less  += a[i].weight;
        for (size_t i = lt; i <= gt; i++)   w_equal += a[i].weight;

        s.pivot = v; s.eq_lo = lt; s.eq_hi = gt; s.w_less = w_less; s.w_equal = w_equal;
        report(hook, user, &s, WM_PARTITIONED);

        if (s.below + w_less >= s.target) {              /* half is reached among the smaller */
            s.hi = lt - 1;
        } else if (s.below + w_less + w_equal >= s.target) {
            s.answer = v;                                /* the pivot's block crosses half */
            s.lo = lt; s.hi = gt;
            break;
        } else {                                         /* all of that is below half */
            s.below += w_less + w_equal;
            s.lo = gt + 1;
        }
    }
    report(hook, user, &s, WM_DONE);
    return s.answer;
}

long long wmedian_cost(const WeightedItem *items, size_t n, long long x)
{
    long long cost = 0;
    for (size_t i = 0; i < n; i++) {
        long long d = x - items[i].value;
        cost += items[i].weight * (d < 0 ? -d : d);
    }
    return cost;
}
