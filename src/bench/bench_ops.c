/*
 * bench_ops.c - Every timed contender, grouped by the operation they
 * compete on.  Each function follows the same recipe:
 *
 *     1. build what is needed           (NOT timed)
 *     2. t0 = timer_now()
 *     3. do the operation under test    (timed)
 *     4. elapsed = timer_now() - t0
 *     5. fold a result into g_bench_sink so the optimizer cannot delete
 *        the work, clean up, and return elapsed
 *
 * To add your own contender: write a function with this shape and add a
 * line to the BENCH_OPS table at the bottom.
 */
#include "bench/bench.h"
#include "algo/select.h"
#include "algo/sort.h"
#include "algo/weighted_median.h"
#include "common/timer.h"
#include "common/util.h"
#include "ds/avl.h"
#include "ds/bst.h"
#include "ds/deque.h"
#include "ds/dynarray.h"
#include "ds/hash_table.h"
#include "ds/heap.h"
#include "ds/linked_list.h"
#include "ds/sorted_array.h"
#include "ds/trie.h"
#include "ds/union_find.h"

#include <stdio.h>
#include <string.h>

volatile long long g_bench_sink;

static int cmp_int(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

/* ===================================================================== */
/* 1. LOOK UP KEYS                                                        */
/* ===================================================================== */

static double lookup_hash(const BenchInput *in, int arg)
{
    (void)arg;
    HashTable t;
    ht_init(&t, 16);
    for (size_t i = 0; i < in->n; i++) ht_put(&t, in->keys[i], (int)i);

    long long hits = 0;
    int v;
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) hits += ht_get(&t, in->queries[i], &v);
    double elapsed = timer_now() - t0;

    g_bench_sink += hits;
    ht_free(&t);
    return elapsed;
}

static double lookup_avl(const BenchInput *in, int arg)
{
    (void)arg;
    AvlTree t;
    avl_init(&t);
    for (size_t i = 0; i < in->n; i++) avl_insert(&t, in->keys[i]);

    long long hits = 0;
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) hits += avl_contains(&t, in->queries[i]);
    double elapsed = timer_now() - t0;

    g_bench_sink += hits;
    avl_free(&t);
    return elapsed;
}

static double lookup_bst(const BenchInput *in, int arg)
{
    (void)arg;
    Bst t;
    bst_init(&t);
    for (size_t i = 0; i < in->n; i++) bst_insert(&t, in->keys[i]);

    long long hits = 0;
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) hits += bst_contains(&t, in->queries[i]);
    double elapsed = timer_now() - t0;

    g_bench_sink += hits;
    bst_free(&t);
    return elapsed;
}

static double lookup_sorted_array(const BenchInput *in, int arg)
{
    (void)arg;
    SortedArray s;                      /* build by sorting once: O(n log n) */
    s.data = xmalloc(in->n * sizeof(int));
    memcpy(s.data, in->keys, in->n * sizeof(int));
    qsort(s.data, in->n, sizeof(int), cmp_int);
    s.size = s.capacity = in->n;

    long long hits = 0;
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) hits += sa_contains(&s, in->queries[i]);
    double elapsed = timer_now() - t0;

    g_bench_sink += hits;
    sa_free(&s);
    return elapsed;
}

static double lookup_linear(const BenchInput *in, int arg)
{
    (void)arg;
    long long hits = 0;
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) {
        int q = in->queries[i];
        for (size_t j = 0; j < in->n; j++)
            if (in->keys[j] == q) { hits++; break; }
    }
    double elapsed = timer_now() - t0;
    g_bench_sink += hits;
    return elapsed;
}

/* ===================================================================== */
/* 2. INSERT KEYS (build from empty)                                      */
/* ===================================================================== */

static double build_hash(const BenchInput *in, int arg)
{
    (void)arg;
    HashTable t;
    ht_init(&t, 16);
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) ht_put(&t, in->keys[i], (int)i);
    double elapsed = timer_now() - t0;
    g_bench_sink += (long long)t.size;
    ht_free(&t);
    return elapsed;
}

static double build_avl(const BenchInput *in, int arg)
{
    (void)arg;
    AvlTree t;
    avl_init(&t);
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) avl_insert(&t, in->keys[i]);
    double elapsed = timer_now() - t0;
    g_bench_sink += (long long)t.size;
    avl_free(&t);
    return elapsed;
}

