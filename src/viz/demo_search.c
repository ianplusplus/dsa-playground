/*
 * demo_search.c - Step-by-step view of algo/search.c
 */
#include "viz/demos.h"
#include "viz/draw.h"
#include "algo/search.h"
#include "common/rng.h"

#include <stdio.h>
#include <string.h>

#define N 32

typedef struct { const int *a; int step; } ProbeView;

/* Called before each probe: redraw the array with lo / mid / hi markers. */
static void on_probe(size_t lo, size_t probe, size_t hi, void *user)
{
    ProbeView *pv = user;
    unsigned char colors[N] = {0};
    const char *marks[N] = {0};
    for (size_t i = 0; i < N; i++)
        colors[i] = (i < lo || i > hi) ? HL_GRAY : HL_NONE;   /* ruled out */
    colors[probe] = HL_YELLOW;
    marks[lo] = "lo";
    marks[hi] = (hi == lo) ? "lo/hi" : "hi";
    marks[probe] = (probe == lo || probe == hi) ? "*" : "^";

    pv->step++;
    printf("\n  %sprobe %d%s: look at a[%zu] = %d   (window %zu..%zu, %zu candidates left)\n",
           C_BOLD, pv->step, C_RESET, probe, pv->a[probe], lo, hi, hi - lo + 1);
    ArrayView v = { pv->a, N, N, NULL, colors, marks, 0 };
    array_draw(&v);
    ui_sleep_ms(g_anim_delay_ms * 4);
}

static void run_one(const char *name, long (*fn)(const int *, size_t, int, size_t *, ProbeFn, void *),
                    const int *a, int key)
{
    ui_clear();
    ui_title(name, "gray = ruled out, yellow = element being examined");
    ProbeView pv = { a, 0 };
    size_t probes;
    long idx = fn(a, N, key, &probes, on_probe, &pv);
    printf("\n  Result: %s%s%s after %s%zu%s probe(s).\n",
           idx >= 0 ? C_GREEN : C_RED, idx >= 0 ? "found" : "not found", C_RESET,
           C_BOLD, probes, C_RESET);
    ui_pause();
}

void demo_searching(void)
{
    int a[N];
    int skewed = 0;
    char status[600] = "Pick a key from the array, e.g. 'bin 61'. Then 'skew' and compare "
                       "interpolation search on uniform vs skewed data.";
    Cmd cmd;

    for (;;) {
        for (int i = 0; i < N; i++)
            a[i] = skewed ? i + (1 << (i / 2)) : 4 * i + 1;    /* sorted either way */

        ui_clear();
        ui_title("Searching a sorted array", "linear vs binary vs interpolation   (src/algo/search.c)");
        printf("  data: %s%s%s\n\n", C_BOLD, skewed ? "SKEWED (values roughly double every 2 slots)"
                                                    : "UNIFORM (evenly spaced values)", C_RESET);
        ArrayView v = { a, N, N, NULL, NULL, NULL, 1 };
        array_draw(&v);

        demo_prompt(&cmd, status,
                    "lin <key> | bin <key> | interp <key> | all <key> (probe counts) | skew | speed");
        int key;
        if (cmd_is(&cmd, "q")) break;
        else if (cmd_is(&cmd, "?")) {
            ui_clear();
            ui_title("Searching", "src/algo/search.c");
            ui_wrap("LINEAR search checks every element: O(n), but it works on unsorted data.\n\n"
                    "BINARY search needs sorted data. It looks at the middle and throws away the half "
                    "that cannot contain the key, so 1,000,000 items need at most 20 probes: O(log n).\n\n"
                    "INTERPOLATION search also needs sorted data, but guesses the position from the "
                    "values, like opening a dictionary near the back for 'W'. On evenly spread values "
                    "it needs only O(log log n) probes; on skewed values its guesses are poor and it "
                    "can degrade to O(n).\n\nUse binary search by default; it is robust. Hash tables "
                    "(O(1)) beat all three for pure membership tests, but cannot answer 'what is the "
                    "nearest value to X?' which binary search can.", 2);
            ui_pause();
        }
        else if (cmd_is(&cmd, "lin") && cmd_int(&cmd, 1, &key)) {
            run_one("Linear search", search_linear, a, key);
        } else if (cmd_is(&cmd, "bin") && cmd_int(&cmd, 1, &key)) {
            run_one("Binary search", search_binary, a, key);
        } else if (cmd_is(&cmd, "interp") && cmd_int(&cmd, 1, &key)) {
            run_one("Interpolation search", search_interpolation, a, key);
        } else if (cmd_is(&cmd, "all") && cmd_int(&cmd, 1, &key)) {
            size_t pl, pb, pi;
            long r = search_linear(a, N, key, &pl, NULL, NULL);
            search_binary(a, N, key, &pb, NULL, NULL);
            search_interpolation(a, N, key, &pi, NULL, NULL);
            snprintf(status, sizeof status, "key %d (%s): linear %zu probe(s), binary %zu, "
                     "interpolation %zu. For 1,000,000 items binary would need at most 20.",
                     key, r >= 0 ? "present" : "absent", pl, pb, pi);
        } else if (cmd_is(&cmd, "skew")) {
            skewed = !skewed;
            snprintf(status, sizeof status, skewed
                     ? "Skewed data: values crowd together at the start and explode at the end. "
                       "Try 'all 1045', then 'interp 1045' and watch interpolation guess badly."
                     : "Uniform data: interpolation guesses are nearly perfect. Try 'all 97'.");
        } else if (cmd_is(&cmd, "speed")) {
            ask_anim_speed();
        } else {
            snprintf(status, sizeof status, "Unknown command or missing key.");
        }
    }
}
