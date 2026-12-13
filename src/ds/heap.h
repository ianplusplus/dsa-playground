#ifndef HEAP_H
#define HEAP_H

#include <stddef.h>

/* Each item has a priority `key` (smaller = more urgent) and a payload
 * `value` (e.g. a graph node id).  Plain priority queues can ignore value. */
typedef struct { int key; int value; } HeapItem;

typedef struct MinHeap {
    HeapItem *items;
    size_t    size;
    size_t    capacity;

    /* Optional hook for the visualizer: called after every swap.
     * Leave NULL in normal use. */
    void (*on_swap)(const struct MinHeap *h, size_t i, size_t j, void *user);
    void  *hook_user;
} MinHeap;

void heap_init(MinHeap *h);
void heap_free(MinHeap *h);
void heap_push(MinHeap *h, int key, int value);
int  heap_pop(MinHeap *h, int *key_out, int *value_out);   /* 0 if empty */
int  heap_peek(const MinHeap *h, int *key_out);            /* 0 if empty */
void heap_build(MinHeap *h, const int *keys, size_t n);    /* O(n)       */

#endif
