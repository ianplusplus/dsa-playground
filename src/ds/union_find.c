/*
 * union_find.c - Union-find / disjoint-set forest
 *
 * IDEA
 *   Track which items belong to the same group, with two operations:
 *     find(x)      -> a representative ("root") of x's group
 *     union(a, b)  -> merge the groups of a and b
 *   Each group is a tree stored as a parent array; the root represents
 *   the group.  a and b are connected iff find(a) == find(b).
 *
 *     parent: [0, 0, 1, 3, 3]        0       3
 *     index:   0  1  2  3  4         |       |
 *                                    1       4
 *     groups: {0,1,2} and {3,4}      |
 *                                    2
 *
 * TWO OPTIMIZATIONS (toggle them in the demo and the benchmark)
 *   Union by rank:     hang the SHORTER tree under the taller one, so
 *                      trees stay O(log n) tall.
 *   Path compression:  during find, point every node on the path straight
 *                      at the root, so the next find is one step.
 *
 * COST per operation
 *   neither ............. O(n) worst case (trees become long chains)
 *   one of them ......... O(log n)
 *   both ................ O(alpha(n)): inverse Ackermann, <= 4 for any n
 *                         you will ever meet.  Effectively constant.
 *
 * USE IT FOR
 *   Kruskal's minimum spanning tree, detecting cycles in a graph, grouping
 *   connected pixels or accounts, percolation, "are these two the same?".
 */
#include "ds/union_find.h"
#include "common/util.h"

void uf_init(UnionFind *uf, int n, int use_rank, int use_compression)
{
    uf->parent = xmalloc((size_t)n * sizeof(int));
    uf->rank = xcalloc((size_t)n, sizeof(int));
    for (int i = 0; i < n; i++) uf->parent[i] = i;   /* everyone alone */
    uf->n = n;
    uf->sets = n;
    uf->use_rank = use_rank;
    uf->use_compression = use_compression;
}

void uf_free(UnionFind *uf)
{
    free(uf->parent);
    free(uf->rank);
    uf->parent = uf->rank = NULL;
    uf->n = uf->sets = 0;
}

int uf_find(UnionFind *uf, int x)
{
    /* Pass 1: climb to the root. */
    int root = x;
    while (uf->parent[root] != root)
        root = uf->parent[root];

    /* Pass 2 (optional): path compression, re-point the path at the root. */
    if (uf->use_compression) {
        while (uf->parent[x] != root) {
            int next = uf->parent[x];
            uf->parent[x] = root;
            x = next;
        }
    }
    return root;
}

int uf_union(UnionFind *uf, int a, int b)
{
    int ra = uf_find(uf, a), rb = uf_find(uf, b);
    if (ra == rb) return 0;                  /* already in the same set */

    if (uf->use_rank) {
        /* attach the shorter tree under the taller one */
        if (uf->rank[ra] < uf->rank[rb]) { int t = ra; ra = rb; rb = t; }
        uf->parent[rb] = ra;
        if (uf->rank[ra] == uf->rank[rb]) uf->rank[ra]++;
    } else {
        uf->parent[ra] = rb;                 /* naive: a's root goes under b's */
    }
    uf->sets--;
    return 1;
}

int uf_connected(UnionFind *uf, int a, int b)
{
    return uf_find(uf, a) == uf_find(uf, b);
}
