/*
 * sort.c - Ten sorting algorithms, from naive to clever
 *
 * HOW TO READ THIS FILE
 *   Every algorithm reads and writes the array through four tiny helpers:
 *
 *     lt(c, x, y, i, j)   is x < y ?        (x came from a[i], y from a[j])
 *     swap_at(c, a, i, j) swap a[i] and a[j]
 *     put(c, a, i, v)     a[i] = v
 *     mark_final(c, i)    a[i] is in its final place (for the animation)
 *
 *   With ctx == NULL they compile down to the plain operation.  With a
 *   context they also count comparisons/writes and notify the visualizer.
 *   So the code below is exactly what you would write without any
 *   instrumentation, with `a[i] < a[j]` spelled `lt(c, a[i], a[j], i, j)`.
 *
 * QUICK GUIDE
 *   O(n^2):       bubble, selection, insertion  - simple; insertion sort is
 *                 genuinely good for tiny or nearly-sorted arrays.
 *   O(n log n):   merge (stable, extra memory), quick (fastest on average,
 *                 bad pivots hurt), heap (in place, guaranteed, but slower
 *                 in practice: it jumps around memory).
 *   Sub-n log n:  shell (gap insertion sort, ~n^1.25 in practice).
 *   Non-comparison: counting and radix: O(n + k) / O(d * n) for integers,
 *                 beating the n log n bound that limits comparison sorts.
 */
#include "algo/sort.h"
#include "common/util.h"

#include <string.h>

/* ------------------------------------------------------------------ */
/* Instrumentation helpers                                            */
/* ------------------------------------------------------------------ */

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

/* ------------------------------------------------------------------ */
/* Bubble sort: repeatedly swap adjacent out-of-order pairs.           */
/* After pass k, the k largest values have "bubbled" to the end.       */
/* ------------------------------------------------------------------ */
void sort_bubble(int *a, size_t n, SortCtx *c)
{
    if (n < 2) return;
    for (size_t end = n - 1; end > 0; end--) {
        int swapped = 0;
        for (size_t i = 0; i < end; i++) {
            if (lt(c, a[i + 1], a[i], i + 1, i)) {
                swap_at(c, a, i, i + 1);
                swapped = 1;
            }
        }
        mark_final(c, end);
        if (!swapped) break;    /* no swaps = sorted: best case is O(n) */
    }
}

/* ------------------------------------------------------------------ */
/* Selection sort: find the minimum of the unsorted part, swap it to   */
/* the front.  Always n^2/2 comparisons, but at most n-1 swaps.        */
/* ------------------------------------------------------------------ */
void sort_selection(int *a, size_t n, SortCtx *c)
{
    for (size_t i = 0; i + 1 < n; i++) {
        size_t min = i;
        for (size_t j = i + 1; j < n; j++)
            if (lt(c, a[j], a[min], j, min)) min = j;
        if (min != i) swap_at(c, a, i, min);
        mark_final(c, i);
    }
}

/* ------------------------------------------------------------------ */
/* Insertion sort: grow a sorted prefix; take the next element and     */
/* shift bigger elements right until its slot opens up.  Like sorting  */
/* a hand of playing cards.  On nearly-sorted data the inner loop      */
/* barely runs, so it approaches O(n).                                  */
/* ------------------------------------------------------------------ */
void sort_insertion(int *a, size_t n, SortCtx *c)
{
    for (size_t i = 1; i < n; i++) {
        int key = a[i];
        size_t j = i;
        while (j > 0 && lt(c, key, a[j - 1], j, j - 1)) {
            put(c, a, j, a[j - 1]);     /* shift right */
            j--;
        }
        put(c, a, j, key);              /* drop key into the gap */
    }
}

/* ------------------------------------------------------------------ */
/* Shell sort: insertion sort on elements `gap` apart, with shrinking  */
/* gaps (Knuth: 1, 4, 13, 40, ...).  Big gaps move far-away elements   */
/* quickly; the final gap-1 pass is plain insertion sort on almost-    */
/* sorted data.                                                        */
/* ------------------------------------------------------------------ */
void sort_shell(int *a, size_t n, SortCtx *c)
{
    size_t gap = 1;
    while (gap < n / 3) gap = 3 * gap + 1;

    for (; gap > 0; gap /= 3) {
        for (size_t i = gap; i < n; i++) {
            int key = a[i];
            size_t j = i;
            while (j >= gap && lt(c, key, a[j - gap], j, j - gap)) {
                put(c, a, j, a[j - gap]);
                j -= gap;
            }
            put(c, a, j, key);
        }
    }
}

