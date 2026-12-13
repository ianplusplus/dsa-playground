/*
 * demo_select.c - Animated view of algo/select.c: quickselect, median of
 * medians, and top-k with a heap.
 */
#include "viz/demos.h"
#include "viz/draw.h"
#include "algo/select.h"
#include "common/rng.h"
#include "common/util.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define BARS 28
#define ROWS 12
#define EOL (g_use_color ? "\x1b[K" : "")

static const OpCost OPS[] = {
    { "sort, then index",            "O(n log n)" },
    { "quickselect",                 "O(n) average, O(n^2) worst (bad pivots)" },
    { "median of medians",           "O(n) worst case, larger constant" },
    { "top-k with a size-k heap",    "O(n log k) time, O(k) memory, one pass" },
    { "counting select",             "O(n + range), integers only" },
    { "weighted median",             "same costs; partition by value, measure sides by weight" },
};

static const InfoCard CARD = {
    "Selection: the k-th smallest element", "src/algo/select.c",
    "To find the median (or any k-th smallest) you do not need to sort. Quickselect partitions "
    "like quicksort, then continues into ONLY the side that contains position k, so the work "
    "shrinks geometrically: n + n/2 + n/4 + ... = about 2n. Median of medians picks a pivot "
    "that is guaranteed to discard at least ~30% each round, giving O(n) even in the worst case. "
    "A size-k heap finds the k smallest in a single streaming pass. The weighted median "
    "(each value has a weight) uses the same partitioning, but measures each side by its total "
    "weight instead of its count.",
    OPS, sizeof OPS / sizeof OPS[0],
    "Medians and percentiles (latency p50/p99), 'top 10' lists, finding outliers, splitting data "
    "around a value (k-d trees, nearest neighbours). Use a heap when k is small or data streams in.",
    "You need the whole array in order, or many different k values on the same data (then sort "
    "once and index)."
};

/* ------------------------------------------------------------------ */
/* Animated bars                                                      */
/* ------------------------------------------------------------------ */

typedef struct {
    int        *a;
    const char *name;
    size_t      k, lo, hi;      /* target position and current window */
    int         found;
} SelAnim;

static void draw(const SelAnim *s, const SortCtx *c, SortEvent ev, size_t i, size_t j)
{
    ui_cursor_home();
    printf("%s%s %s %s   find the element that belongs at position k = %zu%s\n\n",
           C_BOLD, ui_c(COL_INVERSE), s->name, C_RESET, s->k, EOL);
    for (int row = ROWS; row >= 1; row--) {
        printf("  ");
        for (size_t x = 0; x < BARS; x++) {
            int height = (s->a[x] * ROWS + BARS - 1) / BARS;
            const char *col = "";
            if (x < s->lo || x > s->hi)                       col = C_GRAY;     /* discarded */
            if (s->found && x == s->k)                        col = C_GREEN;
            else if (!s->found && (x == i || x == j)) {
                if (ev == SORT_EV_COMPARE)                    col = C_YELLOW;
                else if (ev == SORT_EV_SWAP || ev == SORT_EV_WRITE) col = C_RED;
            }
            const char *glyph = (x < s->lo || x > s->hi) && !(s->found && x == s->k)
                                ? ui_glyph(G_DOT) : ui_glyph(G_BLOCK);
            if (height >= row) printf("%s%s%s%s ", col, glyph, glyph, C_RESET);
            else printf("   ");
        }
        printf("%s\n", EOL);
    }
    printf("  ");
    for (size_t x = 0; x < BARS; x++) printf("%s%2d%s ", x == s->k ? C_MAGENTA : C_GRAY, s->a[x], C_RESET);
    printf("%s\n  ", EOL);
    for (size_t x = 0; x < BARS; x++) printf("%s", x == s->k ? " k " : "   ");
    printf("%s\n\n", EOL);

    printf("  still in play: positions %s%zu..%zu%s (%zu of %d)   comparisons: %s%llu%s"
           "   writes: %s%llu%s%s\n", C_BOLD, s->lo, s->hi, C_RESET, s->hi - s->lo + 1,
           BARS, C_YELLOW, c->compares, C_RESET, C_RED, c->writes, C_RESET, EOL);
    printf("  %sgray dots%s = discarded (can never contain the answer)   %syellow%s compare   "
           "%sred%s write%s\n", C_GRAY, C_RESET, C_YELLOW, C_RESET, C_RED, C_RESET, EOL);
    if (strstr(s->name, "medians"))
        printf("  %s(while choosing each pivot, the window briefly zooms in on the group medians "
               "gathered at the front)%s%s\n", C_GRAY, C_RESET, EOL);
    fflush(stdout);
}

