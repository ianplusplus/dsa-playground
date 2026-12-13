/*
 * demo_hash_table.c - Interactive view of ds/hash_table.c
 */
#include "viz/demos.h"
#include "viz/draw.h"
#include "ds/hash_table.h"
#include "common/rng.h"

#include <stdio.h>
#include <string.h>

static const OpCost OPS[] = {
    { "put / get / remove",     "O(1) average, O(n) worst" },
    { "resize (rehash)",        "O(n), but rare: amortized O(1)" },
    { "iterate in key order",   "not possible without sorting: O(n log n)" },
    { "min / max / range",      "O(n)" },
};

static const InfoCard CARD = {
    "Hash table (separate chaining)", "src/ds/hash_table.c",
    "A hash function turns each key into a number that picks a bucket. Each bucket holds "
    "a short chain of the keys that landed there. Keeping the load factor (keys / buckets) "
    "below 0.75 keeps chains short, so lookups are O(1) on average.",
    OPS, sizeof OPS / sizeof OPS[0],
    "You need fast 'is X present?' / 'value for key X' and do not care about order: caches, "
    "symbol tables, counting, deduplication, joins.",
    "You need sorted iteration, nearest/range/prefix queries, guaranteed worst-case time, "
    "or the keys are adversarial and could all collide."
};

static void draw_table(const HashTable *t, long hot_bucket, int hot_key)
{
    size_t longest = 0, empty = 0;
    for (size_t b = 0; b < t->bucket_count; b++) {
        size_t len = 0;
        for (HashEntry *e = t->buckets[b]; e; e = e->next) len++;
        if (len > longest) longest = len;
        if (len == 0) empty++;
    }
    printf("  keys = %s%zu%s   buckets = %s%zu%s   load factor = %s%.2f%s   longest chain = %s%zu%s"
           "   empty buckets = %zu   resizes = %zu   hash = %s%s%s\n\n",
           C_BOLD, t->size, C_RESET, C_BOLD, t->bucket_count, C_RESET,
           C_BOLD, (double)t->size / (double)t->bucket_count, C_RESET,
           longest > 4 ? C_RED : C_BOLD, longest, C_RESET, empty, t->resize_count,
           t->weak_hash ? C_RED : C_GREEN, t->weak_hash ? "WEAK (key itself)" : "good (mixing)", C_RESET);

    size_t limit = t->bucket_count <= 64 ? t->bucket_count : 64;
    for (size_t b = 0; b < limit; b++) {
        int hot = (long)b == hot_bucket;
        printf("  %s%sbucket %3zu%s %s%s%s", hot ? C_YELLOW : C_GRAY, hot ? C_BOLD : "", b,
               C_RESET, C_GRAY, ui_glyph(G_V), C_RESET);
        size_t shown = 0;
        for (HashEntry *e = t->buckets[b]; e; e = e->next) {
            if (shown == 10) { printf(" %s... more%s", C_GRAY, C_RESET); break; }
            int is_hot = hot && e->key == hot_key;
            printf(" %s%s(%d:%d)%s", is_hot ? C_GREEN : "", is_hot ? C_BOLD : "",
                   e->key, e->value, C_RESET);
            if (e->next && shown < 9) printf("%s->%s", C_GRAY, C_RESET);
            shown++;
        }
        printf("\n");
    }
    if (limit < t->bucket_count)
        printf("  %s... %zu more buckets not shown%s\n", C_GRAY, t->bucket_count - limit, C_RESET);
}

