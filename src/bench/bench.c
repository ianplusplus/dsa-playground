/*
 * bench.c - The timing harness and the report it prints.
 *
 * HOW A MEASUREMENT WORKS
 *   For each input size n we generate the same deterministic data for
 *   every contender.  Each contender times only the operation under test
 *   (setup and cleanup are excluded) and we keep the best of a few runs,
 *   which filters out noise from the OS and other programs.
 *
 * SKIPPING HOPELESS RUNS
 *   An O(n^2) contender at n = 1,000,000 could take hours.  From the two
 *   previous sizes we estimate the growth exponent e (time ~ n^e) and
 *   predict the next time.  If the prediction exceeds the budget we skip
 *   it and print the estimate instead, which is itself a lesson.
 *
 * READING THE GROWTH COLUMN
 *   We time n operations in total, so:
 *     ~ x10 per 10x n   (n^1)    -> each operation is O(1)
 *     ~ x12 per 10x n   (n^1.1)  -> each operation is O(log n)
 *     ~ x100 per 10x n  (n^2)    -> each operation is O(n)
 *   Real hardware adds noise: cache misses grow as data outgrows the CPU
 *   caches, so even O(1) work can look slightly super-linear.
 */
#include "bench/bench.h"
#include "common/timer.h"
#include "common/ui.h"
#include "common/util.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

enum { ST_NOT_RUN, ST_OK, ST_SKIPPED };

typedef struct {
    double seconds[MAX_CONTENDERS][MAX_SIZES];
    double estimate[MAX_CONTENDERS][MAX_SIZES];
    int    state[MAX_CONTENDERS][MAX_SIZES];
} Results;

/* Best of several runs; stop early once we have spent ~0.3 s of wall time. */
static double measure(const Contender *c, const BenchInput *in)
{
    double best = 1e30, wall = 0;
    int runs = 0;
    do {
        double w0 = timer_now();
        double t = c->fn(in, c->arg);
        wall += timer_now() - w0;
        if (t < best) best = t;
        runs++;
    } while (runs < 5 && wall < 0.3);
    return best;
}

/* Exponent e in time ~ n^e from the last two successful sizes before s. */
static int last_two_ok(const Results *r, int c, int s, int *i1, int *i2)
{
    *i1 = *i2 = -1;
    for (int k = s - 1; k >= 0; k--) {
        if (r->state[c][k] != ST_OK) continue;
        if (*i1 < 0) *i1 = k;
        else { *i2 = k; break; }
    }
    return *i1 >= 0;
}

static double exponent_between(double t1, double t2, size_t n1, size_t n2)
{
    if (t1 <= 0 || t2 <= 0 || n1 == n2) return 1.0;
    return log(t2 / t1) / log((double)n2 / (double)n1);
}

static double predict(const Results *r, const BenchPlan *p, int c, int s)
{
    int i1, i2;
    if (!last_two_ok(r, c, s, &i1, &i2)) return 0;
    double e = 2.0;                                    /* pessimistic default */
    if (i2 >= 0) {
        e = exponent_between(r->seconds[c][i2], r->seconds[c][i1], p->sizes[i2], p->sizes[i1]);
        if (e < 1.0) e = 1.0;
        if (e > 2.5) e = 2.5;
    }
    return r->seconds[c][i1] * pow((double)p->sizes[s] / (double)p->sizes[i1], e);
}

static void print_time_cell(const Results *r, int c, int s, int width)
{
    char buf[32];
    if (r->state[c][s] == ST_OK) {
        timer_format(r->seconds[c][s], buf, sizeof buf);
        printf("%*s", width, buf);
    } else if (r->state[c][s] == ST_SKIPPED) {
        char est[24];
        timer_format(r->estimate[c][s], est, sizeof est);
        snprintf(buf, sizeof buf, "~%s", est);
        printf("%s%*s%s", C_RED, width, buf, C_RESET);
    } else {
        printf("%*s", width, "-");
    }
}

static void growth_label(const Results *r, const BenchPlan *p, int c, char *buf, size_t size)
{
    int i1, i2;
    if (!last_two_ok(r, c, p->nsizes, &i1, &i2) || i2 < 0) {
        snprintf(buf, size, "-");
        return;
    }
    double ratio_t = r->seconds[c][i1] / r->seconds[c][i2];
    double ratio_n = (double)p->sizes[i1] / (double)p->sizes[i2];
    double e = exponent_between(r->seconds[c][i2], r->seconds[c][i1], p->sizes[i2], p->sizes[i1]);
    snprintf(buf, size, "x%.0f per x%.0f n  (~n^%.2f)", ratio_t, ratio_n, e);
}

