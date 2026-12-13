/*
 * search.c - Three ways to find a value in an array
 *
 *   LINEAR SEARCH         look at every element in turn      O(n)
 *                         works on ANY array, sorted or not
 *
 *   BINARY SEARCH         array must be sorted.  Look at the middle;
 *                         discard the half that cannot contain the key.
 *                         1,000,000 elements -> at most 20 probes.  O(log n)
 *
 *   INTERPOLATION SEARCH  array must be sorted.  Instead of the middle,
 *                         GUESS where the key should be, like opening a
 *                         phone book near "S" for "Smith":
 *                             pos = lo + (key - a[lo]) * (hi - lo) / (a[hi] - a[lo])
 *                         Uniformly spread data: O(log log n), astonishingly
 *                         few probes.  Skewed data (e.g. exponential): the
 *                         guesses are terrible and it degrades to O(n).
 */
#include "algo/search.h"

#define PROBE(lo, p, hi) do { count++; if (fn) fn((lo), (p), (hi), user); } while (0)

long search_linear(const int *a, size_t n, int key, size_t *probes, ProbeFn fn, void *user)
{
    size_t count = 0;
    long result = -1;
    for (size_t i = 0; i < n; i++) {
        PROBE(i, i, n - 1);
        if (a[i] == key) { result = (long)i; break; }
    }
    if (probes) *probes = count;
    return result;
}

long search_binary(const int *a, size_t n, int key, size_t *probes, ProbeFn fn, void *user)
{
    size_t count = 0;
    long result = -1;
    size_t lo = 0, hi = n;                     /* search window is [lo, hi) */
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;       /* not (lo+hi)/2: may overflow */
        PROBE(lo, mid, hi - 1);
        if (a[mid] == key) { result = (long)mid; break; }
        if (a[mid] < key) lo = mid + 1;        /* key must be to the right */
        else              hi = mid;            /* key must be to the left  */
    }
    if (probes) *probes = count;
    return result;
}

long search_interpolation(const int *a, size_t n, int key, size_t *probes, ProbeFn fn, void *user)
{
    size_t count = 0;
    long result = -1;
    if (n == 0) { if (probes) *probes = 0; return -1; }

    size_t lo = 0, hi = n - 1;
    while (lo <= hi && key >= a[lo] && key <= a[hi]) {
        size_t pos;
        if (a[hi] == a[lo]) {
            pos = lo;
        } else {
            /* estimate position assuming values grow linearly from lo to hi */
            double fraction = ((double)key - a[lo]) / ((double)a[hi] - a[lo]);
            pos = lo + (size_t)(fraction * (double)(hi - lo));
        }
        PROBE(lo, pos, hi);
        if (a[pos] == key) { result = (long)pos; break; }
        if (a[pos] < key) {
            lo = pos + 1;
        } else {
            if (pos == 0) break;
            hi = pos - 1;
        }
    }
    if (probes) *probes = count;
    return result;
}
