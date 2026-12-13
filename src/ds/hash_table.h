#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <stddef.h>
#include <stdint.h>

typedef struct HashEntry {
    int               key;
    int               value;
    struct HashEntry *next;     /* next entry in the same bucket (chain) */
} HashEntry;

typedef struct {
    HashEntry **buckets;        /* array of chain heads                  */
    size_t      bucket_count;   /* always a power of two                 */
    size_t      size;           /* number of key/value pairs             */
    size_t      resize_count;
    int         weak_hash;      /* 1 = use the key itself as its hash    */
} HashTable;

void     ht_init(HashTable *t, size_t initial_buckets);
void     ht_free(HashTable *t);
int      ht_put(HashTable *t, int key, int value);   /* 1 = new key added  */
int      ht_get(const HashTable *t, int key, int *value_out); /* 1 = found */
int      ht_remove(HashTable *t, int key);           /* 1 = removed        */

/* Exposed so the visualizer can show the math. */
uint32_t ht_hash(const HashTable *t, int key);
size_t   ht_bucket_index(const HashTable *t, int key);
void     ht_set_weak_hash(HashTable *t, int weak);   /* rehashes everything */

#endif
