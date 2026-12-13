/*
 * hash_table.c - Hash table with separate chaining (int -> int map)
 *
 * IDEA
 *   Turn the key into a number (its "hash"), use that number to pick a
 *   bucket, and keep only that bucket's few entries to search through.
 *
 *     key 42 --hash--> 0x9c1e2a31 --& (8-1)--> bucket 1
 *
 *     bucket 0: (empty)
 *     bucket 1: (42:a) -> (17:b)        <- a "chain" of colliding keys
 *     bucket 2: (8:c)
 *     ...
 *
 *   If the hash spreads keys evenly and we keep (size / buckets) -- the
 *   LOAD FACTOR -- below a constant (0.75 here), every chain stays short,
 *   so put/get/remove take O(1) on average.  When the load factor gets too
 *   high we double the bucket array and re-insert everything ("rehash").
 *
 * COST
 *   put / get / remove ...... O(1) average, O(n) worst case (all collide)
 *   iterate in key order .... not supported: keys are scattered on purpose
 *   min / max / range query . O(n)
 *
 * THE HASH FUNCTION MATTERS
 *   A bad hash puts many keys in the same bucket and the table degrades
 *   into a linked list.  Try the "weak hash" toggle in the demo: it uses
 *   the key itself, so keys that are multiples of 8 all land in bucket 0.
 *
 * ALTERNATIVE DESIGN
 *   "Open addressing" stores entries directly in the array and probes the
 *   next slot on a collision.  It avoids per-entry malloc and is usually
 *   faster, but deletion is trickier.  Chaining is easier to read.
 */
#include "ds/hash_table.h"
#include "common/util.h"

/* A good integer mixer (from "hash-prospector"): every input bit affects
 * every output bit, so nearby keys land in unrelated buckets. */
static uint32_t mix32(uint32_t x)
{
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}

uint32_t ht_hash(const HashTable *t, int key)
{
    return t->weak_hash ? (uint32_t)key : mix32((uint32_t)key);
}

size_t ht_bucket_index(const HashTable *t, int key)
{
    /* bucket_count is a power of two, so "& (count-1)" == "% count" */
    return ht_hash(t, key) & (t->bucket_count - 1);
}

void ht_init(HashTable *t, size_t initial_buckets)
{
    size_t count = 1;
    while (count < initial_buckets) count <<= 1;   /* round up to 2^k */
    t->buckets = xcalloc(count, sizeof t->buckets[0]);
    t->bucket_count = count;
    t->size = 0;
    t->resize_count = 0;
    t->weak_hash = 0;
}

void ht_free(HashTable *t)
{
    for (size_t b = 0; b < t->bucket_count; b++) {
        HashEntry *e = t->buckets[b];
        while (e) {
            HashEntry *next = e->next;
            free(e);
            e = next;
        }
    }
    free(t->buckets);
    t->buckets = NULL;
    t->bucket_count = t->size = 0;
}

/* Move every entry into a new bucket array of `new_count` buckets.
 * Entries are re-linked, not copied, so no allocation per entry. */
static void ht_rehash(HashTable *t, size_t new_count)
{
    HashEntry **old = t->buckets;
    size_t old_count = t->bucket_count;

    t->buckets = xcalloc(new_count, sizeof t->buckets[0]);
    t->bucket_count = new_count;

    for (size_t b = 0; b < old_count; b++) {
        HashEntry *e = old[b];
        while (e) {
            HashEntry *next = e->next;
            size_t idx = ht_bucket_index(t, e->key);
            e->next = t->buckets[idx];       /* push onto new chain */
            t->buckets[idx] = e;
            e = next;
        }
    }
    free(old);
}

int ht_put(HashTable *t, int key, int value)
{
    size_t idx = ht_bucket_index(t, key);

    for (HashEntry *e = t->buckets[idx]; e; e = e->next) {
        if (e->key == key) {          /* key exists: overwrite value */
            e->value = value;
            return 0;
        }
    }

    HashEntry *e = xmalloc(sizeof *e);   /* new key: prepend to chain */
    e->key = key;
    e->value = value;
    e->next = t->buckets[idx];
    t->buckets[idx] = e;
    t->size++;

    /* Keep load factor <= 0.75  (size/buckets > 3/4  <=>  4*size > 3*buckets) */
    if (4 * t->size > 3 * t->bucket_count) {
        ht_rehash(t, t->bucket_count * 2);
        t->resize_count++;
    }
    return 1;
}

int ht_get(const HashTable *t, int key, int *value_out)
{
    for (HashEntry *e = t->buckets[ht_bucket_index(t, key)]; e; e = e->next) {
        if (e->key == key) {
            if (value_out) *value_out = e->value;
            return 1;
        }
    }
    return 0;
}

int ht_remove(HashTable *t, int key)
{
    /* `link` points at the pointer that leads to the current entry, so we
     * can unlink without special-casing the first entry of the chain. */
    HashEntry **link = &t->buckets[ht_bucket_index(t, key)];
    while (*link) {
        HashEntry *e = *link;
        if (e->key == key) {
            *link = e->next;
            free(e);
            t->size--;
            return 1;
        }
        link = &e->next;
    }
    return 0;
}

void ht_set_weak_hash(HashTable *t, int weak)
{
    t->weak_hash = weak;
    ht_rehash(t, t->bucket_count);  /* same size, new positions */
}
