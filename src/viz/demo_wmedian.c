/*
 * demo_wmedian.c - Weighted median: an animated search (algo/weighted_median.c)
 * and the "where should the shop go?" facility-location view.
 */
#include "viz/demos.h"
#include "viz/draw.h"
#include "algo/weighted_median.h"
#include "common/rng.h"
#include "common/util.h"

#include <stdio.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Animated weighted quickselect                                      */
/* ------------------------------------------------------------------ */

#define N_ITEMS 14
#define LINE_W  72

typedef struct { const char *rule_name; int rounds; } WAnim;

/* Column on the weight line where cumulative weight w ends. */
static int col_of(long long w, long long total) { return (int)((w * LINE_W + total / 2) / total); }

static void segment(long long from, long long to, long long total, const char *color, int glyph)
{
    printf("%s", color);
    for (int c = col_of(from, total); c < col_of(to, total); c++) printf("%s", ui_glyph(glyph));
    printf("%s", C_RESET);
}

/* All weight laid out in value order: below | in play (split by pivot) | above. */
static void weight_line(const WMedianState *s)
{
    long long in_play = 0;
    for (size_t i = s->lo; i <= s->hi && s->phase != WM_DONE; i++) in_play += s->items[i].weight;
    long long above_start = s->below + in_play;

    printf("  %sall weight, in value order%s (total %lld; the weighted median is where the "
           "running total reaches %lld)\n  ", C_BOLD, C_RESET, s->total, s->target);
    if (s->phase != WM_DONE) segment(0, s->below, s->total, C_BLUE, G_BLOCK);
    if (s->phase == WM_PARTITIONED) {
        long long a = s->below + s->w_less, b = a + s->w_equal;
        segment(s->below, a, s->total, C_CYAN, G_BLOCK);
        segment(a, b, s->total, C_YELLOW, G_BLOCK);
        segment(b, above_start, s->total, "", G_BLOCK);
    } else if (s->phase == WM_DONE) {
        long long smaller = 0, same = 0;              /* weight below / at the answer */
        for (size_t i = 0; i < s->n; i++) {
            if (s->items[i].value < s->answer) smaller += s->items[i].weight;
            else if (s->items[i].value == s->answer) same += s->items[i].weight;
        }
                segment(0, smaller, s->total, C_BLUE, G_BLOCK);
        segment(smaller, smaller + same, s->total, C_GREEN, G_BLOCK);
        segment(smaller + same, s->total, s->total, C_GRAY, G_DOT);
    } else {
        segment(s->below, above_start, s->total, "", G_BLOCK);
    }
    if (s->phase != WM_DONE) segment(above_start, s->total, s->total, C_GRAY, G_DOT);
    printf("\n  %*s%s^ half%s\n", col_of(s->target, s->total) - 1, "", C_MAGENTA, C_RESET);
    printf("  %sblue%s = known to be below   ", C_BLUE, C_RESET);
    if (s->phase == WM_DONE)
        printf("%sgreen%s = the weighted median's own weight   ", C_GREEN, C_RESET);
    else if (s->phase == WM_PARTITIONED)
        printf("%scyan%s = < pivot   %syellow%s = == pivot   white = > pivot   ",
               C_CYAN, C_RESET, C_YELLOW, C_RESET);
    else
        printf("white = still in play   ");
    printf("%sdots%s = known to be above\n", C_GRAY, C_RESET);
}