static double build_bst(const BenchInput *in, int arg)
{
    (void)arg;
    Bst t;
    bst_init(&t);
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) bst_insert(&t, in->keys[i]);
    double elapsed = timer_now() - t0;
    g_bench_sink += (long long)t.size;
    bst_free(&t);
    return elapsed;
}

static double build_sorted_array(const BenchInput *in, int arg)
{
    (void)arg;
    SortedArray s;
    sa_init(&s);
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) sa_insert(&s, in->keys[i]);
    double elapsed = timer_now() - t0;
    g_bench_sink += (long long)s.size;
    sa_free(&s);
    return elapsed;
}

static double build_dynarray(const BenchInput *in, int arg)
{
    (void)arg;
    DynArray a;
    da_init(&a);
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) da_push_back(&a, in->keys[i]);
    double elapsed = timer_now() - t0;
    g_bench_sink += (long long)a.size;
    da_free(&a);
    return elapsed;
}

/* ===================================================================== */
/* 3. INSERT AT THE FRONT                                                 */
/* ===================================================================== */

static double front_dynarray(const BenchInput *in, int arg)
{
    (void)arg;
    DynArray a;
    da_init(&a);
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) da_insert(&a, 0, in->keys[i]);
    double elapsed = timer_now() - t0;
    g_bench_sink += a.data[0];
    da_free(&a);
    return elapsed;
}

static double front_list(const BenchInput *in, int arg)
{
    (void)arg;
    LinkedList l;
    ll_init(&l);
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) ll_push_front(&l, in->keys[i]);
    double elapsed = timer_now() - t0;
    g_bench_sink += l.head->value;
    ll_free(&l);
    return elapsed;
}

static double front_deque(const BenchInput *in, int arg)
{
    (void)arg;
    Deque d;
    dq_init(&d);
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) dq_push_front(&d, in->keys[i]);
    double elapsed = timer_now() - t0;
    g_bench_sink += dq_get(&d, 0);
    dq_free(&d);
    return elapsed;
}

/* ===================================================================== */
/* 4. FIFO QUEUE: n enqueues then n dequeues                              */
/* ===================================================================== */

static double queue_dynarray(const BenchInput *in, int arg)
{
    (void)arg;
    DynArray a;
    da_init(&a);
    long long sum = 0;
    int v;
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) da_push_back(&a, in->keys[i]);
    while (da_remove(&a, 0, &v)) sum += v;          /* shifts everything left */
    double elapsed = timer_now() - t0;
    g_bench_sink += sum;
    da_free(&a);
    return elapsed;
}

static double queue_list(const BenchInput *in, int arg)
{
    (void)arg;
    LinkedList l;
    ll_init(&l);
    long long sum = 0;
    int v;
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) ll_push_back(&l, in->keys[i]);
    while (ll_pop_front(&l, &v)) sum += v;
    double elapsed = timer_now() - t0;
    g_bench_sink += sum;
    return elapsed;
}

static double queue_deque(const BenchInput *in, int arg)
{
    (void)arg;
    Deque d;
    dq_init(&d);
    long long sum = 0;
    int v;
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) dq_push_back(&d, in->keys[i]);
    while (dq_pop_front(&d, &v)) sum += v;
    double elapsed = timer_now() - t0;
    g_bench_sink += sum;
    dq_free(&d);
    return elapsed;
}

/* ===================================================================== */
/* 5. ITERATE: 10 passes summing every element                            */
/* ===================================================================== */

#define PASSES 10

static double iter_dynarray(const BenchInput *in, int arg)
{
    (void)arg;
    DynArray a;
    da_init(&a);
    for (size_t i = 0; i < in->n; i++) da_push_back(&a, in->keys[i]);
    long long sum = 0;
    double t0 = timer_now();
    for (int p = 0; p < PASSES; p++)
        for (size_t i = 0; i < a.size; i++) sum += a.data[i];
    double elapsed = timer_now() - t0;
    g_bench_sink += sum;
    da_free(&a);
    return elapsed;
}