static void on_event(SortCtx *c, SortEvent ev, size_t i, size_t j)
{
    SelAnim *s = c->user;
    if (ev == SORT_EV_RANGE) {
        if (i != s->lo || j != s->hi) {
            s->lo = i;
            s->hi = j;
            if (g_anim_delay_ms) { draw(s, c, ev, (size_t)-1, (size_t)-1); ui_sleep_ms(g_anim_delay_ms * 8); }
        }
        return;
    }
    if (ev == SORT_EV_FINAL) return;
    if (g_anim_delay_ms == 0) return;
    draw(s, c, ev, i, j);
    ui_sleep_ms(g_anim_delay_ms);
}

static void make_input(int *a, size_t n, Pattern p)
{
    pattern_fill(a, n, p);
    for (size_t x = 0; x < n; x++) a[x] = (a[x] - 1) / 4 + 1;       /* 1..n */
    if (p == PAT_FEW_UNIQUE)
        for (size_t x = 0; x < n; x++) a[x] = a[x] * (int)n / 10;
    for (size_t x = 0; x < n; x++) if (a[x] < 1) a[x] = 1;
}

typedef int (*SelectFn)(int *, size_t, size_t, SortCtx *);

static void animate(const char *name, SelectFn fn, Pattern p, size_t k)
{
    int a[BARS];
    make_input(a, BARS, p);
    int copy[BARS];
    memcpy(copy, a, sizeof copy);
    SortCtx sort_ctx = { 0, 0, NULL, NULL };
    sort_merge(copy, BARS, &sort_ctx);                 /* for comparison only */
    SelAnim s = { a, name, k, 0, BARS - 1, 0 };
    SortCtx ctx = { 0, 0, on_event, &s };

    ui_clear();
    ui_cursor_visible(0);
    draw(&s, &ctx, SORT_EV_RANGE, (size_t)-1, (size_t)-1);
    ui_sleep_ms(g_anim_delay_ms * 10);
    int answer = fn(a, BARS, k, &ctx);
    s.found = 1;
    s.lo = s.hi = k;
    draw(&s, &ctx, SORT_EV_FINAL, (size_t)-1, (size_t)-1);
    ui_cursor_visible(1);

    printf("\n  The element at position %zu is %s%d%s. This took %s%llu%s comparisons; fully "
           "merge-sorting the same %d items takes %llu.\n\n", k, C_GREEN, answer, C_RESET,
           C_BOLD, ctx.compares, C_RESET, BARS, sort_ctx.compares);
    ui_wrap("Everything left of position k is now smaller or equal and everything right of it is "
            "larger or equal, but neither side is sorted: we never needed it to be. At this tiny "
            "size sorting can even use fewer comparisons (each 3-way partition step compares "
            "twice). The saving grows with n: see 'Count the work' for n = 1000 and 10000.", 2);
    printf("  %scode: src/algo/select.c (select_range, partition3)%s\n", C_GRAY, C_RESET);
    ui_pause();
}

/* ------------------------------------------------------------------ */
/* Top-k with a heap, step by step                                    */
/* ------------------------------------------------------------------ */

#define STREAM 20
#define TOPK 5

typedef struct { const int *stream; size_t n; } TopKView;