static void on_state(const WMedianState *s, void *user)
{
    WAnim *an = user;
    if (s->phase == WM_PARTITIONED) an->rounds++;
    if (g_anim_delay_ms == 0 && s->phase != WM_DONE) return;

    ui_clear();
    ui_title("Weighted median", an->rule_name);
    weight_line(s);

    /* the items themselves, in their current array order */
    int values[N_ITEMS];
    unsigned char colors[N_ITEMS];
    char wbuf[N_ITEMS][8];
    const char *marks[N_ITEMS];
    for (size_t i = 0; i < s->n; i++) {
        values[i] = s->items[i].value;
        snprintf(wbuf[i], sizeof wbuf[i], "w%d", s->items[i].weight);
        marks[i] = wbuf[i];
        int in_play = i >= s->lo && i <= s->hi;
        colors[i] = !in_play ? HL_GRAY
                  : s->phase == WM_DONE ? HL_GREEN
                  : s->phase == WM_PARTITIONED && i >= s->eq_lo && i <= s->eq_hi ? HL_YELLOW
                  : s->phase == WM_PARTITIONED && i < s->eq_lo ? HL_CYAN : HL_NONE;
    }
    printf("\n  %sthe items%s (value in the box, weight underneath; array order, never sorted)\n",
           C_BOLD, C_RESET);
    ArrayView av = { values, s->n, s->n, NULL, colors, marks, 1 };
    array_draw(&av);
    printf("\n");

    char msg[512];
    if (s->phase == WM_ROUND_START) {
        snprintf(msg, sizeof msg, "Items %zu..%zu are still in play. Weight already known to be "
                 "below them: %lld. We need the running total to reach %lld.", s->lo, s->hi,
                 s->below, s->target);
    } else if (s->phase == WM_PARTITIONED) {
        long long reach_less = s->below + s->w_less, reach_eq = reach_less + s->w_equal;
        if (reach_less >= s->target)
            snprintf(msg, sizeof msg, "Pivot %d. below + (< pivot) = %lld + %lld = %lld, which "
                     "already reaches %lld: the answer is among the SMALLER values. Discard the "
                     "rest.", s->pivot, s->below, s->w_less, reach_less, s->target);
        else if (reach_eq >= s->target)
            snprintf(msg, sizeof msg, "Pivot %d. Smaller values bring the total to %lld (< %lld), "
                     "and adding the pivot's own weight %lld reaches %lld: the pivot IS the weighted "
                     "median.", s->pivot, reach_less, s->target, s->w_equal, reach_eq);
        else
            snprintf(msg, sizeof msg, "Pivot %d. Even with the pivot the total only reaches %lld "
                     "(< %lld): the answer is among the LARGER values. Their weight %lld moves into "
                     "'below'.", s->pivot, reach_eq, s->target, reach_eq);
    } else {
        snprintf(msg, sizeof msg, "Weighted median = %d, found after %d partitioning round(s), "
                 "without ever sorting the items.", s->answer, an->rounds);
    }
    printf("  %s>>%s ", C_MAGENTA, C_RESET);
    ui_wrap_hang(msg, 5);
    ui_sleep_ms(g_anim_delay_ms * 25);
}

static void make_items(WeightedItem *items, size_t n, int sorted)
{
    int vals[60];
    for (int i = 0; i < 60; i++) vals[i] = i + 1;
    rng_shuffle(vals, 60);
    for (size_t i = 0; i < n; i++) {
        items[i].value = vals[i];
        items[i].weight = rng_range(1, 6);
    }
    items[rng_next() % n].weight = 20;                 /* one heavyweight */
    if (sorted)                                        /* insertion sort by value */
        for (size_t i = 1; i < n; i++) {
            WeightedItem key = items[i];
            size_t j = i;
            while (j > 0 && items[j - 1].value > key.value) { items[j] = items[j - 1]; j--; }
            items[j] = key;
        }
}

void demo_wmedian_animate(int pivot_rule, int sorted)
{
    static const char *names[] = {
        "weighted quickselect, naive pivot (last item)   src/algo/weighted_median.c",
        "weighted quickselect, median-of-3 pivot   src/algo/weighted_median.c",
        "weighted quickselect, median-of-medians pivot   src/algo/weighted_median.c",
    };
    WeightedItem items[N_ITEMS], copy[N_ITEMS];
    make_items(items, N_ITEMS, sorted);
    memcpy(copy, items, sizeof copy);

    WAnim an = { names[pivot_rule], 0 };
    int answer = wmedian_select(items, N_ITEMS, (WMedianPivot)pivot_rule, on_state, &an);
    int check = wmedian_sort_scan(copy, N_ITEMS);      /* now sorted by value */

    printf("\n  %sCheck by sorting%s: value  ", C_BOLD, C_RESET);
    long long run = 0, total = 0;
    for (int i = 0; i < N_ITEMS; i++) total += copy[i].weight;
    for (int i = 0; i < N_ITEMS; i++) printf("%4d", copy[i].value);
    printf("\n                    running  ");
    for (int i = 0; i < N_ITEMS; i++) {
        run += copy[i].weight;
        int first = 2 * run >= total && 2 * (run - copy[i].weight) < total;
        printf("%s%4lld%s", first ? C_GREEN : "", run, C_RESET);
    }
    printf("\n  The running total first reaches half (%lld of %lld) at value %s%d%s %s\n",
           (total + 1) / 2, total, C_GREEN, check, C_RESET, check == answer ? "(matches)" : "(MISMATCH!)");
    ui_pause();
}

