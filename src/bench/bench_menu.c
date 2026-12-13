/*
 * bench_menu.c - Preset lessons and the custom matchup builder.
 *
 * Each preset picks one operation from BENCH_OPS, an input shape, a set
 * of contenders, and the lesson to print after the results.
 */
#include "bench/bench.h"
#include "common/ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { OP_LOOKUP, OP_INSERT, OP_FRONT, OP_QUEUE, OP_ITERATE, OP_INDEX, OP_PQ, OP_SORT, OP_PREFIX, OP_UF, OP_MEDIAN, OP_TOP10, OP_WMEDIAN };

typedef struct {
    const char *id;
    const char *title;
    int         op;
    Pattern     pattern;
    const char *only;      /* "A|B|C" contender names, or NULL for all */
    const char *lesson;
} Preset;

static const Preset PRESETS[] = {
    { "lookup", "Finding a key: hash table vs trees vs arrays", OP_LOOKUP, PAT_RANDOM, NULL,
      "A hash table answers 'is X here?' in O(1) on average, and it shows. Balanced trees and binary "
      "search on a sorted array are O(log n): slower, but they also support ordered queries "
      "(min, max, range, nearest) that a hash table cannot. The sorted array is often faster than "
      "the trees because it is one compact block of memory. A linear scan is O(n) PER LOOKUP and "
      "falls off a cliff: never search an unsorted array in a loop." },
    { "sorted-insert", "Inserting already-sorted keys: plain BST vs AVL", OP_INSERT, PAT_SORTED,
      "BST (unbalanced)|AVL tree|Sorted array|Hash table",
      "Sorted input is the worst case for an unbalanced BST: every key goes to the far right, so the "
      "'tree' is a linked list and each insert walks all of it, O(n^2) in total. The AVL tree "
      "rotates to stay balanced and remains O(log n) per insert. Ironically, a sorted array loves "
      "this input: each insert is an append. Real data is often partly sorted (timestamps, IDs), so "
      "never use an unbalanced BST in production." },
    { "random-insert", "Inserting random keys: who builds fastest?", OP_INSERT, PAT_RANDOM, NULL,
      "With random keys the plain BST is fine (and simpler than AVL), the hash table is fastest, "
      "and appending to a dynamic array is the cheapest of all, but gives you no fast lookup "
      "afterwards. The sorted array must shift about half its elements on every insert, so it "
      "turns O(n^2): build sorted arrays by sorting once, not by repeated insertion." },
    { "front", "Insert at the front: array vs linked list vs deque", OP_FRONT, PAT_RANDOM, NULL,
      "Inserting at index 0 of an array shifts every element: O(n) each, O(n^2) in total. Linked "
      "lists and ring-buffer deques do it in O(1). The deque usually wins outright: no malloc "
      "per element and it stays contiguous." },
    { "queue", "FIFO queue: shifting array vs linked list vs ring buffer", OP_QUEUE, PAT_RANDOM, NULL,
      "Removing from the front of a plain array shifts everything left, so a queue built that way "
      "is O(n^2) overall. A ring buffer just moves its head index, keeping array speed. This is "
      "why BFS and job queues use a deque/ring buffer." },
    { "iterate", "Walking every element: the cost of pointer chasing", OP_ITERATE, PAT_RANDOM, NULL,
      "Every contender here is O(n) per pass, yet the times differ a lot. Arrays are contiguous: "
      "the CPU prefetches the next elements before you ask for them. A linked list has to load each "
      "node's address before it can fetch the next one. When nodes are scattered in memory (as "
      "they become in a long-running program) almost every step is a cache miss. Big-O counts "
      "steps; hardware decides how long a step takes." },
    { "index", "Reading element #i: random access", OP_INDEX, PAT_RANDOM, NULL,
      "Arrays compute an element's address directly: O(1). A linked list must walk i nodes: "
      "O(n) per access, O(n^2) for n accesses. If you need indexing, do not use a list." },
    { "pq", "Priority queue: heap vs AVL vs sorted / unsorted arrays", OP_PQ, PAT_RANDOM, NULL,
      "The binary heap is purpose-built for 'give me the smallest next': O(log n) push and pop "
      "with no pointers, stored in one array. An AVL tree is also O(log n) but heavier (pointers, "
      "rotations). The array versions make one operation cheap and the other O(n). At small n the "
      "simple arrays are competitive; as n grows only the logarithmic ones survive." },
    { "sort-random", "Sorting random data", OP_SORT, PAT_RANDOM, NULL,
      "The O(n^2) sorts are hopeless beyond a few thousand items. Among O(n log n) sorts, quicksort "
      "is usually fastest on random data thanks to tight loops. Heap sort keeps up while the data "
      "fits in the CPU cache, but falls behind at n = 1M (try the Full sizes) because it jumps "
      "around memory. Counting and radix sort do not compare elements at all and beat them "
      "all on integers. In practice, use your language's built-in sort unless you have a reason." },
    { "sort-sorted", "Sorting already-sorted data", OP_SORT, PAT_SORTED,
      "Insertion sort|Bubble sort|Quicksort (naive)|Quicksort (median-of-3)|Merge sort|Heap sort|C library qsort",
      "On sorted input, insertion sort and bubble sort (with its early exit) finish in a single O(n) "
      "pass and beat everything. Quicksort with a naive last-element pivot hits its O(n^2) worst "
      "case; median-of-three repairs it. Merge and heap sort do not care about the input order. "
      "Know your data: 'almost sorted' is extremely common." },
    { "sort-few-unique", "Sorting data with only 10 distinct values", OP_SORT, PAT_FEW_UNIQUE,
      "Counting sort|Radix sort|Quicksort (naive)|Quicksort (median-of-3)|Merge sort|Heap sort|C library qsort",
      "With just 10 distinct values, counting sort needs one pass to tally and one to write back. "
      "Both quicksorts degrade badly: the Lomuto partition puts all equal keys on one side, so "
      "partitions are lopsided. Production quicksorts use 3-way partitioning (< = >) to fix this." },
    { "prefix", "Autocomplete: how many words start with 'abc'?", OP_PREFIX, PAT_RANDOM, NULL,
      "A trie walks 3 edges and reads a counter: the cost does not depend on the dictionary size. "
      "Binary search on a sorted array finds the range of matching words in O(log n) and is very "
      "compact. A linear scan is O(n) per query. Note what is missing: a hash table cannot answer "
      "prefix queries at all (hashing destroys any notion of 'starts with')." },
    { "union-find", "Union-find: why rank and path compression matter", OP_UF, PAT_RANDOM, NULL,
      "Chaining unions naively builds one tall tree, so every find walks O(n) links. Union by rank "
      "keeps trees O(log n) tall; path compression flattens paths as it goes. Together they are "
      "effectively O(1) per operation, which is why Kruskal's algorithm and connectivity checks "
      "are so fast." },
    { "median", "Finding the median: selection vs sorting", OP_MEDIAN, PAT_RANDOM, NULL,
      "Quickselect finds the median roughly 10x faster than sorting: after each partition it "
      "follows only the side that holds the answer, so the work is n + n/2 + n/4 + ... = about 2n. "
      "Median of medians is O(n) even in the worst case, but its bookkeeping (groups of 5, a "
      "recursive select for the pivot) makes it about 3x slower on ordinary data. That is why "
      "standard libraries (e.g. C++ std::nth_element) use quickselect with a fallback that only "
      "kicks in when progress stalls. Counting select keeps up here only because the value range "
      "is small. A heap with k = n/2 is the wrong tool: it keeps half the data in a heap; its "
      "strength is small k (see the top-10 lesson)." },
    { "median-sorted", "Median of already-sorted data: the pivot trap", OP_MEDIAN, PAT_SORTED,
      "Sort, then index|Quickselect (naive)|Quickselect (median-of-3)|Median of medians|Heap top-k (k = n/2)",
      "Naive quickselect uses the last element as pivot. On sorted data that is the maximum, so "
      "each round discards a single element: O(n^2), minutes at n = 1M. Median-of-three does the "
      "opposite: on sorted data the middle element IS the median, so it is done after one "
      "partition. Median of medians ignores input order entirely and stays linear. The trade-off: "
      "quickselect is usually fastest; median of medians is never terrible." },
    { "top10", "The 10 smallest of n: heap vs quickselect vs sorting", OP_TOP10, PAT_RANDOM, NULL,
      "For small k the heap wins. Once it holds 10 values, almost every new element is larger than "
      "the heap's maximum and is rejected with a single comparison, so the work is barely more than "
      "one pass over the data. It also keeps only k values in memory and reads the input once, "
      "front to back, so it works on streams (logs, sensor feeds) you cannot sort or even store. "
      "Quickselect is O(n) too but has to rearrange the whole array; sorting everything to get 10 "
      "items does about 70x more work than necessary." },
    { "wmedian", "Weighted median: weighted quickselect vs sorting", OP_WMEDIAN, PAT_RANDOM, NULL,
      "The same story as the plain median: weighted quickselect is 10-15x faster than sorting, "
      "because after each partition it follows only the side that contains the halfway WEIGHT. "
      "That is the only change from ordinary quickselect: each side is measured by the sum of its "
      "weights instead of its count. Median of medians is a few times slower than quickselect on "
      "random data, but it can never degrade. Try the sorted-data lesson next." },
    { "wmedian-sorted", "Weighted median of sorted data", OP_WMEDIAN, PAT_SORTED, NULL,
      "Sorted input breaks the naive last-item pivot: O(n^2), minutes at n = 1M. It also shows "
      "that median-of-3 is only a heuristic. The 3-way partition reshuffles the larger half into "
      "a pattern where median-of-3 keeps choosing poor pivots, so its time jumps around wildly "
      "(lucky at 100K, far slower at 1M); the growth column for it is meaningless. A RANDOM pivot "
      "cannot be fooled by any input order (expected O(n)), and median of medians guarantees "
      "O(n). For inputs you do not control, randomize the pivot or keep a guaranteed fallback: "
      "that is exactly what production introselect does." },
};

