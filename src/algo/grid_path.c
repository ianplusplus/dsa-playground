/*
 * grid_path.c - Pathfinding on a 2D grid: BFS, DFS, Dijkstra, A*, Greedy
 *
 * A grid is a graph in disguise: every cell is a node and each cell is
 * connected to its 4 neighbours (up, right, down, left).  We never build
 * an explicit edge list; neighbours are computed on the fly.
 *
 * ALL FIVE ALGORITHMS SHARE ONE SKELETON
 *
 *     put start in the FRONTIER
 *     while the frontier is not empty:
 *         take a cell out            <-- the ONLY real difference is
 *         if it is the goal: done        WHICH cell comes out next
 *         add its unvisited neighbours to the frontier
 *
 *   BFS       frontier = FIFO queue   -> oldest first: expands in rings.
 *             Fewest STEPS, but ignores terrain cost.
 *   DFS       frontier = LIFO stack   -> newest first: dives down one
 *             corridor.  Finds *a* path, usually a long, silly one.
 *   Dijkstra  frontier = min-heap on cost-so-far g.  Cheapest path,
 *             respecting terrain, but searches in all directions.
 *   A*        min-heap on g + h, where h = Manhattan distance to the goal
 *             (a guess that never overestimates).  Still cheapest path,
 *             but leans towards the goal, so it expands far fewer cells.
 *   Greedy    min-heap on h alone.  Very fast, heads straight for the
 *             goal, but can be fooled into long or costly detours.
 */
#include "algo/grid_path.h"
#include "common/rng.h"
#include "common/util.h"
#include "ds/heap.h"

#include <stdlib.h>
#include <string.h>

void grid_init(Grid *g, int w, int h)
{
    g->w = w;
    g->h = h;
    g->cells = xcalloc((size_t)(w * h), 1);
    g->start = 0;
    g->goal = w * h - 1;
}

void grid_free(Grid *g)
{
    free(g->cells);
    g->cells = NULL;
}

int grid_cell_cost(const Grid *g, int cell)
{
    return g->cells[cell] == CELL_SWAMP ? SWAMP_COST : 1;
}

const char *path_algo_name(PathAlgo a)
{
    static const char *names[PF_COUNT] = {
        "BFS (queue)", "DFS (stack)", "Dijkstra (heap on g)",
        "A* (heap on g+h)", "Greedy best-first (heap on h)"
    };
    return (a >= 0 && a < PF_COUNT) ? names[a] : "?";
}

void path_result_init(PathResult *r, const Grid *g)
{
    size_t n = (size_t)(g->w * g->h);
    r->came_from = xmalloc(n * sizeof(int));
    r->cost = xmalloc(n * sizeof(int));
    r->state = xcalloc(n, 1);
    for (size_t i = 0; i < n; i++) { r->came_from[i] = -1; r->cost[i] = -1; }
    r->expanded = r->found = r->path_cells = r->path_cost = 0;
}

void path_result_free(PathResult *r)
{
    free(r->came_from);
    free(r->cost);
    free(r->state);
}

/* Fill out[] with the passable neighbours of cell; returns how many. */
static int neighbours(const Grid *g, int cell, int out[4])
{
    int x = cell % g->w, y = cell / g->w, n = 0;
    const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
    for (int d = 0; d < 4; d++) {
        int nx = x + dx[d], ny = y + dy[d];
        if (nx < 0 || ny < 0 || nx >= g->w || ny >= g->h) continue;
        int nb = ny * g->w + nx;
        if (g->cells[nb] != CELL_WALL) out[n++] = nb;
    }
    return n;
}

static int manhattan(const Grid *g, int a, int b)
{
    return abs(a % g->w - b % g->w) + abs(a / g->w - b / g->w);
}

/* -------- BFS: FIFO queue -------- */
static void bfs(const Grid *g, PathResult *r, PathStepFn step, void *user)
{
    int *queue = xmalloc((size_t)(g->w * g->h) * sizeof *queue);
    int head = 0, tail = 0, nb[4];

    queue[tail++] = g->start;
    r->state[g->start] = PS_FRONTIER;
    r->cost[g->start] = 0;
    while (head < tail) {
        int cur = queue[head++];
        r->state[cur] = PS_DONE;
        r->expanded++;
        if (step) step(g, r, cur, user);
        if (cur == g->goal) { r->found = 1; break; }

        int k = neighbours(g, cur, nb);
        for (int i = 0; i < k; i++) {
            if (r->state[nb[i]] != PS_UNSEEN) continue;
            r->state[nb[i]] = PS_FRONTIER;
            r->came_from[nb[i]] = cur;
            r->cost[nb[i]] = r->cost[cur] + grid_cell_cost(g, nb[i]);
            queue[tail++] = nb[i];
        }
    }
    free(queue);
}

/* -------- DFS: LIFO stack -------- */
static void dfs(const Grid *g, PathResult *r, PathStepFn step, void *user)
{
    int *stack = xmalloc((size_t)(4 * g->w * g->h + 1) * sizeof *stack);
    int top = 0, nb[4];

    stack[top++] = g->start;
    r->cost[g->start] = 0;
    while (top > 0) {
        int cur = stack[--top];
        if (r->state[cur] == PS_DONE) continue;    /* pushed twice; skip */
        r->state[cur] = PS_DONE;
        r->expanded++;
        if (step) step(g, r, cur, user);
        if (cur == g->goal) { r->found = 1; break; }

        int k = neighbours(g, cur, nb);
        for (int i = k - 1; i >= 0; i--) {         /* reversed: pop "up" first */
            if (r->state[nb[i]] == PS_DONE) continue;
            r->state[nb[i]] = PS_FRONTIER;
            r->came_from[nb[i]] = cur;
            r->cost[nb[i]] = r->cost[cur] + grid_cell_cost(g, nb[i]);
            stack[top++] = nb[i];
        }
    }
    free(stack);
}

