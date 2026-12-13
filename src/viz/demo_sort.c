/*
 * demo_sort.c - Animated bar-chart view of algo/sort.c
 *
 * The sorting functions report every compare / swap / write through the
 * SortCtx observer.  This file redraws the bars on each event.
 */
#include "viz/demos.h"
#include "viz/draw.h"
#include "algo/sort.h"
#include "common/rng.h"
#include "common/util.h"

#include <stdio.h>
#include <string.h>

#define BARS 28
#define ROWS 14
#define EOL (g_use_color ? "\x1b[K" : "")   /* clear rest of line */

typedef struct {
    int           *a;
    size_t         n;
    unsigned char  final[BARS];
    const char    *name;
    int            maxv;
} Anim;

static void draw_bars(const Anim *an, const SortCtx *c, SortEvent ev, size_t i, size_t j, int done)
{
    ui_cursor_home();
    printf("%s%s %s %s\n\n", C_BOLD, ui_c(COL_INVERSE), an->name, C_RESET);
    for (int row = ROWS; row >= 1; row--) {
        printf("  ");
        for (size_t k = 0; k < an->n; k++) {
            int height = (an->a[k] * ROWS + an->maxv - 1) / an->maxv;
            const char *col = "";
            if (done || an->final[k])                                     col = C_GREEN;
            if (!done && (k == i || k == j)) {
                if (ev == SORT_EV_COMPARE)                               col = C_YELLOW;
                else if (ev == SORT_EV_SWAP || ev == SORT_EV_WRITE)      col = C_RED;
            }
            if (height >= row) printf("%s%s%s%s ", col, ui_glyph(G_BLOCK), ui_glyph(G_BLOCK), C_RESET);
            else printf("   ");
        }
        printf("%s\n", EOL);
    }
    printf("  ");
    for (size_t k = 0; k < an->n; k++) printf("%s%2d%s ", C_GRAY, an->a[k], C_RESET);
    printf("%s\n\n", EOL);

    int ready = (i == (size_t)-1);           /* first frame, before any step */
    const char *what = done ? "done" : ready ? "ready"
                     : ev == SORT_EV_COMPARE ? "compare"
                     : ev == SORT_EV_SWAP ? "swap"
                     : ev == SORT_EV_WRITE ? "write" : "placed";
    printf("  comparisons: %s%-8llu%s writes: %s%-8llu%s  %s%-8s%s",
           C_YELLOW, c->compares, C_RESET, C_RED, c->writes, C_RESET, C_BOLD, what, C_RESET);
    if (!done && !ready) printf(" positions %zu, %zu", i, j);
    printf("%s\n  %syellow%s = comparing   %sred%s = writing   %sgreen%s = in final position%s\n",
           EOL, C_YELLOW, C_RESET, C_RED, C_RESET, C_GREEN, C_RESET, EOL);
    fflush(stdout);
}

static void on_event(SortCtx *c, SortEvent ev, size_t i, size_t j)
{
    Anim *an = c->user;
    if (ev == SORT_EV_FINAL) { if (i < BARS) an->final[i] = 1; return; }
    if (ev == SORT_EV_RANGE) return;                 /* only used by selection */
    if (g_anim_delay_ms == 0) return;
    draw_bars(an, c, ev, i, j, 0);
    ui_sleep_ms(g_anim_delay_ms);
}

/* Values 1..BARS in the chosen pattern (few-unique uses 6 heights). */
static void make_input(int *a, size_t n, Pattern p)
{
    pattern_fill(a, n, p);
    for (size_t k = 0; k < n; k++) a[k] = (a[k] - 1) / 4 + 1;       /* back to 1..n */
    if (p == PAT_FEW_UNIQUE)
        for (size_t k = 0; k < n; k++) a[k] = a[k] * (int)n / 10;
    for (size_t k = 0; k < n; k++) if (a[k] < 1) a[k] = 1;
}

static Pattern ask_pattern(void)
{
    static const char *const items[] = {
        "Random", "Already sorted", "Reversed", "Nearly sorted", "Few unique values"
    };
    int c = ui_menu("Input shape", "Many algorithms behave very differently depending on the input.",
                    items, 5);
    return c < 0 ? PAT_RANDOM : (Pattern)c;
}