/* ------------------------------------------------------------------ */
/* Merge sort: split in half, sort each half, merge the two sorted     */
/* halves.  log2(n) levels of splitting, O(n) merging per level.       */
/* ------------------------------------------------------------------ */
static void merge_rec(int *a, int *aux, size_t lo, size_t hi, SortCtx *c)
{
    if (hi - lo < 2) return;                    /* 0 or 1 element: sorted */
    size_t mid = lo + (hi - lo) / 2;
    merge_rec(a, aux, lo, mid, c);              /* sort left  half [lo, mid) */
    merge_rec(a, aux, mid, hi, c);              /* sort right half [mid, hi) */

    memcpy(aux + lo, a + lo, (hi - lo) * sizeof *a);
    size_t i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {
        /* take from the right only if STRICTLY smaller: that keeps equal
         * keys in their original order, which makes merge sort stable */
        if (lt(c, aux[j], aux[i], j, i)) put(c, a, k++, aux[j++]);
        else                             put(c, a, k++, aux[i++]);
    }
    while (i < mid) put(c, a, k++, aux[i++]);   /* leftovers */
    while (j < hi)  put(c, a, k++, aux[j++]);
}

void sort_merge(int *a, size_t n, SortCtx *c)
{
    if (n < 2) return;
    int *aux = xmalloc(n * sizeof *aux);         /* the O(n) extra memory */
    merge_rec(a, aux, 0, n, c);
    free(aux);
}

/* ------------------------------------------------------------------ */
/* Quicksort: pick a pivot, partition into [< pivot] pivot [>= pivot], */
/* then sort both sides.  Average O(n log n), with tiny constants.     */
/*                                                                     */
/* The naive version always uses the LAST element as pivot.  On sorted */
/* input that is the maximum, so one side is empty every time: n       */
/* levels of n work = O(n^2).  Median-of-three looks at first, middle  */
/* and last and picks the middle value, which fixes sorted input.      */
/* ------------------------------------------------------------------ */

/* Lomuto partition of a[lo..hi] around pivot a[hi]; returns pivot's spot. */
static long partition(int *a, long lo, long hi, SortCtx *c)
{
    int pivot = a[hi];
    long i = lo;                       /* a[lo..i) holds values < pivot */
    for (long j = lo; j < hi; j++) {
        if (lt(c, a[j], pivot, (size_t)j, (size_t)hi)) {
            if (i != j) swap_at(c, a, (size_t)i, (size_t)j);
            i++;
        }
    }
    if (i != hi) swap_at(c, a, (size_t)i, (size_t)hi);
    mark_final(c, (size_t)i);          /* the pivot is now in final place */
    return i;
}

/* Order a[lo], a[mid], a[hi] so that the median ends up at a[hi]. */
static void median_of_three(int *a, long lo, long hi, SortCtx *c)
{
    long mid = lo + (hi - lo) / 2;
    if (lt(c, a[mid], a[lo], (size_t)mid, (size_t)lo)) swap_at(c, a, (size_t)lo, (size_t)mid);
    if (lt(c, a[hi],  a[lo], (size_t)hi,  (size_t)lo)) swap_at(c, a, (size_t)lo, (size_t)hi);
    if (lt(c, a[mid], a[hi], (size_t)mid, (size_t)hi)) swap_at(c, a, (size_t)mid, (size_t)hi);
}

static void quick_rec(int *a, long lo, long hi, SortCtx *c, int use_median3)
{
    while (lo < hi) {
        if (use_median3) median_of_three(a, lo, hi, c);
        long p = partition(a, lo, hi, c);

        /* Recurse into the SMALLER side and loop on the larger one.  This
         * keeps the call stack O(log n) deep even when the running time
         * degrades to O(n^2), so bad inputs are slow but never crash. */
        if (p - lo < hi - p) {
            quick_rec(a, lo, p - 1, c, use_median3);
            lo = p + 1;
        } else {
            quick_rec(a, p + 1, hi, c, use_median3);
            hi = p - 1;
        }
    }
    if (lo == hi) mark_final(c, (size_t)lo);
}

void sort_quick_naive(int *a, size_t n, SortCtx *c)
{
    if (n > 1) quick_rec(a, 0, (long)n - 1, c, 0);
}

void sort_quick_median3(int *a, size_t n, SortCtx *c)
{
    if (n > 1) quick_rec(a, 0, (long)n - 1, c, 1);
}

/* ------------------------------------------------------------------ */
/* Heap sort: turn the array into a MAX-heap (see ds/heap.c), then     */
/* repeatedly swap the max (root) to the end and shrink the heap.      */
/* ------------------------------------------------------------------ */
static void sift_down_max(int *a, size_t i, size_t n, SortCtx *c)
{
    for (;;) {
        size_t l = 2 * i + 1, r = l + 1, big = i;
        if (l < n && lt(c, a[big], a[l], big, l)) big = l;
        if (r < n && lt(c, a[big], a[r], big, r)) big = r;
        if (big == i) return;
        swap_at(c, a, i, big);
        i = big;
    }
}

void sort_heap(int *a, size_t n, SortCtx *c)
{
    if (n < 2) return;
    for (size_t i = n / 2; i-- > 0; )           /* build max-heap: O(n) */
        sift_down_max(a, i, n, c);
    for (size_t end = n - 1; end > 0; end--) {
        swap_at(c, a, 0, end);                  /* max goes to the back */
        mark_final(c, end);
        sift_down_max(a, 0, end, c);            /* fix the smaller heap */
    }
}

