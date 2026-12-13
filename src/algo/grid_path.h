#ifndef GRID_PATH_H
#define GRID_PATH_H

enum { CELL_OPEN = 0, CELL_WALL = 1, CELL_SWAMP = 2 };
#define SWAMP_COST 5          /* entering a swamp cell costs 5, open costs 1 */

typedef struct {
    int            w, h;
    unsigned char *cells;     /* w*h cells, row-major: index = y*w + x */
    int            start, goal;
} Grid;

typedef enum { PF_BFS, PF_DFS, PF_DIJKSTRA, PF_ASTAR, PF_GREEDY, PF_COUNT } PathAlgo;

enum { PS_UNSEEN = 0, PS_FRONTIER = 1, PS_DONE = 2 };   /* per-cell state */

typedef struct {
    int           *came_from; /* previous cell on the best known path, -1 = none */
    int           *cost;      /* best known cost from start, -1 = unknown        */
    unsigned char *state;     /* PS_* (what the animation colors)                */
    int expanded;             /* cells taken out of the frontier                 */
    int found;
    int path_cells;           /* cells on the final path (incl. start and goal)  */
    int path_cost;
} PathResult;

/* Called after each cell is expanded; `current` is that cell. */
typedef void (*PathStepFn)(const Grid *g, const PathResult *r, int current, void *user);

void        grid_init(Grid *g, int w, int h);
void        grid_free(Grid *g);
int         grid_cell_cost(const Grid *g, int cell);
void        grid_make_random(Grid *g, int wall_percent, int swamp_percent);
void        grid_make_maze(Grid *g);
const char *path_algo_name(PathAlgo a);

void path_result_init(PathResult *r, const Grid *g);
void path_result_free(PathResult *r);
int  grid_find_path(const Grid *g, PathAlgo algo, PathResult *r, PathStepFn step, void *user);

#endif
