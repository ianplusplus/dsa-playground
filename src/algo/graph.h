#ifndef GRAPH_H
#define GRAPH_H

#define GRAPH_INF 1000000000

typedef struct Edge {
    int          to;
    int          weight;
    struct Edge *next;       /* next edge leaving the same node */
} Edge;

typedef struct {
    int    n;                /* nodes are numbered 0..n-1            */
    int    directed;
    Edge **adj;              /* adj[u] = linked list of edges from u */
} Graph;

typedef struct { int u, v, w; } GraphEdge;

/* Optional observer so the demo can narrate each step. */
typedef enum {
    GEV_VISIT,        /* node u is being processed (value = dist/order)  */
    GEV_DISCOVER,     /* node v first seen via u (BFS/DFS)               */
    GEV_RELAX,        /* dist[v] improved to `value` via u (Dijkstra)    */
    GEV_EDGE_ACCEPT,  /* edge u-v (weight value) added to the MST        */
    GEV_EDGE_REJECT   /* edge u-v rejected: would create a cycle         */
} GraphEvent;
typedef void (*GraphHook)(GraphEvent ev, int u, int v, int value, void *user);

void graph_init(Graph *g, int n, int directed);
void graph_free(Graph *g);
void graph_add_edge(Graph *g, int u, int v, int weight);

void graph_bfs(const Graph *g, int src, int *dist, int *parent, GraphHook hook, void *user);
void graph_dfs(const Graph *g, int src, int *parent, GraphHook hook, void *user);
void graph_dijkstra(const Graph *g, int src, int *dist, int *parent, GraphHook hook, void *user);
int  graph_topo_sort(const Graph *g, int *order, GraphHook hook, void *user); /* < n => cycle */
int  graph_kruskal(const Graph *g, GraphEdge *mst, int *mst_count, GraphHook hook, void *user);

#endif
