/*
 * graph.c - Graphs stored as adjacency lists, and the classic algorithms
 *
 * REPRESENTATION
 *   Each node keeps a linked list of the edges leaving it:
 *
 *       A: -> B(4) -> D(1)
 *       B: -> A(4) -> C(2) -> D(3)
 *       ...
 *
 *   Memory O(V + E).  The alternative, an adjacency MATRIX (V x V grid of
 *   weights), answers "is there an edge u-v?" in O(1) but costs O(V^2)
 *   memory, which is wasteful for sparse graphs like road maps.
 *
 * ALGORITHMS
 *   BFS        explore in rings of increasing distance (FIFO queue).
 *              Shortest paths when every edge costs the same.   O(V + E)
 *   DFS        go as deep as possible, then backtrack (recursion = an
 *              implicit stack).  Basis for cycle detection, topological
 *              order, connected components, maze solving.       O(V + E)
 *   Dijkstra   shortest paths with non-negative weights.  Always expand
 *              the closest unfinished node (min-heap).     O((V + E) log V)
 *   Topo sort  order a DAG so every edge points forward (Kahn's algorithm:
 *              repeatedly take a node with no remaining prerequisites).
 *              If some nodes never become free, there is a cycle. O(V + E)
 *   Kruskal    minimum spanning tree: take edges cheapest first, skipping
 *              any that would close a cycle (union-find).      O(E log E)
 */
#include "algo/graph.h"
#include "common/util.h"
#include "ds/heap.h"
#include "ds/union_find.h"

#define EMIT(ev, u, v, val) do { if (hook) hook((ev), (u), (v), (val), user); } while (0)

void graph_init(Graph *g, int n, int directed)
{
    g->n = n;
    g->directed = directed;
    g->adj = xcalloc((size_t)n, sizeof *g->adj);
}

void graph_free(Graph *g)
{
    for (int u = 0; u < g->n; u++) {
        Edge *e = g->adj[u];
        while (e) { Edge *next = e->next; free(e); e = next; }
    }
    free(g->adj);
    g->adj = NULL;
    g->n = 0;
}

static void push_edge(Graph *g, int u, int v, int w)
{
    Edge *e = xmalloc(sizeof *e);
    e->to = v;
    e->weight = w;
    e->next = NULL;
    /* append so neighbours are explored in the order they were added */
    Edge **link = &g->adj[u];
    while (*link) link = &(*link)->next;
    *link = e;
}

void graph_add_edge(Graph *g, int u, int v, int weight)
{
    push_edge(g, u, v, weight);
    if (!g->directed) push_edge(g, v, u, weight);   /* both directions */
}

/* ---------------- BFS ---------------- */
void graph_bfs(const Graph *g, int src, int *dist, int *parent, GraphHook hook, void *user)
{
    int *queue = xmalloc((size_t)g->n * sizeof *queue);
    int head = 0, tail = 0;
    for (int i = 0; i < g->n; i++) { dist[i] = -1; parent[i] = -1; }

    dist[src] = 0;
    queue[tail++] = src;
    while (head < tail) {
        int u = queue[head++];                     /* oldest first (FIFO) */
        EMIT(GEV_VISIT, u, -1, dist[u]);
        for (Edge *e = g->adj[u]; e; e = e->next) {
            if (dist[e->to] == -1) {               /* first time seen */
                dist[e->to] = dist[u] + 1;
                parent[e->to] = u;
                queue[tail++] = e->to;
                EMIT(GEV_DISCOVER, u, e->to, dist[e->to]);
            }
        }
    }
    free(queue);
}

/* ---------------- DFS ---------------- */
static void dfs_rec(const Graph *g, int u, int *parent, char *seen, int *order,
                    GraphHook hook, void *user)
{
    seen[u] = 1;
    EMIT(GEV_VISIT, u, -1, (*order)++);
    for (Edge *e = g->adj[u]; e; e = e->next) {
        if (!seen[e->to]) {
            parent[e->to] = u;
            EMIT(GEV_DISCOVER, u, e->to, 0);
            dfs_rec(g, e->to, parent, seen, order, hook, user);  /* go deeper */
        }
    }
    /* returning here = backtracking */
}