/* ------------------------------------------------------------------ */
/* Where should the shop go?                                          */
/* ------------------------------------------------------------------ */

#define ROAD   61         /* positions 0..60 */
#define CHART  10
#define MAX_HOUSES 30

static int plain_median(const WeightedItem *h, size_t n)
{
    int pos[MAX_HOUSES];
    for (size_t i = 0; i < n; i++) pos[i] = h[i].value;
    for (size_t i = 1; i < n; i++) {
        int key = pos[i];
        size_t j = i;
        while (j > 0 && pos[j - 1] > key) { pos[j] = pos[j - 1]; j--; }
        pos[j] = key;
    }
    return pos[(n - 1) / 2];
}

static void draw_town(const WeightedItem *h, size_t n, int wmed, int med, int mean)
{
    long long cost[ROAD], lo = -1, hi = 0;
    for (int x = 0; x < ROAD; x++) {
        cost[x] = wmedian_cost(h, n, x);
        if (lo < 0 || cost[x] < lo) lo = cost[x];
        if (cost[x] > hi) hi = cost[x];
    }
    printf("  %stotal walking distance if the shop is at position x%s (lower is better)\n",
           C_BOLD, C_RESET);
    for (int row = CHART; row >= 1; row--) {
        printf("  %s%s%s", C_GRAY, ui_glyph(G_V), C_RESET);
        for (int x = 0; x < ROAD; x++) {
            int height = hi == lo ? 1 : 1 + (int)((cost[x] - lo) * (CHART - 1) / (hi - lo));
            const char *col = cost[x] == lo ? C_GREEN : C_CYAN;
            printf("%s%s%s", col, height >= row ? ui_glyph(G_BLOCK) : " ", C_RESET);
        }
        printf("\n");
    }
    /* the road, with residents per position */
    int people[ROAD] = {0};
    for (size_t i = 0; i < n; i++) people[h[i].value] += h[i].weight;
    printf("  %s%s", C_GRAY, ui_glyph(G_BL));
    for (int x = 0; x < ROAD; x++) printf("%s", ui_glyph(G_H));
    printf("%s\n   ", C_RESET);
    for (int x = 0; x < ROAD; x++) {
        if (!people[x]) printf(" ");
        else if (people[x] < 10) printf("%s%d%s", C_BOLD, people[x], C_RESET);
        else printf("%s%s#%s", C_BOLD, C_RED, C_RESET);
    }
    printf("   %s<- residents (# = 10 or more)%s\n   ", C_GRAY, C_RESET);
    for (int x = 0; x < ROAD; x++) {
        if (x == wmed)      printf("%sW%s", C_GREEN, C_RESET);
        else if (x == med)  printf("%sm%s", C_YELLOW, C_RESET);
        else if (x == mean) printf("%sA%s", C_MAGENTA, C_RESET);
        else printf(" ");
    }
    printf("\n   ");
    for (int x = 0; x <= 60; x += 10) printf("%-10d", x);
    printf("\n\n");

    long long cw = wmedian_cost(h, n, wmed), cm = wmedian_cost(h, n, med), ca = wmedian_cost(h, n, mean);
    printf("  %sW%s weighted median  x = %2d   total walking %6lld   %sthe minimum%s\n",
           C_GREEN, C_RESET, wmed, cw, C_GREEN, C_RESET);
    printf("  %sm%s plain median     x = %2d   total walking %6lld   +%.0f%%   (ignores how many live in each house)\n",
           C_YELLOW, C_RESET, med, cm, cw ? 100.0 * (double)(cm - cw) / (double)cw : 0.0);
    printf("  %sA%s weighted mean    x = %2d   total walking %6lld   +%.0f%%   (minimizes SQUARED distance instead)\n",
           C_MAGENTA, C_RESET, mean, ca, cw ? 100.0 * (double)(ca - cw) / (double)cw : 0.0);
}