static const void *idx_node(const MinHeap *h, size_t i)
{
    return i < h->size ? (const void *)(uintptr_t)(i + 1) : NULL;
}
static size_t node_idx(const void *n) { return (size_t)(uintptr_t)n - 1; }
static const void *h_left(const void *n, void *ctx)  { return idx_node(ctx, 2 * node_idx(n) + 1); }
static const void *h_right(const void *n, void *ctx) { return idx_node(ctx, 2 * node_idx(n) + 2); }
static void h_label(const void *n, char *buf, size_t size, void *ctx)
{
    snprintf(buf, size, "%d", -((const MinHeap *)ctx)->items[node_idx(n)].key);  /* undo negation */
}
static int h_color(const void *n, void *ctx) { (void)ctx; return node_idx(n) == 0 ? HL_RED : HL_NONE; }

static void topk_step(size_t i, int value, int action, const MinHeap *heap, void *user)
{
    const TopKView *v = user;
    if (g_anim_delay_ms == 0 && i + 1 < v->n) return;

    ui_clear();
    ui_title("Top-k with a heap", "keep the 5 smallest values seen so far in a MAX-heap of size 5");
    unsigned char colors[STREAM];
    for (size_t x = 0; x < v->n; x++) colors[x] = x < i ? HL_GRAY : x == i ? HL_YELLOW : HL_NONE;
    printf("  %sthe stream%s (read once, left to right)\n", C_BOLD, C_RESET);
    ArrayView av = { v->stream, v->n, v->n, NULL, colors, NULL, 1 };
    array_draw(&av);

    printf("\n  %sthe heap%s (largest of the kept values on top, in red: the one to evict next)\n\n",
           C_BOLD, C_RESET);
    TreeView tv = { h_left, h_right, h_label, h_color, (void *)heap };
    tree_draw(idx_node(heap, 0), &tv);

    printf("\n  read %s%d%s: ", C_YELLOW, value, C_RESET);
    if (action == TOPK_PUSH)
        printf("heap holds fewer than %d values, so just push it.\n", TOPK);
    else if (action == TOPK_REPLACE)
        printf("%s%d < current max%s, so it belongs in the top %d: evict the max, push %d.\n",
               C_GREEN, value, C_RESET, TOPK, value);
    else
        printf("%sbigger than everything kept%s, so it cannot be in the top %d: one comparison, "
               "ignored.\n", C_GRAY, C_RESET, TOPK);
    ui_sleep_ms(g_anim_delay_ms * 15);
}

static void topk_demo(void)
{
    int stream[STREAM], out[TOPK];
    rng_seed(4242);
    for (int x = 0; x < STREAM; x++) stream[x] = rng_range(1, 99);
    TopKView v = { stream, STREAM };
    size_t got = select_topk_heap(stream, STREAM, TOPK, out, topk_step, &v);

    printf("\n  %sResult%s: the %zu smallest are", C_BOLD, C_RESET, got);
    for (size_t x = 0; x < got; x++) printf(" %s%d%s", C_GREEN, out[x], C_RESET);
    printf("\n\n");
    ui_wrap("Only 5 values were ever held in memory, and each input was looked at once. As the "
            "kept values get smaller, more and more of the stream is rejected with a single "
            "comparison. Total cost O(n log k): for k = 10 and a billion items that is at most "
            "about 3.3 billion cheap steps, with no need to store the billion items at all.", 2);
    printf("  %scode: src/algo/select.c (select_topk_heap) + src/ds/heap.c%s\n", C_GRAY, C_RESET);
    ui_pause();
}

/* ------------------------------------------------------------------ */
/* Work comparison                                                    */
/* ------------------------------------------------------------------ */

static int sort_then_index(int *a, size_t n, size_t k, SortCtx *c)
{
    sort_merge(a, n, c);
    return a[k];
}