static double iter_deque(const BenchInput *in, int arg)
{
    (void)arg;
    Deque d;
    dq_init(&d);
    for (size_t i = 0; i < in->n; i++) dq_push_back(&d, in->keys[i]);
    long long sum = 0;
    double t0 = timer_now();
    for (int p = 0; p < PASSES; p++)
        for (size_t i = 0; i < d.size; i++) sum += dq_get(&d, i);
    double elapsed = timer_now() - t0;
    g_bench_sink += sum;
    dq_free(&d);
    return elapsed;
}

/* arg = 0: nodes linked in allocation order (neighbours are adjacent in
 *          memory, the friendliest possible case for a list)
 * arg = 1: nodes linked in shuffled order, like a list that has lived
 *          through many inserts/deletes; every step jumps somewhere new */
static double iter_list(const BenchInput *in, int arg)
{
    size_t n = in->n;
    if (n == 0) return 0;
    ListNode **nodes = xcalloc(n, sizeof *nodes);
    for (size_t i = 0; i < n; i++) {
        nodes[i] = xmalloc(sizeof(ListNode));
        nodes[i]->value = in->keys[i];
    }
    if (arg == 1) {                                 /* scatter: shuffle link order */
        for (size_t i = n; i > 1; i--) {
            size_t j = rng_next() % i;
            ListNode *t = nodes[i - 1]; nodes[i - 1] = nodes[j]; nodes[j] = t;
        }
    }
    LinkedList l = { nodes[0], nodes[n - 1], n };
    for (size_t i = 0; i + 1 < n; i++) nodes[i]->next = nodes[i + 1];
    nodes[n - 1]->next = NULL;
    free(nodes);

    long long sum = 0;
    double t0 = timer_now();
    for (int p = 0; p < PASSES; p++)
        for (const ListNode *x = l.head; x; x = x->next) sum += x->value;
    double elapsed = timer_now() - t0;
    g_bench_sink += sum;
    ll_free(&l);
    return elapsed;
}

/* ===================================================================== */
/* 6. RANDOM ACCESS BY INDEX                                              */
/* ===================================================================== */

static double index_dynarray(const BenchInput *in, int arg)
{
    (void)arg;
    DynArray a;
    da_init(&a);
    for (size_t i = 0; i < in->n; i++) da_push_back(&a, in->keys[i]);
    long long sum = 0;
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) sum += da_get(&a, (size_t)in->queries[i] % in->n);
    double elapsed = timer_now() - t0;
    g_bench_sink += sum;
    da_free(&a);
    return elapsed;
}

static double index_deque(const BenchInput *in, int arg)
{
    (void)arg;
    Deque d;
    dq_init(&d);
    for (size_t i = 0; i < in->n; i++) dq_push_back(&d, in->keys[i]);
    long long sum = 0;
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) sum += dq_get(&d, (size_t)in->queries[i] % in->n);
    double elapsed = timer_now() - t0;
    g_bench_sink += sum;
    dq_free(&d);
    return elapsed;
}

static double index_list(const BenchInput *in, int arg)
{
    (void)arg;
    LinkedList l;
    ll_init(&l);
    for (size_t i = 0; i < in->n; i++) ll_push_back(&l, in->keys[i]);
    long long sum = 0;
    int v;
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++)
        if (ll_get(&l, (size_t)in->queries[i] % in->n, &v)) sum += v;
    double elapsed = timer_now() - t0;
    g_bench_sink += sum;
    ll_free(&l);
    return elapsed;
}

/* ===================================================================== */
/* 7. PRIORITY QUEUE: n pushes then n pop-min                             */
/* ===================================================================== */

static double pq_heap(const BenchInput *in, int arg)
{
    (void)arg;
    MinHeap h;
    heap_init(&h);
    long long sum = 0;
    int k;
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) heap_push(&h, in->keys[i], 0);
    while (heap_pop(&h, &k, NULL)) sum += k;
    double elapsed = timer_now() - t0;
    g_bench_sink += sum;
    heap_free(&h);
    return elapsed;
}

static double pq_avl(const BenchInput *in, int arg)
{
    (void)arg;
    AvlTree t;
    avl_init(&t);
    long long sum = 0;
    int k;
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) avl_insert(&t, in->keys[i]);
    while (avl_min(&t, &k)) { sum += k; avl_remove(&t, k); }
    double elapsed = timer_now() - t0;
    g_bench_sink += sum;
    avl_free(&t);
    return elapsed;
}

