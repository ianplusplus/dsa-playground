#ifndef DEQUE_H
#define DEQUE_H

#include <stddef.h>

typedef struct {
    int    *data;
    size_t  head;      /* slot of the front element                   */
    size_t  size;      /* number of elements                          */
    size_t  capacity;  /* slots allocated (always a power of two)     */
} Deque;

void dq_init(Deque *d);
void dq_free(Deque *d);
void dq_push_back(Deque *d, int value);
void dq_push_front(Deque *d, int value);
int  dq_pop_front(Deque *d, int *out);   /* 0 if empty */
int  dq_pop_back(Deque *d, int *out);    /* 0 if empty */

/* i-th element counted from the front: O(1) */
static inline int dq_get(const Deque *d, size_t i)
{
    return d->data[(d->head + i) & (d->capacity - 1)];
}

#endif
