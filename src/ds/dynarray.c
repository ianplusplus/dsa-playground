/*
 * dynarray.c - Dynamic array (a.k.a. vector, ArrayList, resizable array)
 *
 * IDEA
 *   Keep all elements side by side in ONE block of memory.  When the block
 *   is full, allocate a block twice as large and copy everything over.
 *
 *     index:    0   1   2   3   4   5   6   7
 *     data:   [ 7 | 3 | 9 | 4 | 1 |   |   |   ]
 *              <---- size = 5 ---->
 *              <-------- capacity = 8 -------->
 *
 *   Because capacity DOUBLES, the expensive copies get rarer and rarer:
 *   pushing n items costs about 2n element copies in total, so a push is
 *   O(1) "amortized" (on average), even though one push is occasionally O(n).
 *
 * COST
 *   get / set by index ......... O(1)   address = base + i * sizeof(int)
 *   push_back / pop_back ....... O(1)   amortized
 *   insert / remove at index i . O(n)   everything after i must shift
 *   find a value ............... O(n)   must look at each element
 *
 * WHY IT IS FAST IN PRACTICE
 *   Contiguous memory is what CPU caches love: reading a[0] also pulls
 *   a[1]..a[15] into the cache, and the hardware prefetcher streams the
 *   rest.  See the "pointer chasing" benchmark for how much this matters.
 */
#include "ds/dynarray.h"
#include "common/util.h"

#include <string.h>

void da_init(DynArray *a)
{
    a->data = NULL;
    a->size = 0;
    a->capacity = 0;
    a->grow_count = 0;
}

void da_free(DynArray *a)
{
    free(a->data);
    da_init(a);
}

/* Double the capacity (start at 4).  This is the only place memory grows. */
static void da_grow(DynArray *a)
{
    size_t new_capacity = a->capacity ? a->capacity * 2 : 4;
    a->data = xrealloc(a->data, new_capacity * sizeof a->data[0]);
    a->capacity = new_capacity;
    a->grow_count++;
}

void da_push_back(DynArray *a, int value)
{
    if (a->size == a->capacity)
        da_grow(a);
    a->data[a->size++] = value;
}

int da_pop_back(DynArray *a, int *out)
{
    if (a->size == 0)
        return 0;
    a->size--;
    if (out) *out = a->data[a->size];
    return 1;
}

int da_insert(DynArray *a, size_t index, int value)
{
    if (index > a->size)
        return 0;
    if (a->size == a->capacity)
        da_grow(a);

    /* Shift a[index..size) one slot to the right to open a gap.
     * memmove (not memcpy) because source and destination overlap. */
    memmove(&a->data[index + 1], &a->data[index],
            (a->size - index) * sizeof a->data[0]);
    a->data[index] = value;
    a->size++;
    return 1;
}

int da_remove(DynArray *a, size_t index, int *out)
{
    if (index >= a->size)
        return 0;
    if (out) *out = a->data[index];

    /* Shift everything after index one slot to the left to close the gap. */
    memmove(&a->data[index], &a->data[index + 1],
            (a->size - index - 1) * sizeof a->data[0]);
    a->size--;
    return 1;
}

long da_find(const DynArray *a, int value)
{
    for (size_t i = 0; i < a->size; i++)
        if (a->data[i] == value)
            return (long)i;
    return -1;
}