static double pq_sorted_array(const BenchInput *in, int arg)
{
    (void)arg;
    SortedArray s;
    sa_init(&s);
    long long sum = 0;
    int k;
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) sa_insert(&s, in->keys[i]);
    while (sa_remove_at(&s, 0, &k)) sum += k;       /* min is at the front */
    double elapsed = timer_now() - t0;
    g_bench_sink += sum;
    sa_free(&s);
    return elapsed;
}

static double pq_unsorted_array(const BenchInput *in, int arg)
{
    (void)arg;
    DynArray a;
    da_init(&a);
    long long sum = 0;
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) da_push_back(&a, in->keys[i]);
    while (a.size) {                                /* scan for the min: O(n) */
        size_t m = 0;
        for (size_t i = 1; i < a.size; i++) if (a.data[i] < a.data[m]) m = i;
        sum += a.data[m];
        a.data[m] = a.data[a.size - 1];             /* swap-remove */
        a.size--;
    }
    double elapsed = timer_now() - t0;
    g_bench_sink += sum;
    da_free(&a);
    return elapsed;
}

/* ===================================================================== */
/* 8. SORT                                                                */
/* ===================================================================== */

static double sort_run(const BenchInput *in, int arg)
{
    int *a = xmalloc(in->n * sizeof *a);
    memcpy(a, in->keys, in->n * sizeof *a);
    double t0 = timer_now();
    if (arg < 0) qsort(a, in->n, sizeof *a, cmp_int);
    else SORT_ALGOS[arg].fn(a, in->n, NULL);
    double elapsed = timer_now() - t0;

    for (size_t i = 1; i < in->n; i++) {            /* sanity check, not timed */
        if (a[i - 1] > a[i]) {
            fprintf(stderr, "BUG: %s produced unsorted output\n",
                    arg < 0 ? "qsort" : SORT_ALGOS[arg].name);
            break;
        }
    }
    g_bench_sink += a[in->n / 2];
    free(a);
    return elapsed;
}

/* ===================================================================== */
/* 9. PREFIX SEARCH ON STRINGS                                            */
/* ===================================================================== */

#define WORD_LEN 12
static char (*g_words)[WORD_LEN];
static size_t g_words_n;

/* n random lowercase words of 4..9 letters, cached per n (not timed). */
static void make_words(size_t n)
{
    if (g_words && g_words_n == n) return;
    free(g_words);
    g_words = xmalloc(n * sizeof *g_words);
    g_words_n = n;
    uint64_t saved = rng_next();
    rng_seed(777 + n);
    for (size_t i = 0; i < n; i++) {
        int len = rng_range(4, 9);
        for (int k = 0; k < len; k++) g_words[i][k] = (char)('a' + rng_range(0, 25));
        g_words[i][len] = '\0';
    }
    rng_seed(saved);
}

/* query i asks about the first 3 letters of some existing word */
static const char *prefix_for(const BenchInput *in, size_t i, char out[4])
{
    const char *w = g_words[(size_t)in->queries[i] % in->n];
    out[0] = w[0]; out[1] = w[1]; out[2] = w[2]; out[3] = '\0';
    return out;
}

static double prefix_trie(const BenchInput *in, int arg)
{
    (void)arg;
    make_words(in->n);
    Trie t;
    trie_init(&t);
    for (size_t i = 0; i < in->n; i++) trie_insert(&t, g_words[i]);

    long long total = 0;
    char p[4];
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) total += trie_count_prefix(&t, prefix_for(in, i, p));
    double elapsed = timer_now() - t0;
    g_bench_sink += total;
    trie_free(&t);
    return elapsed;
}

static int cmp_str(const void *a, const void *b)
{
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

static size_t lower_bound_str(const char **arr, size_t n, const char *key)
{
    size_t lo = 0, hi = n;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (strcmp(arr[mid], key) < 0) lo = mid + 1; else hi = mid;
    }
    return lo;
}

