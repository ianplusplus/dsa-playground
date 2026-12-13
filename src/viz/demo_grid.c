/*
 * demo_grid.c - Animated pathfinding on a grid (algo/grid_path.c)
 */
#include "viz/demos.h"
#include "viz/draw.h"
#include "algo/grid_path.h"
#include "common/rng.h"

#include <stdio.h>
#include <string.h>

#define GW 41
#define GH 17

static int g_on_path[GW * GH];

static void draw_grid(const Grid *g, const PathResult *r, int current)
{
    for (int y = 0; y < g->h; y++) {
        printf("  ");
        for (int x = 0; x < g->w; x++) {
            int c = y * g->w + x;
            if (c == g->start)       printf("%s%sS %s", C_BOLD, C_MAGENTA, C_RESET);
            else if (c == g->goal)   printf("%s%sG %s", C_BOLD, C_MAGENTA, C_RESET);
            else if (g->cells[c] == CELL_WALL)
                printf("%s%s%s%s", C_GRAY, ui_glyph(G_BLOCK), ui_glyph(G_BLOCK), C_RESET);
            else if (g_on_path[c])   printf("%s%s()%s", C_GREEN, C_BOLD, C_RESET);
            else if (c == current)   printf("%s@@%s", C_MAGENTA, C_RESET);
            else if (r && r->state[c] == PS_DONE)
                printf("%s%s%s%s", g->cells[c] == CELL_SWAMP ? C_BLUE : C_CYAN,
                       ui_glyph(G_DOT), ui_glyph(G_DOT), C_RESET);
            else if (r && r->state[c] == PS_FRONTIER) printf("%soo%s", C_YELLOW, C_RESET);
            else if (g->cells[c] == CELL_SWAMP)       printf("%s~~%s", C_BLUE, C_RESET);
            else printf("  ");
        }
        printf("%s\n", g_use_color ? "\x1b[K" : "");
    }
}

typedef struct { PathAlgo algo; } StepCtx;

static void on_step(const Grid *g, const PathResult *r, int current, void *user)
{
    StepCtx *sc = user;
    if (g_anim_delay_ms == 0) return;
    ui_cursor_home();
    printf("%s%s %s %s\n", C_BOLD, ui_c(COL_INVERSE), path_algo_name(sc->algo), C_RESET);
    printf("  expanded: %s%d%s cells%s\n\n", C_BOLD, r->expanded, C_RESET, g_use_color ? "\x1b[K" : "");
    draw_grid(g, r, current);
    ui_sleep_ms(g_anim_delay_ms / 3 > 0 ? g_anim_delay_ms / 3 : 1);
}

static void mark_path(const Grid *g, const PathResult *r)
{
    memset(g_on_path, 0, sizeof g_on_path);
    if (!r->found) return;
    for (int c = g->goal; c != -1; c = r->came_from[c]) g_on_path[c] = 1;
}

static void legend(void)
{
    printf("\n  %sS%s start  %sG%s goal  %s%s%s%s wall  %s~~%s swamp (cost %d)  %soo%s frontier  "
           "%s%s%s%s expanded  %s()%s final path\n",
           C_MAGENTA, C_RESET, C_MAGENTA, C_RESET, C_GRAY, ui_glyph(G_BLOCK), ui_glyph(G_BLOCK), C_RESET,
           C_BLUE, C_RESET, SWAMP_COST, C_YELLOW, C_RESET, C_CYAN, ui_glyph(G_DOT), ui_glyph(G_DOT),
           C_RESET, C_GREEN, C_RESET);
}

static void run_animated(const Grid *g, PathAlgo algo)
{
    PathResult r;
    path_result_init(&r, g);
    memset(g_on_path, 0, sizeof g_on_path);
    StepCtx sc = { algo };
    ui_clear();
    ui_cursor_visible(0);
    grid_find_path(g, algo, &r, on_step, &sc);
    mark_path(g, &r);
    ui_cursor_visible(1);

    ui_clear();
    printf("%s%s %s %s\n\n", C_BOLD, ui_c(COL_INVERSE), path_algo_name(algo), C_RESET);
    draw_grid(g, &r, -1);
    legend();
    if (r.found)
        printf("\n  expanded %s%d%s cells   path: %s%d%s steps, total cost %s%d%s\n", C_BOLD, r.expanded,
               C_RESET, C_BOLD, r.path_cells - 1, C_RESET, C_BOLD, r.path_cost, C_RESET);
    else
        printf("\n  %sno path exists%s (expanded %d cells)\n", C_RED, C_RESET, r.expanded);
    memset(g_on_path, 0, sizeof g_on_path);
    path_result_free(&r);
    ui_pause();
}