static void race(Pattern p)
{
    static const size_t sizes[] = { 28, 1000, 10000 };
    static const struct { const char *name; SelectFn fn; } algos[] = {
        { "Merge sort, then index",    sort_then_index },
        { "Quickselect (naive)",       select_quick_naive },
        { "Quickselect (median-of-3)", select_quick_median3 },
        { "Median of medians",         select_median_of_medians },
    };
    ui_clear();
    ui_title("Work to find the median", "same input for every algorithm; exact counts, not timings");
    printf("  input: %s%s%s, k = n/2\n\n  %-28s", C_BOLD, pattern_name(p), C_RESET, "");
    for (int s = 0; s < 3; s++) {
        char label[24];
        snprintf(label, sizeof label, "--- n=%zu ---", sizes[s]);
        printf("%s%23s%s", C_BOLD, label, C_RESET);
    }
    printf("\n  %-28s", "algorithm");
    for (int s = 0; s < 3; s++) printf("  %10s %10s", "compares", "writes");
    printf("\n");
    ui_hr();

    int *base = xmalloc(10000 * sizeof *base), *work = xmalloc(10000 * sizeof *work);
    for (size_t al = 0; al < sizeof algos / sizeof algos[0]; al++) {
        printf("  %-28s", algos[al].name);
        for (int s = 0; s < 3; s++) {
            rng_seed(99 + (uint64_t)s);
            pattern_fill(base, sizes[s], p);
            memcpy(work, base, sizes[s] * sizeof *work);
            SortCtx ctx = { 0, 0, NULL, NULL };
            algos[al].fn(work, sizes[s], sizes[s] / 2, &ctx);
            printf("  %10llu %10llu", ctx.compares, ctx.writes);
        }
        printf("\n");
        fflush(stdout);
    }
    free(base);
    free(work);
    printf("\n");
    ui_wrap("Quickselect's work grows about 10x for 10x more data (linear), while sorting grows a "
            "little faster (n log n). Median of medians is linear too, but with a bigger constant. "
            "Try 'Already sorted': naive quickselect explodes to ~n^2/2 comparisons while "
            "median-of-3 hits the exact median on its first pivot.", 2);
    ui_pause();
}

/* ------------------------------------------------------------------ */

static Pattern ask_pattern(void)
{
    static const char *const items[] = {
        "Random", "Already sorted", "Reversed", "Nearly sorted", "Few unique values"
    };
    int c = ui_menu("Input shape", NULL, items, 5);
    return c < 0 ? PAT_RANDOM : (Pattern)c;
}

static size_t ask_k(void)
{
    printf("\n");
    return (size_t)ui_ask_int("  Which position k? 0 = minimum, 14 = median, 27 = maximum", BARS / 2, 0, BARS - 1);
}

void demo_selection(void)
{
    static const char *const items[] = {
        "#Animate (watch the discarded part turn gray)",
        "Quickselect (naive pivot: last element)",
        "Quickselect (median-of-3 pivot)",
        "Median of medians (guaranteed O(n))",
        "Top-k with a heap (streaming)",
        "#Weighted median (every value carries a weight)",
        "Watch weighted quickselect balance the weight (animated)",
        "Same, median-of-medians pivot",
        "Where should the shop go? (weighted median vs median vs mean)",
        "#Compare",
        "Count the work to find the median (all algorithms, same input)",
        "#",
        "What is selection? (info card)",
        "Change animation speed",
    };
    for (;;) {
        char subtitle[128];
        snprintf(subtitle, sizeof subtitle, "Code: src/algo/select.c   Animation: %d ms per step",
                 g_anim_delay_ms);
        int c = ui_menu("Selection: k-th smallest, median, top-k, weighted median", subtitle, items,
                        sizeof items / sizeof items[0]);
        if (c < 0) return;
        switch (c) {
        case 0: { Pattern p = ask_pattern(); animate("Quickselect (naive pivot)", select_quick_naive, p, ask_k()); break; }
        case 1: { Pattern p = ask_pattern(); animate("Quickselect (median-of-3)", select_quick_median3, p, ask_k()); break; }
        case 2: { Pattern p = ask_pattern(); animate("Median of medians", select_median_of_medians, p, ask_k()); break; }
        case 3: topk_demo(); break;
        case 4: demo_wmedian_animate(1, 0); break;
        case 5: demo_wmedian_animate(2, 0); break;
        case 6: demo_wmedian_town(); break;
        case 7: race(ask_pattern()); break;
        case 8: demo_show_card(&CARD); break;
        default: ask_anim_speed(); break;
        }
    }
}