void demo_hash_table(void)
{
    HashTable t;
    ht_init(&t, 8);
    for (int i = 0; i < 5; i++) ht_put(&t, rng_range(1, 200), i);

    char status[512] = "Try 'put 42 7' to see the hash math. Then 'weak' + 'mult 8' to see "
                       "what a bad hash function does to the chains.";
    long hot_bucket = -1;
    int hot_key = 0, next_value = 100;
    Cmd cmd;

    for (;;) {
        ui_clear();
        ui_title("Hash table", "hash -> bucket -> short chain   (src/ds/hash_table.c)");
        draw_table(&t, hot_bucket, hot_key);
        hot_bucket = -1;

        demo_prompt(&cmd, status,
                    "put <k> [v] | get <k> | del <k> | rand <n> | mult <m> (add multiples of m) | "
                    "weak (toggle bad hash) | clear");
        int k, v;
        if (cmd_is(&cmd, "q")) break;
        else if (cmd_is(&cmd, "?")) demo_show_card(&CARD);
        else if (cmd_is(&cmd, "put") && cmd_int(&cmd, 1, &k)) {
            if (!cmd_int(&cmd, 2, &v)) v = next_value++;
            size_t buckets_before = t.bucket_count;
            uint32_t h = ht_hash(&t, k);
            size_t idx_before = h & (buckets_before - 1);
            int added = ht_put(&t, k, v);
            hot_bucket = (long)ht_bucket_index(&t, k);
            hot_key = k;
            if (t.bucket_count != buckets_before)
                snprintf(status, sizeof status, "hash(%d) = 0x%08x -> bucket %zu. That pushed the "
                         "load factor over 0.75, so the table doubled to %zu buckets and every key "
                         "was re-hashed (%d now lives in bucket %ld).",
                         k, h, idx_before, t.bucket_count, k, hot_bucket);
            else
                snprintf(status, sizeof status, "hash(%d) = 0x%08x;  0x%08x & (%zu-1) = bucket %ld. "
                         "%s", k, h, h, t.bucket_count, hot_bucket,
                         added ? "Prepended to that bucket's chain." : "Key existed: value overwritten.");
        } else if (cmd_is(&cmd, "get") && cmd_int(&cmd, 1, &k)) {
            hot_bucket = (long)ht_bucket_index(&t, k);
            hot_key = k;
            size_t steps = 0;
            for (HashEntry *e = t.buckets[hot_bucket]; e; e = e->next) { steps++; if (e->key == k) break; }
            if (ht_get(&t, k, &v))
                snprintf(status, sizeof status, "Jumped straight to bucket %ld, then compared %zu "
                         "key(s) in its chain. Found %d -> %d.", hot_bucket, steps, k, v);
            else
                snprintf(status, sizeof status, "Bucket %ld checked (%zu key(s)); %d is not present.",
                         hot_bucket, steps, k);
        } else if (cmd_is(&cmd, "del") && cmd_int(&cmd, 1, &k)) {
            hot_bucket = (long)ht_bucket_index(&t, k);
            snprintf(status, sizeof status, ht_remove(&t, k) ? "Unlinked %d from bucket %ld's chain."
                     : "%d not present (looked only in bucket %ld).", k, hot_bucket);
        } else if (cmd_is(&cmd, "rand") && cmd_int(&cmd, 1, &k) && k > 0 && k <= 500) {
            for (int i = 0; i < k; i++) ht_put(&t, rng_range(1, 9999), next_value++);
            snprintf(status, sizeof status, "Inserted %d random keys. With a good hash the chains stay "
                     "short and roughly even.", k);
        } else if (cmd_is(&cmd, "mult") && cmd_int(&cmd, 1, &k) && k > 0 && k <= 10000) {
            for (int i = 1; i <= 12; i++) ht_put(&t, i * k, next_value++);
            snprintf(status, sizeof status, "Inserted 12 multiples of %d. %s", k, t.weak_hash
                     ? "With the WEAK hash, bucket = key & (buckets-1): multiples of a power of two "
                       "share low bits, so they pile into a few buckets. Lookups there become O(n)."
                     : "The mixing hash scatters them evenly. Now try 'weak' and compare.");
        } else if (cmd_is(&cmd, "weak")) {
            ht_set_weak_hash(&t, !t.weak_hash);
            snprintf(status, sizeof status, t.weak_hash
                     ? "Switched to the weak hash h(k) = k and re-hashed. Try 'mult 8' or 'mult 16'."
                     : "Switched back to the mixing hash and re-hashed everything.");
        } else if (cmd_is(&cmd, "clear")) {
            int weak = t.weak_hash;
            ht_free(&t);
            ht_init(&t, 8);
            t.weak_hash = weak;
            snprintf(status, sizeof status, "Cleared (8 buckets).");
        } else {
            snprintf(status, sizeof status, "Unknown command or missing number.");
        }
    }
    ht_free(&t);
}
