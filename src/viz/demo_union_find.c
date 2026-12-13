/*
 * demo_union_find.c - Interactive view of ds/union_find.c
 */
#include "viz/demos.h"
#include "viz/draw.h"
#include "ds/union_find.h"
#include "common/rng.h"
#include "common/util.h"

#include <stdio.h>
#include <string.h>

static const OpCost OPS[] = {
    { "find / union, no optimizations", "O(n) worst case" },
    { "with union by rank",             "O(log n)" },
    { "with path compression too",      "O(alpha(n)) ~ constant (alpha <= 4)" },
    { "memory",                         "two int arrays of size n" },
};

static const InfoCard CARD = {
    "Union-find (disjoint set forest)", "src/ds/union_find.c",
    "Groups are trees stored in a parent array; a root represents its group. find() climbs "
    "to the root, union() hangs one root under the other. Union by rank keeps trees short; "
    "path compression flattens them during find. Together they make both operations "
    "effectively constant time.",
    OPS, sizeof OPS / sizeof OPS[0],
    "Dynamic connectivity: Kruskal's MST, cycle detection, grouping connected pixels, "
    "friends-of-friends networks, merging duplicate accounts.",
    "You need to split groups apart again (union-find cannot undo a union), or list a "
    "group's members quickly (keep a separate list)."
};

static int g_hot[64], g_hot_count;

static int is_hot(int x)
{
    for (int i = 0; i < g_hot_count; i++) if (g_hot[i] == x) return 1;
    return 0;
}

static void draw_subtree(const UnionFind *uf, int node, const char *prefix, int last, int is_root)
{
    if (is_root) {
        printf("  %s%s%d%s %s(root, rank %d)%s\n", is_hot(node) ? C_YELLOW : C_CYAN, C_BOLD, node,
               C_RESET, C_GRAY, uf->rank[node], C_RESET);
    } else {
        printf("  %s%s%s%s%s %s%d%s\n", C_GRAY, prefix, ui_glyph(last ? G_BL : G_TEE_RIGHT),
               ui_glyph(G_H), C_RESET, is_hot(node) ? C_YELLOW : "", node, C_RESET);
    }
    int kids[64], count = 0;
    for (int i = 0; i < uf->n && count < 64; i++)
        if (i != node && uf->parent[i] == node) kids[count++] = i;
    char next[256];
    if (is_root) snprintf(next, sizeof next, "%s", "");
    else snprintf(next, sizeof next, "%s%s  ", prefix, last ? " " : ui_glyph(G_V));
    for (int k = 0; k < count; k++) draw_subtree(uf, kids[k], next, k == count - 1, 0);
}

static const char *mode_name(const UnionFind *uf)
{
    if (uf->use_rank && uf->use_compression) return "rank + path compression";
    if (uf->use_rank) return "union by rank only";
    if (uf->use_compression) return "path compression only";
    return "naive (no optimizations)";
}

