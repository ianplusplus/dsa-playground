/*
 * demo_graph.c - Narrated runs of the algorithms in algo/graph.c on two
 * small example graphs: a weighted road map and a course-prerequisite DAG.
 */
#include "viz/demos.h"
#include "viz/draw.h"
#include "algo/graph.h"

#include <stdio.h>
#include <string.h>

/* ---------------- example 1: weighted, undirected "road map" ---------------- */
#define ROAD_N 7
static const char *ROAD_NAMES[ROAD_N] = { "A", "B", "C", "D", "E", "F", "G" };
static const GraphEdge ROAD_EDGES[] = {
    {0, 1, 4}, {1, 2, 2}, {0, 3, 1}, {1, 3, 3}, {1, 4, 5},
    {2, 5, 6}, {3, 4, 7}, {4, 5, 1}, {4, 6, 8}, {5, 6, 2},
};
static const char *ROAD_PICTURE =
    "          4            2\n"
    "     A --------- B ----------- C\n"
    "     |         / |             |\n"
    "    1|      3/   |5            |6\n"
    "     |     /     |             |\n"
    "     D --------- E ----------- F\n"
    "          7      |      1      |\n"
    "                8|             |2\n"
    "                 +----- G -----+\n";

/* ---------------- example 2: directed acyclic "course prerequisites" ---------- */
#define COURSE_N 8
static const char *COURSE_NAMES[COURSE_N] = {
    "Intro", "Discrete", "DataStruct", "Algorithms", "Systems", "Compilers", "OS", "Databases"
};
static const GraphEdge COURSE_EDGES[] = {
    {0, 2, 1}, {1, 2, 1}, {1, 3, 1}, {2, 3, 1}, {2, 4, 1},
    {4, 6, 1}, {4, 5, 1}, {3, 5, 1}, {2, 7, 1},
};
static const char *COURSE_PICTURE =
    "   Intro ----.                    .--> OS\n"
    "              v                  |\n"
    "   Discrete -> DataStruct --> Systems --> Compilers\n"
    "      |          |    |                    ^\n"
    "      |          |    '--> Databases       |\n"
    "      '------> Algorithms -----------------'\n"
    "      (DataStruct -> Algorithms as well)\n";

static const char **g_names;

static void build_road(Graph *g)
{
    graph_init(g, ROAD_N, 0);
    for (size_t i = 0; i < sizeof ROAD_EDGES / sizeof ROAD_EDGES[0]; i++)
        graph_add_edge(g, ROAD_EDGES[i].u, ROAD_EDGES[i].v, ROAD_EDGES[i].w);
}

static void build_courses(Graph *g, int with_cycle)
{
    graph_init(g, COURSE_N, 1);
    for (size_t i = 0; i < sizeof COURSE_EDGES / sizeof COURSE_EDGES[0]; i++)
        graph_add_edge(g, COURSE_EDGES[i].u, COURSE_EDGES[i].v, 1);
    if (with_cycle) graph_add_edge(g, 5, 0, 1);    /* Compilers -> Intro: a cycle! */
}

static void print_adjacency(const Graph *g)
{
    printf("  %sAdjacency list%s (what the program actually stores)\n", C_BOLD, C_RESET);
    for (int u = 0; u < g->n; u++) {
        printf("    %-10s:", g_names[u]);
        for (Edge *e = g->adj[u]; e; e = e->next) {
            if (g->directed) printf(" -> %s", g_names[e->to]);
            else printf(" -> %s(%d)", g_names[e->to], e->weight);
        }
        printf("\n");
    }
}

static void print_matrix(const Graph *g)
{
    printf("\n  %sSame graph as an adjacency matrix%s (O(V^2) memory, O(1) edge test)\n     ",
           C_BOLD, C_RESET);
    for (int v = 0; v < g->n; v++) printf("%3.3s", g_names[v]);
    printf("\n");
    for (int u = 0; u < g->n; u++) {
        printf("  %3.3s", g_names[u]);
        for (int v = 0; v < g->n; v++) {
            int w = 0;
            for (Edge *e = g->adj[u]; e; e = e->next) if (e->to == v) w = e->weight;
            if (w) printf("%s%3d%s", C_CYAN, w, C_RESET);
            else   printf("%s%3s%s", C_GRAY, ui_glyph(G_DOT), C_RESET);
        }
        printf("\n");
    }
}

