/*
 * main.c - Entry point and top-level menu of the DSA playground.
 *
 *   ./dsa                 interactive playground
 *   ./dsa --no-color      disable ANSI colors (also honours NO_COLOR)
 *   ./dsa --ascii         plain ASCII instead of Unicode line drawing
 *   ./dsa --bench-all     run every benchmark lesson (quick sizes) and
 *                         append the results to bench_results.csv
 *   ./dsa --bench-all-full    same, including n = 1,000,000
 */
#include "bench/bench.h"
#include "common/rng.h"
#include "common/ui.h"
#include "viz/demos.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void usage(const char *prog)
{
    printf("usage: %s [--no-color] [--ascii] [--bench-all | --bench-all-full]\n", prog);
}

int main(int argc, char **argv)
{
    int bench_all = 0, bench_full = 0;
    if (getenv("NO_COLOR") || !isatty(STDOUT_FILENO)) g_use_color = 0;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--no-color"))            g_use_color = 0;
        else if (!strcmp(argv[i], "--color"))          g_use_color = 1;
        else if (!strcmp(argv[i], "--ascii"))          g_use_ascii = 1;
        else if (!strcmp(argv[i], "--bench-all"))      bench_all = 1;
        else if (!strcmp(argv[i], "--bench-all-full")) bench_all = bench_full = 1;
        else { usage(argv[0]); return !!strcmp(argv[i], "--help") && strcmp(argv[i], "-h"); }
    }
    rng_seed(20240601);

    if (bench_all) {
        bench_run_all_presets(bench_full);
        return 0;
    }

    static const char *const items[] = {
        "#Data structures  (interactive: type commands, watch the structure change)",
        "Dynamic array",
        "Linked list",
        "Stack",
        "Queue / deque (ring buffer)",
        "Hash table",
        "Binary heap (priority queue)",
        "Binary search tree",
        "AVL tree (self-balancing)",
        "Trie (prefix tree)",
        "Union-find (disjoint sets)",
        "#Algorithms  (animated)",
        "Sorting: 10 algorithms",
        "Selection: quickselect, median of medians, top-k, weighted median",
        "Searching: linear vs binary vs interpolation",
        "Graphs: BFS, DFS, Dijkstra, MST, topological sort",
        "Grid pathfinding: BFS vs DFS vs Dijkstra vs A*",
        "#Speed comparisons",
        "Benchmark lessons (preset matchups that explain when to use what)",
        "Custom matchup (pick operation, contenders, input shape, sizes)",
        "#Reference",
        "Code map: where is each algorithm implemented?",
    };
    static void (*const actions[])(void) = {
        demo_dynarray, demo_linked_list, demo_stack, demo_deque, demo_hash_table,
        demo_heap, demo_bst, demo_avl, demo_trie, demo_union_find,
        demo_sorting, demo_selection, demo_searching, demo_graphs, demo_pathfinding,
        bench_presets_menu, bench_custom_menu,
        demo_code_map,
    };

    for (;;) {
        int c = ui_menu("DSA PLAYGROUND",
                        "See how data structures and algorithms work, and when to use which one.",
                        items, sizeof items / sizeof items[0]);
        if (c < 0) break;
        actions[c]();
    }
    ui_clear();
    printf("Bye! The code for everything you saw is in src/ds and src/algo.\n");
    return 0;
}