static double prefix_sorted(const BenchInput *in, int arg)
{
    (void)arg;
    make_words(in->n);
    const char **arr = xmalloc(in->n * sizeof *arr);
    for (size_t i = 0; i < in->n; i++) arr[i] = g_words[i];
    qsort(arr, in->n, sizeof *arr, cmp_str);

    long long total = 0;
    char p[4], next[4];
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) {
        prefix_for(in, i, p);
        memcpy(next, p, 4);
        next[2]++;                     /* "cat" -> "cau": first string past the prefix range */
        total += (long long)(lower_bound_str(arr, in->n, next) - lower_bound_str(arr, in->n, p));
    }
    double elapsed = timer_now() - t0;
    g_bench_sink += total;
    free(arr);
    return elapsed;
}

static double prefix_linear(const BenchInput *in, int arg)
{
    (void)arg;
    make_words(in->n);
    long long total = 0;
    char p[4];
    double t0 = timer_now();
    for (size_t i = 0; i < in->n; i++) {
        prefix_for(in, i, p);
        for (size_t j = 0; j < in->n; j++)
            if (g_words[j][0] == p[0] && g_words[j][1] == p[1] && g_words[j][2] == p[2]) total++;
    }
    double elapsed = timer_now() - t0;
    g_bench_sink += total;
    return elapsed;
}

/* ===================================================================== */
/* 10. UNION-FIND                                                         */
/* ===================================================================== */

/* arg bit 0 = union by rank, bit 1 = path compression */
static double uf_run(const BenchInput *in, int arg)
{
    int n = (int)in->n;
    UnionFind uf;
    uf_init(&uf, n, arg & 1, (arg >> 1) & 1);
    long long connected = 0;
    double t0 = timer_now();
    for (int i = 0; i + 1 < n; i++) uf_union(&uf, i, i + 1);    /* worst-case chain */
    for (size_t i = 0; i < in->n; i++)
        connected += uf_connected(&uf, in->queries[i] % n, in->queries[(i + 1) % in->n] % n);
    double elapsed = timer_now() - t0;
    g_bench_sink += connected;
    uf_free(&uf);
    return elapsed;
}

/* ===================================================================== */
/* 11. SELECTION: k-th smallest (median, or the 10 smallest)              */
/* ===================================================================== */

enum { SEL_SORT, SEL_QUICK_NAIVE, SEL_QUICK_MEDIAN3, SEL_MOM, SEL_HEAP, SEL_COUNTING };
#define SEL_TOP10 16          /* add to arg: find the 10 smallest instead of the median */

static double select_run(const BenchInput *in, int arg)
{
    int algo = arg & 15;
    size_t n = in->n;
    size_t k = (arg & SEL_TOP10) ? (n < 10 ? n - 1 : 9) : n / 2;
    int *a = xmalloc(n * sizeof *a);
    int *out = algo == SEL_HEAP ? xmalloc((k + 1) * sizeof *out) : NULL;
    memcpy(a, in->keys, n * sizeof *a);
    int answer = 0;

    double t0 = timer_now();
    switch (algo) {
    case SEL_SORT:          qsort(a, n, sizeof *a, cmp_int); answer = a[k];        break;
    case SEL_QUICK_NAIVE:   answer = select_quick_naive(a, n, k, NULL);            break;
    case SEL_QUICK_MEDIAN3: answer = select_quick_median3(a, n, k, NULL);          break;
    case SEL_MOM:           answer = select_median_of_medians(a, n, k, NULL);      break;
    case SEL_HEAP:          select_topk_heap(a, n, k + 1, out, NULL, NULL);
                            answer = out[k];                                       break;
    case SEL_COUNTING:      answer = select_counting(a, n, k);                     break;
    }
    double elapsed = timer_now() - t0;

    if (answer != select_counting(in->keys, n, k))          /* sanity check, not timed */
        fprintf(stderr, "BUG: selection algorithm %d returned a wrong answer\n", algo);
    g_bench_sink += answer;
    free(a);
    free(out);
    return elapsed;
}

/* ===================================================================== */
/* 12. WEIGHTED MEDIAN                                                    */
/* ===================================================================== */

enum { WM_SORT = -1 };     /* otherwise arg is a WMedianPivot */