#define PRESET_COUNT ((int)(sizeof PRESETS / sizeof PRESETS[0]))

static void fill_sizes(BenchPlan *p, int full)
{
    static const size_t quick[] = { 1000, 10000, 100000 };
    static const size_t big[]   = { 1000, 10000, 100000, 1000000 };
    const size_t *src = full ? big : quick;
    p->nsizes = full ? 4 : 3;
    for (int i = 0; i < p->nsizes; i++) p->sizes[i] = src[i];
    p->budget = full ? 4.0 : 2.0;
}

static void plan_from_preset(BenchPlan *plan, const Preset *pr, int full)
{
    memset(plan, 0, sizeof *plan);
    plan->id = pr->id;
    plan->title = pr->title;
    plan->lesson = pr->lesson;
    plan->op = &BENCH_OPS[pr->op];
    plan->pattern = pr->pattern;
    int count = operation_contender_count(plan->op);
    for (int i = 0; i < count; i++) {
        const char *name = plan->op->contenders[i].name;
        int include = 1;
        if (pr->only) {
            /* look for "|name|" inside "|only|" */
            char hay[512], needle[80];
            snprintf(hay, sizeof hay, "|%s|", pr->only);
            snprintf(needle, sizeof needle, "|%s|", name);
            include = strstr(hay, needle) != NULL;
        }
        if (include) plan->chosen[plan->nchosen++] = i;
    }
    fill_sizes(plan, full);
}