static void print_header(const BenchPlan *p)
{
    char sizes[128] = "";
    size_t len = 0;
    for (int s = 0; s < p->nsizes; s++) {
        char buf[16];
        format_count(p->sizes[s], buf, sizeof buf);
        len += (size_t)snprintf(sizes + len, sizeof sizes - len, "%s%s", s ? ", " : "", buf);
    }
    printf("%s%s %s %s\n\n", C_BOLD, ui_c(COL_INVERSE), p->title, C_RESET);
    printf("  %stimed:%s   ", C_BOLD, C_RESET);
    ui_wrap_hang(p->op->what, 11);
    if (p->op->uses_pattern)
        printf("  %sinput:%s   %s keys\n", C_BOLD, C_RESET, pattern_name(p->pattern));
    printf("  %ssizes:%s   n = %s   (runs predicted to exceed %.0f s are skipped)\n\n",
           C_BOLD, C_RESET, sizes, p->budget);
}

static void print_table(const Results *r, const BenchPlan *p)
{
    const int name_w = 28, theory_w = 14, col_w = 11;
    printf("\n  %s%-*s %-*s", C_BOLD, name_w, "contender", theory_w, "per op");
    for (int s = 0; s < p->nsizes; s++) {
        char buf[16];
        format_count(p->sizes[s], buf, sizeof buf);
        char head[20];
        snprintf(head, sizeof head, "n=%s", buf);
        printf("%*s", col_w, head);
    }
    printf("   growth (last two sizes)%s\n", C_RESET);
    ui_hr();
    for (int i = 0; i < p->nchosen; i++) {
        const Contender *c = &p->op->contenders[p->chosen[i]];
        printf("  %-*.*s %s%-*s%s", name_w, name_w, c->name, C_CYAN, theory_w, c->theory, C_RESET);
        for (int s = 0; s < p->nsizes; s++) print_time_cell(r, i, s, col_w);
        char g[64];
        growth_label(r, p, i, g, sizeof g);
        printf("   %s%s%s\n", C_GRAY, g, C_RESET);
    }
    printf("  %s(red ~values are estimates for runs that were skipped as too slow)%s\n",
           C_GRAY, C_RESET);
}

static void print_chart(const Results *r, const BenchPlan *p)
{
    /* largest size where at least two contenders finished (or one, if alone) */
    int s_pick = -1;
    for (int s = p->nsizes - 1; s >= 0 && s_pick < 0; s--) {
        int ok = 0;
        for (int i = 0; i < p->nchosen; i++) ok += r->state[i][s] == ST_OK;
        if (ok >= 2 || (ok == 1 && p->nchosen == 1)) s_pick = s;
    }
    if (s_pick < 0 || p->nchosen < 1) return;

    int order[MAX_CONTENDERS] = {0}, k = 0;
    for (int i = 0; i < p->nchosen; i++) order[k++] = i;
    for (int a = 0; a < k; a++)                      /* sort: fastest first, skipped last */
        for (int b = a + 1; b < k; b++) {
            double ta = r->state[order[a]][s_pick] == ST_OK ? r->seconds[order[a]][s_pick] : 1e30;
            double tb = r->state[order[b]][s_pick] == ST_OK ? r->seconds[order[b]][s_pick] : 1e30;
            if (tb < ta) { int t = order[a]; order[a] = order[b]; order[b] = t; }
        }

    double tmin = r->seconds[order[0]][s_pick], tmax = tmin;
    for (int i = 0; i < k; i++)
        if (r->state[order[i]][s_pick] == ST_OK && r->seconds[order[i]][s_pick] > tmax)
            tmax = r->seconds[order[i]][s_pick];
    int use_log = tmax / tmin > 20.0;

    char nbuf[16];
    format_count(p->sizes[s_pick], nbuf, sizeof nbuf);
    printf("\n  %sAt n = %s%s  %s(bar length: %s)%s\n\n", C_BOLD, nbuf, C_RESET, C_GRAY,
           use_log ? "log scale, because the gaps are huge" : "linear scale", C_RESET);

    const int bar_max = 36;
    for (int i = 0; i < k; i++) {
        int c = order[i];
        const char *name = p->op->contenders[p->chosen[c]].name;
        printf("  %-28.28s ", name);
        if (r->state[c][s_pick] != ST_OK) {
            char est[24];
            timer_format(r->estimate[c][s_pick], est, sizeof est);
            printf("%sskipped: estimated %s%s\n", C_RED, est, C_RESET);
            continue;
        }
        double t = r->seconds[c][s_pick];
        int len = use_log ? 1 + (int)((bar_max - 1) * log(t / tmin) / log(tmax / tmin))
                          : (int)(bar_max * t / tmax);
        if (len < 1) len = 1;
        const char *col = i == 0 ? C_GREEN : (t / tmin > 10 ? C_RED : C_YELLOW);
        printf("%s", col);
        for (int b = 0; b < len; b++) printf("%s", ui_glyph(G_BLOCK));
        char tb[24];
        timer_format(t, tb, sizeof tb);
        double per_op_ns = t * 1e9 / (double)p->sizes[s_pick];
        printf("%s %*s %s", C_RESET, bar_max - len + 9, tb, C_GRAY);
        if (per_op_ns < 1000) printf("(%5.1f ns/op)", per_op_ns);
        else printf("(%5.1f us/op)", per_op_ns / 1000);
        if (i == 0) printf("%s  %sfastest%s\n", C_RESET, C_GREEN, C_RESET);
        else printf("%s  %.1fx slower\n", C_RESET, t / tmin);
    }
}