void demo_union_find(void)
{
    int n = 10, mode = 0;
    UnionFind uf;
    uf_init(&uf, n, 0, 0);

    char status[500] = "Start with 'chain' to build the worst case with the naive mode, then "
                       "'find 0' and watch the long walk. 'mode' cycles the optimizations.";
    Cmd cmd;

    for (;;) {
        ui_clear();
        ui_title("Union-find", "groups as trees in a parent array   (src/ds/union_find.c)");
        printf("  elements = %d   sets = %s%d%s   mode = %s%s%s\n\n", uf.n, C_BOLD, uf.sets, C_RESET,
               C_BOLD, mode_name(&uf), C_RESET);

        printf("  %sparent array%s (parent[i] == i means i is a root)\n", C_BOLD, C_RESET);
        unsigned char colors[64] = {0};
        for (int i = 0; i < uf.n && i < 64; i++) colors[i] = uf.parent[i] == i ? HL_CYAN : HL_NONE;
        ArrayView v = { uf.parent, (size_t)uf.n, (size_t)uf.n, NULL, colors, NULL, 1 };
        array_draw(&v);

        printf("\n  %sthe forest%s\n", C_BOLD, C_RESET);
        for (int r = 0; r < uf.n; r++)
            if (uf.parent[r] == r) draw_subtree(&uf, r, "", 1, 1);
        g_hot_count = 0;

        demo_prompt(&cmd, status, "union <a> <b> | find <x> | conn <a> <b> | chain | mode | "
                    "reset [n<=40] | rand");
        int a, b;
        if (cmd_is(&cmd, "q")) break;
        else if (cmd_is(&cmd, "?")) demo_show_card(&CARD);
        else if (cmd_is(&cmd, "union") && cmd_int(&cmd, 1, &a) && cmd_int(&cmd, 2, &b) &&
                 a >= 0 && b >= 0 && a < uf.n && b < uf.n) {
            int ra = uf_find(&uf, a), rb = uf_find(&uf, b);
            if (uf_union(&uf, a, b)) {
                int root = uf_find(&uf, a);
                g_hot[g_hot_count++] = root;
                snprintf(status, sizeof status, "Roots were %d and %d; hung %d under %d.%s", ra, rb,
                         root == ra ? rb : ra, root,
                         uf.use_rank ? " (Union by rank: the shorter tree goes under the taller.)" : "");
            } else {
                snprintf(status, sizeof status, "%d and %d already share root %d: nothing to do. "
                         "(In Kruskal this edge would form a cycle.)", a, b, ra);
            }
        } else if (cmd_is(&cmd, "find") && cmd_int(&cmd, 1, &a) && a >= 0 && a < uf.n) {
            char path[200] = "";
            size_t len = 0;
            int steps = 0;
            for (int x = a; ; x = uf.parent[x]) {
                g_hot[g_hot_count++ % 64] = x;
                len += (size_t)snprintf(path + len, sizeof path - len, "%s%d", steps ? " -> " : "", x);
                if (uf.parent[x] == x || len > 180) break;
                steps++;
            }
            int root = uf_find(&uf, a);
            snprintf(status, sizeof status, "find(%d) = %d after %d step(s): %s.%s", a, root, steps, path,
                     uf.use_compression && steps > 1
                     ? " Path compression then pointed every node on that path directly at the root."
                     : "");
        } else if (cmd_is(&cmd, "conn") && cmd_int(&cmd, 1, &a) && cmd_int(&cmd, 2, &b) &&
                   a >= 0 && b >= 0 && a < uf.n && b < uf.n) {
            g_hot[0] = a; g_hot[1] = b; g_hot_count = 2;
            snprintf(status, sizeof status, "%d and %d are %s (compare their roots).", a, b,
                     uf_connected(&uf, a, b) ? "CONNECTED" : "NOT connected");
        } else if (cmd_is(&cmd, "chain")) {
            uf_free(&uf);
            uf_init(&uf, n, mode & 1, (mode >> 1) & 1);
            for (int i = 0; i + 1 < n; i++) uf_union(&uf, i, i + 1);
            snprintf(status, sizeof status, "union(0,1), union(1,2), ... union(%d,%d). %s", n - 2, n - 1,
                     uf.use_rank ? "With union by rank the tree stays short."
                                 : "Naively each root goes under the next one: a chain of length n. "
                                   "Try 'find 0'.");
        } else if (cmd_is(&cmd, "mode")) {
            mode = (mode + 1) % 4;
            uf_free(&uf);
            uf_init(&uf, n, mode & 1, (mode >> 1) & 1);
            snprintf(status, sizeof status, "Mode: %s. Sets were reset; try 'chain' again.", mode_name(&uf));
        } else if (cmd_is(&cmd, "reset")) {
            if (cmd_int(&cmd, 1, &a) && a >= 2 && a <= 40) n = a;
            uf_free(&uf);
            uf_init(&uf, n, mode & 1, (mode >> 1) & 1);
            snprintf(status, sizeof status, "%d singleton sets.", n);
        } else if (cmd_is(&cmd, "rand")) {
            for (int i = 0; i < n / 2; i++) uf_union(&uf, rng_range(0, n - 1), rng_range(0, n - 1));
            snprintf(status, sizeof status, "Performed %d random unions.", n / 2);
        } else {
            snprintf(status, sizeof status, "Unknown command, or an element outside 0..%d.", uf.n - 1);
        }
    }
    uf_free(&uf);
}