/* -------- Dijkstra / A* / Greedy: min-heap, different priority -------- */
static int priority(PathAlgo algo, int g_cost, int h)
{
    switch (algo) {
    case PF_DIJKSTRA: return g_cost;
    /* A*: f = g + h.  Ties broken toward smaller h (closer to the goal),
     * which avoids expanding wide plateaus of equal f. */
    case PF_ASTAR:    return (g_cost + h) * 1024 + h;
    case PF_GREEDY:   return h;
    default:          return g_cost;
    }
}

static void best_first(const Grid *g, PathAlgo algo, PathResult *r,
                       PathStepFn step, void *user)
{
    MinHeap pq;
    heap_init(&pq);
    int nb[4], pri, cur;

    r->cost[g->start] = 0;
    r->state[g->start] = PS_FRONTIER;
    heap_push(&pq, priority(algo, 0, manhattan(g, g->start, g->goal)), g->start);

    while (heap_pop(&pq, &pri, &cur)) {
        if (r->state[cur] == PS_DONE) continue;    /* stale heap entry */
        r->state[cur] = PS_DONE;
        r->expanded++;
        if (step) step(g, r, cur, user);
        if (cur == g->goal) { r->found = 1; break; }

        int k = neighbours(g, cur, nb);
        for (int i = 0; i < k; i++) {
            if (r->state[nb[i]] == PS_DONE) continue;
            int new_cost = r->cost[cur] + grid_cell_cost(g, nb[i]);
            if (r->cost[nb[i]] == -1 || new_cost < r->cost[nb[i]]) {
                r->cost[nb[i]] = new_cost;
                r->came_from[nb[i]] = cur;
                r->state[nb[i]] = PS_FRONTIER;
                heap_push(&pq, priority(algo, new_cost, manhattan(g, nb[i], g->goal)), nb[i]);
            }
        }
    }
    heap_free(&pq);
}

int grid_find_path(const Grid *g, PathAlgo algo, PathResult *r, PathStepFn step, void *user)
{
    switch (algo) {
    case PF_BFS: bfs(g, r, step, user); break;
    case PF_DFS: dfs(g, r, step, user); break;
    default:     best_first(g, algo, r, step, user); break;
    }
    if (r->found) {
        r->path_cost = r->cost[g->goal];
        r->path_cells = 0;
        for (int c = g->goal; c != -1; c = r->came_from[c]) r->path_cells++;
    }
    return r->found;
}

/* ---------------- grid generators ---------------- */

void grid_make_random(Grid *g, int wall_percent, int swamp_percent)
{
    for (int i = 0; i < g->w * g->h; i++) {
        int roll = rng_range(0, 99);
        g->cells[i] = roll < wall_percent ? CELL_WALL
                    : roll < wall_percent + swamp_percent ? CELL_SWAMP : CELL_OPEN;
    }
    g->start = (g->h / 2) * g->w + 1;
    g->goal  = (g->h / 2) * g->w + g->w - 2;
    g->cells[g->start] = g->cells[g->goal] = CELL_OPEN;
}

/*
 * Maze generation is itself a DFS ("recursive backtracker"): start in a
 * cell, knock down the wall to a random unvisited neighbour two cells away,
 * move there, and backtrack (pop the stack) when stuck.  The result is a
 * perfect maze: exactly one path between any two cells.
 */
void grid_make_maze(Grid *g)
{
    memset(g->cells, CELL_WALL, (size_t)(g->w * g->h));
    int *stack = xmalloc((size_t)(g->w * g->h) * sizeof *stack);
    int top = 0;
    int first = 1 * g->w + 1;
    g->cells[first] = CELL_OPEN;
    stack[top++] = first;

    while (top > 0) {
        int cur = stack[top - 1], x = cur % g->w, y = cur / g->w;
        int options[4], n = 0;
        const int dx[4] = { 0, 2, 0, -2 }, dy[4] = { -2, 0, 2, 0 };
        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d], ny = y + dy[d];
            if (nx > 0 && ny > 0 && nx < g->w - 1 && ny < g->h - 1 &&
                g->cells[ny * g->w + nx] == CELL_WALL)
                options[n++] = d;
        }
        if (n == 0) { top--; continue; }            /* dead end: backtrack */
        int d = options[rng_range(0, n - 1)];
        int nx = x + dx[d], ny = y + dy[d];
        g->cells[(y + dy[d] / 2) * g->w + (x + dx[d] / 2)] = CELL_OPEN;  /* knock wall */
        g->cells[ny * g->w + nx] = CELL_OPEN;
        stack[top++] = ny * g->w + nx;
    }
    free(stack);

    /* a few extra openings create loops, so different algorithms differ */
    for (int k = 0; k < g->w * g->h / 25; k++) {
        int x = rng_range(1, g->w - 2), y = rng_range(1, g->h - 2);
        g->cells[y * g->w + x] = CELL_OPEN;
    }
    g->start = 1 * g->w + 1;
    int gx = (g->w - 2) - ((g->w - 2) % 2 == 0), gy = (g->h - 2) - ((g->h - 2) % 2 == 0);
    g->goal = gy * g->w + gx;
    g->cells[g->goal] = CELL_OPEN;
}
