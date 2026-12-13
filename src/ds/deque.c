/*
 * deque.c - Double-ended queue on a ring buffer (circular array)
 *
 * IDEA
 *   A queue removes from the front.  Doing that on a plain array means
 *   shifting every element left: O(n).  A ring buffer instead lets the
 *   front MOVE: we keep a `head` index and treat the array as circular,
 *   so the slot after the last one is slot 0 again.
 *
 *     slots:  [ 5 | 6 |   |   |   | 1 | 2 | 3 | 4 ]
 *                   ^tail          ^head
 *     logical order (front to back): 1 2 3 4 5 6
 *
 *   Position of the i-th element = (head + i) mod capacity.
 *   Capacity is kept a power of two so "mod" becomes a cheap bit-mask:
 *   x mod 8 == x & 7.
 *
 * COST
 *   push/pop at EITHER end ... O(1) amortized
 *   get(i) ................... O(1)
 *   insert in the middle ..... O(n)
 *
 * USE IT FOR
 *   FIFO queues (BFS, task queues, buffering), sliding windows, undo/redo
 *   with a size limit.  It has the cache-friendliness of an array and the
 *   cheap front operations of a linked list.
 */
#include "ds/deque.h"
#include "common/util.h"

#define MASK(d) ((d)->capacity - 1)

void dq_init(Deque *d)
{
    d->data = NULL;
    d->head = d->size = d->capacity = 0;
}

void dq_free(Deque *d)
{
    free(d->data);
    dq_init(d);
}

/* Allocate double the space and copy elements in logical order, so the
 * new buffer starts "unwrapped" with head = 0. */
static void dq_grow(Deque *d)
{
    size_t new_capacity = d->capacity ? d->capacity * 2 : 8;
    int *fresh = xmalloc(new_capacity * sizeof *fresh);
    for (size_t i = 0; i < d->size; i++)
        fresh[i] = dq_get(d, i);
    free(d->data);
    d->data = fresh;
    d->head = 0;
    d->capacity = new_capacity;
}

void dq_push_back(Deque *d, int value)
{
    if (d->size == d->capacity) dq_grow(d);
    d->data[(d->head + d->size) & MASK(d)] = value;
    d->size++;
}

void dq_push_front(Deque *d, int value)
{
    if (d->size == d->capacity) dq_grow(d);
    d->head = (d->head + d->capacity - 1) & MASK(d);  /* step back, wrapping */
    d->data[d->head] = value;
    d->size++;
}

int dq_pop_front(Deque *d, int *out)
{
    if (d->size == 0) return 0;
    if (out) *out = d->data[d->head];
    d->head = (d->head + 1) & MASK(d);                /* step forward, wrapping */
    d->size--;
    return 1;
}

int dq_pop_back(Deque *d, int *out)
{
    if (d->size == 0) return 0;
    d->size--;
    if (out) *out = d->data[(d->head + d->size) & MASK(d)];
    return 1;
}
