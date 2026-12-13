#ifndef SORTED_ARRAY_H
#define SORTED_ARRAY_H

#include <stddef.h>

typedef struct {
    int    *data;      /* always kept in ascending order (duplicates allowed) */
    size_t  size;
    size_t  capacity;
} SortedArray;

void   sa_init(SortedArray *s);
void   sa_free(SortedArray *s);
size_t sa_lower_bound(const SortedArray *s, int key); /* first index with data[i] >= key */
void   sa_insert(SortedArray *s, int key);
int    sa_contains(const SortedArray *s, int key);
int    sa_remove(SortedArray *s, int key);            /* removes one copy */
int    sa_remove_at(SortedArray *s, size_t index, int *out);

#endif