static int ask_full(void)
{
    static const char *const items[] = {
        "Quick: n = 1K, 10K, 100K       (seconds per lesson)",
        "Full:  n = 1K, 10K, 100K, 1M   (can take a minute)",
    };
    return ui_menu("Input sizes", "Bigger sizes make the asymptotic differences dramatic.", items, 2);
}

void bench_presets_menu(void)
{
    const char *items[PRESET_COUNT];
    for (int i = 0; i < PRESET_COUNT; i++) items[i] = PRESETS[i].title;
    for (;;) {
        int c = ui_menu("Benchmark lessons",
                        "Each lesson pits purpose-built structures against each other and explains "
                        "the result. Code: src/bench/", items, PRESET_COUNT);
        if (c < 0) return;
        int full = ask_full();
        if (full < 0) continue;
        BenchPlan plan;
        plan_from_preset(&plan, &PRESETS[c], full);
        plan.interactive = 1;
        bench_run(&plan);
    }
}

void bench_run_all_presets(int full)
{
    for (int i = 0; i < PRESET_COUNT; i++) {
        BenchPlan plan;
        plan_from_preset(&plan, &PRESETS[i], full);
        plan.auto_csv = 1;
        bench_run(&plan);
        printf("\n");
    }
}

/* ---------------- custom matchup ---------------- */