/* ---------------- narration hook ---------------- */
static int g_step;

static void narrate(GraphEvent ev, int u, int v, int value, void *user)
{
    const char *algo = user;
    switch (ev) {
    case GEV_VISIT:
        if (!strcmp(algo, "bfs"))
            printf("  %s%2d.%s visit %s%s%s (distance %d edges)\n", C_GRAY, ++g_step, C_RESET,
                   C_BOLD, g_names[u], C_RESET, value);
        else if (!strcmp(algo, "dfs"))
            printf("  %s%2d.%s visit %s%s%s\n", C_GRAY, ++g_step, C_RESET, C_BOLD, g_names[u], C_RESET);
        else if (!strcmp(algo, "dijkstra"))
            printf("  %s%2d.%s pop %s%s%s from heap: shortest distance is final = %s%d%s\n", C_GRAY,
                   ++g_step, C_RESET, C_BOLD, g_names[u], C_RESET, C_GREEN, value, C_RESET);
        else
            printf("  %s%2d.%s take %s%s%s (all its prerequisites are done)\n", C_GRAY, ++g_step,
                   C_RESET, C_BOLD, g_names[u], C_RESET);
        break;
    case GEV_DISCOVER:
        if (!strcmp(algo, "bfs"))
            printf("        discover %s, add to back of queue\n", g_names[v]);
        else if (!strcmp(algo, "dfs"))
            printf("        %s -> %s: unvisited, go deeper\n", g_names[u], g_names[v]);
        else
            printf("        %s is now unlocked\n", g_names[v]);
        break;
    case GEV_RELAX:
        printf("        relax %s->%s: found a shorter way to %s, cost %s%d%s\n",
               g_names[u], g_names[v], g_names[v], C_YELLOW, value, C_RESET);
        break;
    case GEV_EDGE_ACCEPT:
        printf("  %s%2d.%s edge %s-%s (%d): %saccept%s, joins two separate trees\n", C_GRAY,
               ++g_step, C_RESET, g_names[u], g_names[v], value, C_GREEN, C_RESET);
        break;
    case GEV_EDGE_REJECT:
        printf("  %s%2d.%s edge %s-%s (%d): %sreject%s, both ends already connected (cycle)\n",
               C_GRAY, ++g_step, C_RESET, g_names[u], g_names[v], value, C_RED, C_RESET);
        break;
    }
    ui_sleep_ms(g_anim_delay_ms * 3);
}

static void print_path(const int *parent, int target)
{
    int stack[32], n = 0;
    for (int x = target; x != -1 && n < 32; x = parent[x]) stack[n++] = x;
    while (n--) printf("%s%s", g_names[stack[n]], n ? " -> " : "");
}

static void show_road_header(const Graph *g, const char *title, const char *sub)
{
    ui_clear();
    ui_title(title, sub);
    printf("%s%s%s\n", C_CYAN, ROAD_PICTURE, C_RESET);
    (void)g;
}