static void save_csv(const Results *r, const BenchPlan *p)
{
    FILE *probe = fopen(BENCH_CSV_FILE, "r");
    int exists = probe != NULL;
    if (probe) fclose(probe);

    FILE *f = fopen(BENCH_CSV_FILE, "a");
    if (!f) { printf("  could not open %s for writing\n", BENCH_CSV_FILE); return; }
    if (!exists)
        fprintf(f, "timestamp,scenario,operation,pattern,contender,n,seconds,ns_per_op,status\n");

    char stamp[32];
    time_t now = time(NULL);
    strftime(stamp, sizeof stamp, "%Y-%m-%dT%H:%M:%S", localtime(&now));
    for (int i = 0; i < p->nchosen; i++) {
        const Contender *c = &p->op->contenders[p->chosen[i]];
        for (int s = 0; s < p->nsizes; s++) {
            int st = r->state[i][s];
            double sec = st == ST_OK ? r->seconds[i][s] : st == ST_SKIPPED ? r->estimate[i][s] : 0;
            fprintf(f, "%s,%s,\"%s\",%s,\"%s\",%zu,%.9f,%.3f,%s\n", stamp, p->id, p->op->name,
                    p->op->uses_pattern ? pattern_name(p->pattern) : "n/a", c->name, p->sizes[s],
                    sec, sec * 1e9 / (double)p->sizes[s],
                    st == ST_OK ? "measured" : st == ST_SKIPPED ? "skipped_estimate" : "not_run");
        }
    }
    fclose(f);
    printf("  %sappended %d rows to %s (in the folder you ran the program from)%s\n", C_GREEN,
           p->nchosen * p->nsizes, BENCH_CSV_FILE, C_RESET);
}

void bench_run(const BenchPlan *p)
{
    Results *r = xcalloc(1, sizeof *r);
    if (p->interactive) ui_clear();
    print_header(p);

    for (int s = 0; s < p->nsizes; s++) {
        size_t n = p->sizes[s];
        int *keys = xmalloc(n * sizeof *keys), *queries = xmalloc(n * sizeof *queries);
        rng_seed(0xC0FFEE + n);
        pattern_fill(keys, n, p->pattern);
        memcpy(queries, keys, n * sizeof *keys);
        rng_shuffle(queries, n);
        BenchInput in = { n, keys, queries, p->pattern };

        char nbuf[16];
        format_count(n, nbuf, sizeof nbuf);
        printf("  %sn = %s%s\n", C_BOLD, nbuf, C_RESET);
        for (int i = 0; i < p->nchosen; i++) {
            const Contender *c = &p->op->contenders[p->chosen[i]];
            printf("    %-28s ", c->name);
            fflush(stdout);
            if (s > 0 && r->state[i][s - 1] == ST_SKIPPED) {
                r->state[i][s] = ST_SKIPPED;
                r->estimate[i][s] = r->estimate[i][s - 1] *
                                    pow((double)n / (double)p->sizes[s - 1], 2.0);
                printf("%sskipped%s\n", C_GRAY, C_RESET);
                continue;
            }
            double est = predict(r, p, i, s);
            if (est > p->budget) {
                r->state[i][s] = ST_SKIPPED;
                r->estimate[i][s] = est;
                char eb[24];
                timer_format(est, eb, sizeof eb);
                printf("%sskipped (estimated %s)%s\n", C_RED, eb, C_RESET);
                continue;
            }
            r->seconds[i][s] = measure(c, &in);
            r->state[i][s] = ST_OK;
            char tb[24];
            timer_format(r->seconds[i][s], tb, sizeof tb);
            printf("%s\n", tb);
        }
        free(keys);
        free(queries);
    }

    print_table(r, p);
    print_chart(r, p);
    if (p->lesson && *p->lesson) {
        printf("\n  %sLesson%s\n", C_BOLD, C_RESET);
        ui_wrap(p->lesson, 2);
    }
    printf("\n");
    if (p->auto_csv) save_csv(r, p);
    else if (p->interactive && ui_ask_yes_no("  Append these results to " BENCH_CSV_FILE "?", 0))
        save_csv(r, p);
    if (p->interactive) ui_pause();
    free(r);
}
