/*
 * bench.h - Benchmark harness: time several "contenders" doing the same
 * job at growing input sizes, then print a scaling table, a growth
 * estimate, a bar chart, and optionally save CSV.
 */
#ifndef BENCH_H
#define BENCH_H

#include <stddef.h>
#include "common/rng.h"

typedef struct {
    size_t     n;
    const int *keys;      /* n keys shaped by `pattern` (distinct unless few-unique) */
    const int *queries;   /* the same keys, shuffled: every query is a hit           */
    Pattern    pattern;
} BenchInput;

/* A contender builds whatever it needs, times ONLY the operation being
 * compared, cleans up, and returns the elapsed seconds. `arg` lets one
 * function serve several contenders (e.g. which sorting algorithm). */
typedef double (*BenchFn)(const BenchInput *in, int arg);

typedef struct {
    const char *name;
    BenchFn     fn;
    int         arg;
    const char *theory;     /* expected cost per operation, e.g. "O(log n)" */
} Contender;

#define MAX_CONTENDERS 12

typedef struct {
    const char *name;             /* short menu label           */
    const char *what;             /* exactly what gets timed    */
    int         uses_pattern;     /* does input shape matter?   */
    Contender   contenders[MAX_CONTENDERS];   /* ends with { NULL } */
} Operation;

extern const Operation BENCH_OPS[];
extern const int       BENCH_OP_COUNT;
extern volatile long long g_bench_sink;   /* stops the compiler deleting work */

int operation_contender_count(const Operation *op);

#define MAX_SIZES 10

typedef struct {
    const char      *id;          /* short slug, used in the CSV        */
    const char      *title;
    const char      *lesson;      /* takeaway printed after the results */
    const Operation *op;
    Pattern          pattern;
    int              chosen[MAX_CONTENDERS];   /* indices into op->contenders */
    int              nchosen;
    size_t           sizes[MAX_SIZES];
    int              nsizes;
    double           budget;      /* skip a run predicted to take longer (s) */
    int              interactive; /* prompt for CSV + pause at the end       */
    int              auto_csv;    /* always append results to the CSV        */
} BenchPlan;

void bench_run(const BenchPlan *plan);

/* Menus (bench_menu.c) */
void bench_presets_menu(void);
void bench_custom_menu(void);
void bench_run_all_presets(int full);

#define BENCH_CSV_FILE "bench_results.csv"

#endif