void demo_graphs(void)
{
    static const char *const items[] = {
        "#Road map (weighted, undirected)",
        "Show representation (adjacency list vs matrix)",
        "Breadth-first search from A",
        "Depth-first search from A",
        "Dijkstra shortest paths from A",
        "Minimum spanning tree (Kruskal + union-find)",
        "#Course prerequisites (directed)",
        "Topological sort (Kahn's algorithm)",
        "Topological sort with a cycle added",
        "#",
        "Change animation speed",
    };
    for (;;) {
        int c = ui_menu("Graph algorithms", "Code: src/algo/graph.c", items,
                        sizeof items / sizeof items[0]);
        if (c < 0) return;

        Graph g;
        int dist[COURSE_N], parent[COURSE_N], order[COURSE_N];
        g_step = 0;

        if (c <= 4) { build_road(&g); g_names = ROAD_NAMES; }
        else if (c <= 6) { build_courses(&g, c == 6); g_names = COURSE_NAMES; }
        else { ask_anim_speed(); continue; }

        switch (c) {
        case 0:
            show_road_header(&g, "Graph representation", "V = 7 nodes, E = 10 edges");
            print_adjacency(&g);
            print_matrix(&g);
            printf("\n");
            ui_wrap("Adjacency lists use O(V + E) memory and let you loop over a node's neighbours "
                    "quickly: the right choice for sparse graphs (roads, social networks, the web). "
                    "A matrix uses O(V^2) memory but answers 'is there an edge u-v?' in O(1): good for "
                    "small or dense graphs.", 2);
            break;
        case 1:
            show_road_header(&g, "Breadth-first search", "FIFO queue: explores in rings of equal distance (weights ignored)");
            graph_bfs(&g, 0, dist, parent, narrate, "bfs");
            printf("\n  Fewest-edge routes from A (BFS ignores the weights!):\n");
            for (int v = 1; v < ROAD_N; v++) {
                printf("    %s: %d edge(s)   ", g_names[v], dist[v]); print_path(parent, v); printf("\n");
            }
            break;
        case 2:
            show_road_header(&g, "Depth-first search", "recursion (a stack): dive deep, then backtrack");
            graph_dfs(&g, 0, parent, narrate, "dfs");
            printf("\n  DFS tree paths from A (valid paths, but NOT shortest):\n");
            for (int v = 1; v < ROAD_N; v++) { printf("    %s: ", g_names[v]); print_path(parent, v); printf("\n"); }
            break;
        case 3:
            show_road_header(&g, "Dijkstra's algorithm", "min-heap: always finalize the closest unfinished node");
            graph_dijkstra(&g, 0, dist, parent, narrate, "dijkstra");
            printf("\n  Cheapest routes from A (weights respected):\n");
            for (int v = 1; v < ROAD_N; v++) {
                printf("    %s: cost %2d   ", g_names[v], dist[v]); print_path(parent, v); printf("\n");
            }
            printf("\n");
            ui_wrap("Compare with BFS: BFS's route to G is A-B-E-G (3 edges, cost 17). Dijkstra's is "
                    "A-D-E-F-G: 4 edges but cost only 11. Fewest edges is not the same as cheapest. "
                    "Dijkstra requires non-negative weights (use Bellman-Ford otherwise).", 2);
            break;
        case 4: {
            show_road_header(&g, "Minimum spanning tree (Kruskal)",
                             "sort edges by weight; accept unless it would close a cycle");
            GraphEdge mst[ROAD_N];
            int count;
            int total = graph_kruskal(&g, mst, &count, narrate, "mst");
            printf("\n  MST uses %d edges (always V-1 = %d) with total weight %s%d%s:\n   ",
                   count, ROAD_N - 1, C_GREEN, total, C_RESET);
            for (int i = 0; i < count; i++) printf(" %s-%s(%d)", g_names[mst[i].u], g_names[mst[i].v], mst[i].w);
            printf("\n\n");
            ui_wrap("The cheapest set of roads that still connects every town. Union-find answers "
                    "'are these two towns already connected?' in near-constant time, which is what "
                    "makes Kruskal fast.", 2);
            break;
        }
        case 5:
        case 6: {
            ui_clear();
            ui_title(c == 5 ? "Topological sort" : "Topological sort with a cycle",
                     "order tasks so every prerequisite comes first");
            printf("%s%s%s", C_CYAN, COURSE_PICTURE, C_RESET);
            if (c == 6) printf("   %s+ an extra edge Compilers -> Intro (a cycle!)%s\n", C_RED, C_RESET);
            printf("\n");
            print_adjacency(&g);
            printf("\n");
            int n = graph_topo_sort(&g, order, narrate, "topo");
            printf("\n");
            if (n == g.n) {
                printf("  A valid order: ");
                for (int i = 0; i < n; i++) printf("%s%s", g_names[order[i]], i + 1 < n ? " -> " : "\n");
            } else {
                printf("  %sOnly %d of %d courses could be ordered.%s\n", C_RED, n, g.n, C_RESET);
                ui_wrap("The rest wait on each other in a cycle, so no valid order exists. "
                        "Kahn's algorithm doubles as cycle detection.", 2);
            }
            break;
        }
        }
        graph_free(&g);
        ui_pause();
    }
}