static double wmedian_run(const BenchInput *in, int arg)
{
    size_t n = in->n;
    WeightedItem *items = xmalloc(n * sizeof *items), *check = xmalloc(n * sizeof *check);
    for (size_t i = 0; i < n; i++) {                 /* weight 1..10, derived from the key */
        items[i].value = in->keys[i];
        items[i].weight = 1 + (int)(((unsigned)in->keys[i] * 2654435761u) >> 28) % 10;
    }
    memcpy(check, items, n * sizeof *items);

    double t0 = timer_now();
    int answer = arg == WM_SORT ? wmedian_sort_scan(items, n)
                                : wmedian_select(items, n, (WMedianPivot)arg, NULL, NULL);
    double elapsed = timer_now() - t0;

    if (answer != wmedian_select(check, n, WM_PIVOT_MEDIAN_OF_MEDIANS, NULL, NULL))
        fprintf(stderr, "BUG: weighted median variant %d returned a wrong answer\n", arg);
    g_bench_sink += answer;
    free(items);
    free(check);
    return elapsed;
}

/* ===================================================================== */
/* The catalogue                                                          */
/* ===================================================================== */

const Operation BENCH_OPS[] = {
    { "Look up keys",
      "build each structure from n keys (not timed), then time n successful lookups in random order",
      1, {
        { "Hash table",            lookup_hash,         0, "O(1) avg" },
        { "AVL tree",              lookup_avl,          0, "O(log n)" },
        { "BST (unbalanced)",      lookup_bst,          0, "O(log n)..O(n)" },
        { "Sorted array + binary", lookup_sorted_array, 0, "O(log n)" },
        { "Unsorted array, linear",lookup_linear,       0, "O(n)" },
        { NULL, NULL, 0, NULL } } },
    { "Insert keys",
      "time inserting n keys one at a time into an empty structure",
      1, {
        { "Hash table",            build_hash,          0, "O(1) avg" },
        { "AVL tree",              build_avl,           0, "O(log n)" },
        { "BST (unbalanced)",      build_bst,           0, "O(log n)..O(n)" },
        { "Sorted array",          build_sorted_array,  0, "O(n) shift" },
        { "Dynamic array (append)",build_dynarray,      0, "O(1) amort." },
        { NULL, NULL, 0, NULL } } },
    { "Insert at the front",
      "time n insertions at the front (position 0)",
      0, {
        { "Dynamic array",         front_dynarray,      0, "O(n) shift" },
        { "Linked list",           front_list,          0, "O(1)" },
        { "Deque (ring buffer)",   front_deque,         0, "O(1) amort." },
        { NULL, NULL, 0, NULL } } },
    { "FIFO queue",
      "time n enqueues at the back followed by n dequeues from the front",
      0, {
        { "Dynamic array (shift)", queue_dynarray,      0, "O(n) dequeue" },
        { "Linked list",           queue_list,          0, "O(1)" },
        { "Deque (ring buffer)",   queue_deque,         0, "O(1)" },
        { NULL, NULL, 0, NULL } } },
    { "Iterate (sum all elements)",
      "build with n elements (not timed), then time 10 full passes summing every element",
      0, {
        { "Dynamic array",         iter_dynarray,       0, "O(1)" },
        { "Deque (ring buffer)",   iter_deque,          0, "O(1)" },
        { "Linked list (fresh)",   iter_list,           0, "O(1)" },
        { "Linked list (scattered)",iter_list,          1, "O(1)" },
        { NULL, NULL, 0, NULL } } },
    { "Random access by index",
      "time n reads of element #i for random positions i",
      0, {
        { "Dynamic array",         index_dynarray,      0, "O(1)" },
        { "Deque (ring buffer)",   index_deque,         0, "O(1)" },
        { "Linked list",           index_list,          0, "O(n)" },
        { NULL, NULL, 0, NULL } } },
    { "Priority queue",
      "time n pushes followed by n pop-min operations (all items come out smallest first)",
      1, {
        { "Binary heap",           pq_heap,             0, "O(log n)" },
        { "AVL tree",              pq_avl,              0, "O(log n)" },
        { "Sorted array",          pq_sorted_array,     0, "O(n) push+pop" },
        { "Unsorted array",        pq_unsorted_array,   0, "O(n) pop" },
        { NULL, NULL, 0, NULL } } },
    { "Sort",
      "time sorting n integers (copying the input is not timed)",
      1, {
        { "Bubble sort",           sort_run, SORT_ID_BUBBLE,        "O(n^2)" },
        { "Selection sort",        sort_run, SORT_ID_SELECTION,     "O(n^2)" },
        { "Insertion sort",        sort_run, SORT_ID_INSERTION,     "O(n^2)" },
        { "Shell sort",            sort_run, SORT_ID_SHELL,         "~O(n^1.25)" },
        { "Merge sort",            sort_run, SORT_ID_MERGE,         "O(n log n)" },
        { "Quicksort (naive)",     sort_run, SORT_ID_QUICK_NAIVE,   "O(n log n)*" },
        { "Quicksort (median-of-3)",sort_run, SORT_ID_QUICK_MEDIAN3,"O(n log n)*" },
        { "Heap sort",             sort_run, SORT_ID_HEAP,          "O(n log n)" },
        { "Counting sort",         sort_run, SORT_ID_COUNTING,      "O(n + k)" },
        { "Radix sort",            sort_run, SORT_ID_RADIX,         "O(d n)" },
        { "C library qsort",       sort_run, -1,                    "O(n log n)" },
        { NULL, NULL, 0, NULL } } },
    { "Prefix search (strings)",
      "build a dictionary of n random words (not timed), then time n queries of the form "
      "'how many words start with <3 letters>?'",
      0, {
        { "Trie",                  prefix_trie,         0, "O(L)" },
        { "Sorted array + binary", prefix_sorted,       0, "O(L log n)" },
        { "Linear scan",           prefix_linear,       0, "O(n L)" },
        { NULL, NULL, 0, NULL } } },
    { "Union-find",
      "time n-1 unions forming a chain (0-1, 1-2, 2-3, ...) plus n random 'connected?' queries",
      0, {
        { "Naive",                 uf_run,              0, "O(n)" },
        { "Union by rank",         uf_run,              1, "O(log n)" },
        { "Path compression",      uf_run,              2, "O(log n) am." },
        { "Rank + compression",    uf_run,              3, "O(alpha(n))" },
        { NULL, NULL, 0, NULL } } },
    { "Find the median (k-th smallest)",
      "time finding the median (k = n/2) of n integers; copying the input is not timed",
      1, {
        { "Sort, then index",          select_run, SEL_SORT,          "O(n log n)" },
        { "Quickselect (naive)",       select_run, SEL_QUICK_NAIVE,   "O(n) avg*" },
        { "Quickselect (median-of-3)", select_run, SEL_QUICK_MEDIAN3, "O(n) avg*" },
        { "Median of medians",         select_run, SEL_MOM,           "O(n) worst" },
        { "Heap top-k (k = n/2)",      select_run, SEL_HEAP,          "O(n log k)" },
        { "Counting select",           select_run, SEL_COUNTING,      "O(n + range)" },
        { NULL, NULL, 0, NULL } } },
    { "Find the 10 smallest",
      "time finding the 10 smallest of n integers; copying the input is not timed",
      1, {
        { "Sort, then take 10",        select_run, SEL_SORT + SEL_TOP10,          "O(n log n)" },
        { "Quickselect (median-of-3)", select_run, SEL_QUICK_MEDIAN3 + SEL_TOP10, "O(n) avg" },
        { "Median of medians",         select_run, SEL_MOM + SEL_TOP10,           "O(n) worst" },
        { "Heap top-k (k = 10)",       select_run, SEL_HEAP + SEL_TOP10,          "O(n log 10)" },
        { NULL, NULL, 0, NULL } } },
    { "Weighted median",
      "time finding the weighted median of n (value, weight) pairs, weights 1..10; copying is not timed",
      1, {
        { "Sort, then scan",           wmedian_run, WM_SORT,                   "O(n log n)" },
        { "Weighted qselect (naive)",  wmedian_run, WM_PIVOT_LAST,             "O(n) avg*" },
        { "Weighted qselect (med-3)",  wmedian_run, WM_PIVOT_MEDIAN3,          "O(n) avg*" },
        { "Weighted qselect (random)", wmedian_run, WM_PIVOT_RANDOM,           "O(n) expected" },
        { "Weighted median of medians",wmedian_run, WM_PIVOT_MEDIAN_OF_MEDIANS,"O(n) worst" },
        { NULL, NULL, 0, NULL } } },
};

const int BENCH_OP_COUNT = sizeof BENCH_OPS / sizeof BENCH_OPS[0];

int operation_contender_count(const Operation *op)
{
    int n = 0;
    while (n < MAX_CONTENDERS && op->contenders[n].name) n++;
    return n;
}