/* ------------------------------------------------------------------ */
/* Counting sort: no comparisons at all.  Count how many times each    */
/* value occurs, then write the values back in order.                  */
/* O(n + k) where k = max - min + 1.  Perfect when k is small.         */
/* ------------------------------------------------------------------ */
void sort_counting(int *a, size_t n, SortCtx *c)
{
    if (n < 2) return;
    int lo = a[0], hi = a[0];
    for (size_t i = 1; i < n; i++) {
        if (a[i] < lo) lo = a[i];
        if (a[i] > hi) hi = a[i];
    }
    size_t range = (size_t)((long long)hi - lo + 1);
    size_t *count = xcalloc(range, sizeof *count);

    for (size_t i = 0; i < n; i++)
        count[a[i] - lo]++;                     /* tally */

    size_t k = 0;
    for (size_t v = 0; v < range; v++)          /* write back in order */
        for (size_t times = count[v]; times > 0; times--)
            put(c, a, k++, (int)((long long)v + lo));
    free(count);
}

/* ------------------------------------------------------------------ */
/* Radix sort (LSD, base 256): stable-sort by the lowest byte, then    */
/* the next byte, and so on.  Each pass is a counting sort on one      */
/* byte.  4 passes for 32-bit ints: O(4n), no comparisons.             */
/* Passes whose byte is zero for every element are skipped.            */
/* ------------------------------------------------------------------ */
static inline unsigned radix_digit(int v, int shift)
{
    /* flip the sign bit so negative numbers sort before positive ones */
    return ((unsigned)v ^ 0x80000000u) >> shift & 0xFFu;
}

void sort_radix(int *a, size_t n, SortCtx *c)
{
    if (n < 2) return;
    int *buf = xmalloc(n * sizeof *buf);

    for (int shift = 0; shift < 32; shift += 8) {
        size_t count[257] = {0};
        for (size_t i = 0; i < n; i++)
            count[radix_digit(a[i], shift) + 1]++;

        if (count[radix_digit(a[0], shift) + 1] == n)
            continue;                           /* every element shares this byte */

        for (int d = 0; d < 256; d++)           /* prefix sums = start positions */
            count[d + 1] += count[d];
        for (size_t i = 0; i < n; i++)          /* stable distribution */
            buf[count[radix_digit(a[i], shift)]++] = a[i];
        for (size_t i = 0; i < n; i++)          /* copy back (visible pass) */
            put(c, a, i, buf[i]);
    }
    free(buf);
}

/* ------------------------------------------------------------------ */

const SortAlgo SORT_ALGOS[SORT_ID_COUNT] = {
    { "Bubble sort", "sort_bubble", sort_bubble, "O(n)", "O(n^2)", "O(n^2)", "O(1)", 1,
      "Swaps neighbours until nothing moves. Only for tiny or almost-sorted data; mostly a teaching tool." },
    { "Selection sort", "sort_selection", sort_selection, "O(n^2)", "O(n^2)", "O(n^2)", "O(1)", 0,
      "Always n^2/2 comparisons, but only n swaps: useful when writes are very expensive." },
    { "Insertion sort", "sort_insertion", sort_insertion, "O(n)", "O(n^2)", "O(n^2)", "O(1)", 1,
      "Excellent for small (n < ~32) or nearly-sorted arrays; real libraries use it inside merge/quick sort." },
    { "Shell sort", "sort_shell", sort_shell, "O(n log n)", "~O(n^1.25)", "O(n^1.5)", "O(1)", 0,
      "Insertion sort with shrinking gaps. Small code, no recursion, decent speed; popular in embedded code." },
    { "Merge sort", "sort_merge", sort_merge, "O(n log n)", "O(n log n)", "O(n log n)", "O(n)", 1,
      "Predictable and stable. Needs O(n) extra memory. Great for linked lists and external (on-disk) sorting." },
    { "Quicksort (naive pivot)", "sort_quick_naive", sort_quick_naive, "O(n log n)", "O(n log n)", "O(n^2)", "O(log n)", 0,
      "Last element as pivot: sorted, reversed or few-unique input triggers the O(n^2) worst case." },
    { "Quicksort (median-of-3)", "sort_quick_median3", sort_quick_median3, "O(n log n)", "O(n log n)", "O(n^2)", "O(log n)", 0,
      "Smarter pivot fixes sorted input; still struggles with many duplicates (3-way partitioning fixes that)." },
    { "Heap sort", "sort_heap", sort_heap, "O(n log n)", "O(n log n)", "O(n log n)", "O(1)", 0,
      "Guaranteed n log n with no extra memory, but cache-unfriendly jumps make it slower than quicksort." },
    { "Counting sort", "sort_counting", sort_counting, "O(n+k)", "O(n+k)", "O(n+k)", "O(k)", 1,
      "No comparisons. k = value range. Unbeatable for small ranges (ages, grades); useless for huge ranges." },
    { "Radix sort (LSD)", "sort_radix", sort_radix, "O(d*n)", "O(d*n)", "O(d*n)", "O(n)", 1,
      "Sorts byte by byte (d = 4 passes for 32-bit ints). Very fast for large arrays of integers or fixed-size keys." },
};