static void animate(SortId id, Pattern p)
{
    const SortAlgo *alg = &SORT_ALGOS[id];
    int a[BARS];
    Anim an = { a, BARS, {0}, alg->name, BARS };
    make_input(a, BARS, p);

    SortCtx ctx = { 0, 0, on_event, &an };
    ui_clear();
    ui_cursor_visible(0);
    draw_bars(&an, &ctx, SORT_EV_COMPARE, (size_t)-1, (size_t)-1, 0);
    ui_sleep_ms(g_anim_delay_ms * 5);
    alg->fn(a, BARS, &ctx);
    draw_bars(&an, &ctx, SORT_EV_FINAL, 0, 0, 1);
    ui_cursor_visible(1);

    printf("\n  %s%s%s on %s input of %d items\n", C_BOLD, alg->name, C_RESET, pattern_name(p), BARS);
    printf("  best %s  |  average %s  |  worst %s  |  extra space %s  |  %s\n",
           alg->best, alg->average, alg->worst, alg->space, alg->stable ? "stable" : "not stable");
    printf("\n");
    ui_wrap(alg->note, 2);
    printf("  %scode: src/algo/sort.c, function %s()%s\n", C_GRAY, alg->function, C_RESET);
    ui_pause();
}

/* Run every algorithm on the same input (no animation) and compare work. */
static void race(Pattern p)
{
    static const size_t sizes[] = { 28, 1000, 10000 };
    ui_clear();
    ui_title("Work comparison", "same input for every algorithm; counts are exact, not timings");
    printf("  input: %s%s%s\n\n", C_BOLD, pattern_name(p), C_RESET);
    printf("  %-26s", "");
    for (int s = 0; s < 3; s++) {
        char label[24];
        snprintf(label, sizeof label, "--- n=%zu ---", sizes[s]);
        printf("%s%23s%s", C_BOLD, label, C_RESET);
    }
    printf("\n  %-26s", "algorithm");
    for (int s = 0; s < 3; s++) printf("  %10s %10s", "compares", "writes");
    printf("\n");
    ui_hr();

    int *base = xmalloc(10000 * sizeof *base), *work = xmalloc(10000 * sizeof *work);
    for (int id = 0; id < SORT_ID_COUNT; id++) {
        printf("  %-26s", SORT_ALGOS[id].name);
        for (int s = 0; s < 3; s++) {
            rng_seed(1234 + (uint64_t)s);
            pattern_fill(base, sizes[s], p);
            memcpy(work, base, sizes[s] * sizeof *work);
            SortCtx ctx = { 0, 0, NULL, NULL };
            SORT_ALGOS[id].fn(work, sizes[s], &ctx);
            printf("  %10llu %10llu", ctx.compares, ctx.writes);
        }
        printf("\n");
        fflush(stdout);
    }
    free(base);
    free(work);
    printf("\n");
    ui_wrap("Counting and radix sort make zero comparisons: they never ask 'is a < b?', which is "
            "how they beat the n log n lower bound that applies to comparison sorts. Watch how the "
            "O(n^2) algorithms explode between n=1000 and n=10000 (100x more work for 10x more "
            "data), and how sorted or few-unique input changes the picture. For actual timings use "
            "the benchmark menu.", 2);
    ui_pause();
}

void demo_sorting(void)
{
    const char *items[SORT_ID_COUNT + 4];
    int n = 0;
    items[n++] = "#Animate one algorithm";
    for (int i = 0; i < SORT_ID_COUNT; i++) items[n++] = SORT_ALGOS[i].name;
    items[n++] = "#Compare";
    items[n++] = "Count comparisons/writes for ALL algorithms (same input)";
    items[n++] = "Change animation speed";

    for (;;) {
        char subtitle[128];
        snprintf(subtitle, sizeof subtitle, "Code: src/algo/sort.c   Animation: %d ms per step",
                 g_anim_delay_ms);
        int choice = ui_menu("Sorting algorithms", subtitle, items, n);
        if (choice < 0) return;
        if (choice < SORT_ID_COUNT) {
            Pattern p = ask_pattern();
            rng_seed((uint64_t)choice * 7919 + 17);
            animate((SortId)choice, p);
        } else if (choice == SORT_ID_COUNT) {
            race(ask_pattern());
        } else {
            ask_anim_speed();
        }
    }
}