static void compare_all(const Grid *g)
{
    ui_clear();
    ui_title("All five on the same grid", "fewer cells expanded = less work; lower cost = better path");
    memset(g_on_path, 0, sizeof g_on_path);
    draw_grid(g, NULL, -1);
    printf("\n  %-32s %10s %12s %10s   %s\n", "algorithm", "expanded", "path steps", "cost", "optimal?");
    ui_hr();
    int best = -1;
    PathResult rs[PF_COUNT];
    for (int a = 0; a < PF_COUNT; a++) {
        path_result_init(&rs[a], g);
        grid_find_path(g, (PathAlgo)a, &rs[a], NULL, NULL);
        if (rs[a].found && (best < 0 || rs[a].path_cost < best)) best = rs[a].path_cost;
    }
    for (int a = 0; a < PF_COUNT; a++) {
        if (rs[a].found)
            printf("  %-32s %10d %12d %10d   %s\n", path_algo_name((PathAlgo)a), rs[a].expanded,
                   rs[a].path_cells - 1, rs[a].path_cost,
                   rs[a].path_cost == best ? "yes" : "no");
        else
            printf("  %-32s %10d %12s %10s   -\n", path_algo_name((PathAlgo)a), rs[a].expanded, "none", "-");
        path_result_free(&rs[a]);
    }
    printf("\n");
    ui_wrap("Dijkstra and A* always find the cheapest path; A* usually expands far fewer cells "
            "because its heuristic pulls it toward the goal. BFS finds the fewest STEPS but walks "
            "straight through swamps. DFS finds some path, rarely a good one. Greedy is fast but "
            "not optimal.", 2);
    ui_pause();
}

void demo_pathfinding(void)
{
    static const char *const items[] = {
        "#Animate one algorithm on the current grid",
        "BFS (queue)",
        "DFS (stack)",
        "Dijkstra (min-heap on cost so far)",
        "A* (min-heap on cost + distance estimate)",
        "Greedy best-first (min-heap on distance estimate)",
        "#Compare",
        "Run all five and compare work and path quality",
        "#Grid",
        "New random obstacles + swamps",
        "New maze (generated by randomized DFS)",
        "Open field with a swamp lake",
        "Change animation speed",
    };
    Grid g;
    grid_init(&g, GW, GH);
    rng_seed(2024);
    grid_make_random(&g, 25, 15);
    const char *kind = "random obstacles + swamps";

    for (;;) {
        ui_clear();
        char subtitle[200];
        snprintf(subtitle, sizeof subtitle, "Code: src/algo/grid_path.c   Current grid: %s", kind);
        int c = ui_menu("Grid pathfinding", subtitle, items, sizeof items / sizeof items[0]);
        if (c < 0) break;
        if (c < PF_COUNT) run_animated(&g, (PathAlgo)c);
        else if (c == PF_COUNT) compare_all(&g);
        else if (c == PF_COUNT + 1) { grid_make_random(&g, 25, 15); kind = "random obstacles + swamps"; }
        else if (c == PF_COUNT + 2) { grid_make_maze(&g); kind = "maze"; }
        else if (c == PF_COUNT + 3) {
            memset(g.cells, CELL_OPEN, (size_t)(g.w * g.h));
            for (int y = 3; y < g.h - 3; y++)
                for (int x = g.w / 2 - 6; x <= g.w / 2 + 6; x++) g.cells[y * g.w + x] = CELL_SWAMP;
            for (int y = 0; y < g.h - 5; y++) g.cells[y * g.w + g.w / 2 + 9] = CELL_WALL;
            g.start = (g.h / 2) * g.w + 2;
            g.goal = (g.h / 2) * g.w + g.w - 3;
            kind = "open field with a swamp lake";
        } else ask_anim_speed();
    }
    grid_free(&g);
}
