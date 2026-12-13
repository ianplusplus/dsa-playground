/*
 * demo_codemap.c - "Where is the code for X?"
 */
#include "viz/demos.h"

#include <stdio.h>

typedef struct { const char *topic, *file, *funcs; } MapRow;

static const MapRow ROWS[] = {
    { "#Data structures", NULL, NULL },
    { "Dynamic array",        "src/ds/dynarray.c",      "da_push_back, da_insert, da_grow" },
    { "Singly linked list",   "src/ds/linked_list.c",   "ll_push_front, ll_insert_at, ll_reverse" },
    { "Stack",                "src/ds/stack.c",         "stack_push, stack_pop" },
    { "Deque / ring buffer",  "src/ds/deque.c",         "dq_push_front, dq_pop_front, dq_grow" },
    { "Hash table",           "src/ds/hash_table.c",    "ht_put, ht_get, ht_rehash, mix32" },
    { "Binary min-heap",      "src/ds/heap.c",          "heap_push, heap_pop, sift_up, sift_down, heap_build" },
    { "Binary search tree",   "src/ds/bst.c",           "bst_insert, bst_remove, bst_levelorder" },
    { "AVL tree",             "src/ds/avl.c",           "rotate_left, rotate_right, rebalance" },
    { "Trie",                 "src/ds/trie.c",          "trie_insert, trie_count_prefix, trie_collect" },
    { "Union-find",           "src/ds/union_find.c",    "uf_find (path compression), uf_union (rank)" },
    { "Sorted array",         "src/ds/sorted_array.c",  "sa_lower_bound, sa_insert" },
    { "#Algorithms", NULL, NULL },
    { "10 sorting algorithms", "src/algo/sort.c",       "sort_bubble ... sort_radix, SORT_ALGOS table" },
    { "Selection (k-th, top-k)", "src/algo/select.c",   "select_range, partition3, mom_pivot, select_topk_heap" },
    { "Weighted median",      "src/algo/weighted_median.c", "wmedian_select (weigh each side), wmedian_sort_scan" },
    { "Searching",            "src/algo/search.c",      "search_linear, search_binary, search_interpolation" },
    { "Graph algorithms",     "src/algo/graph.c",       "graph_bfs, graph_dfs, graph_dijkstra, graph_topo_sort, graph_kruskal" },
    { "Grid pathfinding",     "src/algo/grid_path.c",   "bfs, dfs, best_first (Dijkstra/A*/Greedy), grid_make_maze" },
    { "#Playground plumbing (not needed to learn the algorithms)", NULL, NULL },
    { "Visual demos",         "src/viz/demo_*.c",       "one file per topic" },
    { "Shared sort helpers",  "src/algo/instrument.h",  "lt, swap_at, put: counting + animation hooks" },
    { "Tree / array drawing", "src/viz/draw.c",         "tree_draw, array_draw" },
    { "Benchmark harness",    "src/bench/bench.c",      "bench_run (timing, table, chart, CSV)" },
    { "Benchmark contenders", "src/bench/bench_ops.c",  "every timed operation, grouped by lesson" },
    { "Preset lessons",       "src/bench/bench_menu.c", "PRESETS table" },
    { "Terminal helpers",     "src/common/ui.c",        "menus, colors, prompts" },
};

void demo_code_map(void)
{
    ui_clear();
    ui_title("Code map", "every algorithm lives in its own file, written to be read top to bottom");
    for (size_t i = 0; i < sizeof ROWS / sizeof ROWS[0]; i++) {
        if (ROWS[i].topic[0] == '#') {
            printf("\n  %s%s%s\n", C_BOLD, ROWS[i].topic + 1, C_RESET);
            continue;
        }
        printf("  %-24s %s%-26s%s %s%s%s\n", ROWS[i].topic, C_CYAN, ROWS[i].file, C_RESET,
               C_GRAY, ROWS[i].funcs, C_RESET);
    }
    printf("\n");
    ui_wrap("Each file in src/ds and src/algo starts with a comment block explaining the idea, a small "
            "ASCII diagram, and a cost table. The implementation follows, with no drawing or "
            "benchmark code mixed in. Visualizers observe the algorithms through optional 'hook' "
            "callbacks (for example SortCtx.on_event or MinHeap.on_swap) that are NULL in normal use.", 2);
    ui_pause();
}