static void town_defaults(WeightedItem *h, size_t *n)
{
    static const WeightedItem start[] = {
        {3, 2}, {8, 1}, {12, 3}, {20, 2}, {27, 1}, {33, 2}, {41, 1}, {47, 2}, {55, 12}
    };
    *n = sizeof start / sizeof start[0];
    memcpy(h, start, sizeof start);
}

void demo_wmedian_town(void)
{
    WeightedItem houses[MAX_HOUSES];
    size_t n;
    town_defaults(houses, &n);
    char status[400] = "The apartment block at 55 houses 12 people. Try 'del 55' or 'add 55 30' and "
                       "watch W jump, or 'add 5 9' to pull it left.";
    Cmd cmd;

    for (;;) {
        ui_clear();
        ui_title("Where should the shop go?", "houses along a road: position = value, residents = weight");
        if (n == 0) {
            printf("  %s(no houses: 'add <position> <residents>' or 'reset')%s\n", C_GRAY, C_RESET);
        } else {
            WeightedItem work[MAX_HOUSES];
            memcpy(work, houses, n * sizeof *houses);
            int wmed = wmedian_select(work, n, WM_PIVOT_MEDIAN3, NULL, NULL);
            long long sum = 0, w = 0;
            for (size_t i = 0; i < n; i++) { sum += (long long)houses[i].value * houses[i].weight; w += houses[i].weight; }
            draw_town(houses, n, wmed, plain_median(houses, n), (int)((sum + w / 2) / w));
        }
        demo_prompt(&cmd, status, "add <pos 0-60> <residents> | del <pos> | rand | reset");
        int pos, people;
        if (cmd_is(&cmd, "q")) break;
        else if (cmd_is(&cmd, "?")) {
            ui_clear();
            ui_title("Why the weighted median?", "src/algo/weighted_median.c");
            ui_wrap("Moving the shop one step to the right brings it one step closer to everyone "
                    "living to its right and one step further from everyone to its left. So the "
                    "total walking distance drops while more people live to the right, and rises "
                    "once more people live to the left. It is lowest exactly where the residents "
                    "balance: the weighted median.\n\nThe weighted mean balances a different "
                    "quantity (it minimizes squared distances), so a single far-away, heavy house "
                    "pulls the mean much further than it pulls the median. That robustness is why "
                    "weighted medians are used to combine noisy measurements.", 2);
            ui_pause();
        } else if (cmd_is(&cmd, "add") && cmd_int(&cmd, 1, &pos) && cmd_int(&cmd, 2, &people) &&
                   pos >= 0 && pos <= 60 && people >= 1 && people <= 99) {
            if (n == MAX_HOUSES) snprintf(status, sizeof status, "The road is full (%d houses).", MAX_HOUSES);
            else {
                houses[n].value = pos;
                houses[n].weight = people;
                n++;
                snprintf(status, sizeof status, "Added %d resident(s) at position %d.", people, pos);
            }
        } else if (cmd_is(&cmd, "del") && cmd_int(&cmd, 1, &pos)) {
            size_t kept = 0;
            for (size_t i = 0; i < n; i++) if (houses[i].value != pos) houses[kept++] = houses[i];
            snprintf(status, sizeof status, kept < n ? "Removed the house(s) at %d." : "No house at %d.", pos);
            n = kept;
        } else if (cmd_is(&cmd, "rand")) {
            n = (size_t)rng_range(5, 12);
            for (size_t i = 0; i < n; i++) {
                houses[i].value = rng_range(0, 60);
                houses[i].weight = rng_range(1, 8);
            }
            snprintf(status, sizeof status, "A random town of %zu houses.", n);
        } else if (cmd_is(&cmd, "reset")) {
            town_defaults(houses, &n);
            snprintf(status, sizeof status, "Back to the starting town.");
        } else {
            snprintf(status, sizeof status, "Use: add <0-60> <1-99>, del <position>, rand, reset.");
        }
    }
}