void graph_dfs(const Graph *g, int src, int *parent, GraphHook hook, void *user)
{
    char *seen = xcalloc((size_t)g->n, 1);
    int order = 0;
    for (int i = 0; i < g->n; i++) parent[i] = -1;
    dfs_rec(g, src, parent, seen, &order, hook, user);
    free(seen);
}

/* ---------------- Dijkstra ---------------- */
void graph_dijkstra(const Graph *g, int src, int *dist, int *parent, GraphHook hook, void *user)
{
    MinHeap pq;
    heap_init(&pq);
    char *done = xcalloc((size_t)g->n, 1);
    for (int i = 0; i < g->n; i++) { dist[i] = GRAPH_INF; parent[i] = -1; }

    dist[src] = 0;
    heap_push(&pq, 0, src);
    int d, u;
    while (heap_pop(&pq, &d, &u)) {
        /* "Lazy deletion": the heap may hold stale, larger entries for u.
         * The first time u is popped its distance is final; skip the rest. */
        if (done[u]) continue;
        done[u] = 1;
        EMIT(GEV_VISIT, u, -1, d);

        for (Edge *e = g->adj[u]; e; e = e->next) {
            int candidate = d + e->weight;
            if (candidate < dist[e->to]) {         /* "relax" the edge */
                dist[e->to] = candidate;
                parent[e->to] = u;
                heap_push(&pq, candidate, e->to);
                EMIT(GEV_RELAX, u, e->to, candidate);
            }
        }
    }
    free(done);
    heap_free(&pq);
}

/* ---------------- Topological sort (Kahn) ---------------- */
int graph_topo_sort(const Graph *g, int *order, GraphHook hook, void *user)
{
    int *indegree = xcalloc((size_t)g->n, sizeof *indegree);
    int *queue = xmalloc((size_t)g->n * sizeof *queue);
    int head = 0, tail = 0, count = 0;

    for (int u = 0; u < g->n; u++)                 /* count prerequisites */
        for (Edge *e = g->adj[u]; e; e = e->next)
            indegree[e->to]++;
    for (int u = 0; u < g->n; u++)                 /* start with free nodes */
        if (indegree[u] == 0) queue[tail++] = u;

    while (head < tail) {
        int u = queue[head++];
        order[count++] = u;
        EMIT(GEV_VISIT, u, -1, count);
        for (Edge *e = g->adj[u]; e; e = e->next) {
            if (--indegree[e->to] == 0) {          /* last prerequisite done */
                queue[tail++] = e->to;
                EMIT(GEV_DISCOVER, u, e->to, 0);
            }
        }
    }
    free(indegree);
    free(queue);
    return count;                                  /* count < n => cycle */
}

/* ---------------- Kruskal MST ---------------- */
static int cmp_edge(const void *a, const void *b)
{
    const GraphEdge *x = a, *y = b;
    return (x->w > y->w) - (x->w < y->w);
}

int graph_kruskal(const Graph *g, GraphEdge *mst, int *mst_count, GraphHook hook, void *user)
{
    /* collect each undirected edge once (u < v) */
    int m = 0;
    for (int u = 0; u < g->n; u++)
        for (Edge *e = g->adj[u]; e; e = e->next) m++;
    GraphEdge *edges = xmalloc((size_t)(m ? m : 1) * sizeof *edges);
    m = 0;
    for (int u = 0; u < g->n; u++)
        for (Edge *e = g->adj[u]; e; e = e->next)
            if (g->directed || u < e->to)
                edges[m++] = (GraphEdge){ u, e->to, e->weight };

    qsort(edges, (size_t)m, sizeof *edges, cmp_edge);   /* cheapest first */

    UnionFind uf;
    uf_init(&uf, g->n, 1, 1);
    int total = 0, count = 0;
    for (int i = 0; i < m && count < g->n - 1; i++) {
        if (uf_union(&uf, edges[i].u, edges[i].v)) {     /* joins two trees */
            mst[count++] = edges[i];
            total += edges[i].w;
            EMIT(GEV_EDGE_ACCEPT, edges[i].u, edges[i].v, edges[i].w);
        } else {                                          /* same tree: cycle */
            EMIT(GEV_EDGE_REJECT, edges[i].u, edges[i].v, edges[i].w);
        }
    }
    uf_free(&uf);
    free(edges);
    *mst_count = count;
    return total;
}
