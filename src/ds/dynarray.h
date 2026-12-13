#ifndef DYNARRAY_H
#define DYNARRAY_H

#include <stddef.h>

typedef struct {
    int    *data;
    size_t  size;        /* elements in use               */
    size_t  capacity;    /* elements allocated            */
    size_t  grow_count;  /* how many times we reallocated */
} DynArray;

void da_init(DynArray *a);
void da_free(DynArray *a);
void da_push_back(DynArray *a, int value);
int  da_pop_back(DynArray *a, int *out);              /* 0 if empty        */
int  da_insert(DynArray *a, size_t index, int value); /* 0 if index > size */
int  da_remove(DynArray *a, size_t index, int *out);  /* 0 if out of range */
long da_find(const DynArray *a, int value);           /* index or -1       */

/* O(1) indexed access: the whole point of an array. */
static inline int  da_get(const DynArray *a, size_t i)        { return a->data[i]; }
static inline void da_set(DynArray *a, size_t i, int value)   { a->data[i] = value; }

#endif