static int choose_sizes(BenchPlan *p)
{
    static const char *const items[] = {
        "Quick:   1K, 10K, 100K",
        "Full:    1K, 10K, 100K, 1M",
        "Doubling: 1K, 2K, 4K ... 128K   (best for seeing the growth curve)",
        "Custom list (you type the sizes)",
    };
    int c = ui_menu("Input sizes", NULL, items, 4);
    if (c < 0) return 0;
    if (c <= 1) { fill_sizes(p, c == 1); return 1; }
    if (c == 2) {
        p->nsizes = 8;
        for (int i = 0; i < 8; i++) p->sizes[i] = (size_t)1000 << i;
        p->budget = 2.0;
        return 1;
    }
    char line[256];
    printf("\n  Enter up to %d sizes between 10 and 5000000, separated by spaces\n", MAX_SIZES);
    ui_read_line("  sizes> ", line, sizeof line);
    char *argv[MAX_SIZES];
    int argc = ui_split(line, argv, MAX_SIZES);
    p->nsizes = 0;
    for (int i = 0; i < argc; i++) {
        long v = strtol(argv[i], NULL, 10);
        if (v >= 10 && v <= 5000000) p->sizes[p->nsizes++] = (size_t)v;
    }
    for (int a = 0; a < p->nsizes; a++)                /* keep them ascending */
        for (int b = a + 1; b < p->nsizes; b++)
            if (p->sizes[b] < p->sizes[a]) { size_t t = p->sizes[a]; p->sizes[a] = p->sizes[b]; p->sizes[b] = t; }
    p->budget = ui_ask_int("  Skip runs predicted to take longer than (seconds)", 3, 1, 600);
    return p->nsizes > 0;
}

void bench_custom_menu(void)
{
    const char *op_items[16];
    for (int i = 0; i < BENCH_OP_COUNT; i++) op_items[i] = BENCH_OPS[i].name;

    for (;;) {
        int op = ui_menu("Custom matchup: 1) pick an operation", NULL, op_items, BENCH_OP_COUNT);
        if (op < 0) return;
        const Operation *o = &BENCH_OPS[op];
        int count = operation_contender_count(o);
        int selected[MAX_CONTENDERS];
        for (int i = 0; i < count; i++) selected[i] = 1;

        /* 2) toggle contenders */
        for (;;) {
            ui_clear();
            ui_title("Custom matchup: 2) pick contenders", o->name);
            ui_wrap(o->what, 2);
            printf("\n");
            for (int i = 0; i < count; i++)
                printf("   %s%2d%s  [%s%s%s]  %-28s %s%s%s\n", C_YELLOW, i + 1, C_RESET,
                       selected[i] ? C_GREEN : "", selected[i] ? "x" : " ", C_RESET,
                       o->contenders[i].name, C_CYAN, o->contenders[i].theory, C_RESET);
            printf("\n  type numbers to toggle (e.g. '1 3'), 'a' all, 'n' none, Enter to continue, 'q' back\n");
            char line[128];
            ui_read_line("> ", line, sizeof line);
            if (line[0] == 'q') { count = 0; break; }
            if (line[0] == '\0') break;
            if (line[0] == 'a') { for (int i = 0; i < count; i++) selected[i] = 1; continue; }
            if (line[0] == 'n') { for (int i = 0; i < count; i++) selected[i] = 0; continue; }
            char *argv[16];
            int argc = ui_split(line, argv, 16);
            for (int i = 0; i < argc; i++) {
                int k = atoi(argv[i]);
                if (k >= 1 && k <= count) selected[k - 1] = !selected[k - 1];
            }
        }
        if (count == 0) continue;

        BenchPlan plan;
        memset(&plan, 0, sizeof plan);
        plan.id = "custom";
        plan.title = o->name;
        plan.op = o;
        for (int i = 0; i < count; i++) if (selected[i]) plan.chosen[plan.nchosen++] = i;
        if (plan.nchosen == 0) continue;

        /* 3) input shape */
        plan.pattern = PAT_RANDOM;
        if (o->uses_pattern) {
            static const char *const pats[] = {
                "Random", "Sorted", "Reversed", "Nearly sorted", "Few unique values"
            };
            int pc = ui_menu("Custom matchup: 3) input shape", NULL, pats, 5);
            if (pc < 0) continue;
            plan.pattern = (Pattern)pc;
        }
        /* 4) sizes */
        if (!choose_sizes(&plan)) continue;

        plan.lesson = "Compare the 'per op' column (theory) with the growth column (measured). "
                      "Then try a different input shape: some contenders change dramatically.";
        plan.interactive = 1;
        bench_run(&plan);
    }
}
