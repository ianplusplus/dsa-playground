/*
 * sorted_array.c - An array kept in sorted order
 *
 * IDEA
 *   The humblest "search structure": keep the array sorted, find things
 *   with binary search, and shift elements to make room on insert.
 *
 * COST
 *   find (binary search) .... O(log n)  and very cache friendly
 *   insert / remove ......... O(n)      shifting, but via fast memmove
 *   min / max / k-th ........ O(1)
 *   build from n items ...... O(n log n) by sorting once
 *
 * WHEN IT BEATS FANCY TREES
 *   Read-heavy data that rarely changes (lookup tables, dictionaries
 *   loaded at startup): build once, then binary search forever.  It uses
 *   no pointers at all, so it is the most compact ordered structure.
 *
 * WHEN IT LOSES
 *   Lots of inserts in random positions: each one moves ~n/2 elements,
 *   so n inserts cost O(n^2).
 */
#include "ds/sorted_array.h"
#include "common/util.h"

#include <string.h>

void sa_init(SortedArray *s)
{
    s->data = NULL;
    s->size = s->capacity = 0;
}

void sa_free(SortedArray *s)
{
    free(s->data);
    sa_init(s);
}

/* Binary search for the first position whose value is >= key.
 * The answer always lies in [lo, hi]; each step halves that range. */
size_t sa_lower_bound(const SortedArray *s, int key)
{
    size_t lo = 0, hi = s->size;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;    /* avoids (lo+hi) overflow */
        if (s->data[mid] < key) lo = mid + 1;
        else                    hi = mid;
    }
    return lo;
}

void sa_insert(SortedArray *s, int key)
{
    if (s->size == s->capacity) {
        s->capacity = s->capacity ? s->capacity * 2 : 8;
        s->data = xrealloc(s->data, s->capacity * sizeof s->data[0]);
    }
    size_t pos = sa_lower_bound(s, key);          /* O(log n) to find spot */
    memmove(&s->data[pos + 1], &s->data[pos],     /* O(n) to make room     */
            (s->size - pos) * sizeof s->data[0]);
    s->data[pos] = key;
    s->size++;
}

int sa_contains(const SortedArray *s, int key)
{
    size_t pos = sa_lower_bound(s, key);
    return pos < s->size && s->data[pos] == key;
}

int sa_remove_at(SortedArray *s, size_t index, int *out)
{
    if (index >= s->size) return 0;
    if (out) *out = s->data[index];
    memmove(&s->data[index], &s->data[index + 1],
            (s->size - index - 1) * sizeof s->data[0]);
    s->size--;
    return 1;
}

int sa_remove(SortedArray *s, int key)
{
    size_t pos = sa_lower_bound(s, key);
    if (pos >= s->size || s->data[pos] != key) return 0;
    return sa_remove_at(s, pos, NULL);
}
