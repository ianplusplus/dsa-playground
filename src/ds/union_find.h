#ifndef UNION_FIND_H
#define UNION_FIND_H

typedef struct {
    int *parent;           /* parent[x] == x means x is a root          */
    int *rank;             /* upper bound on tree height (for roots)    */
    int  n;
    int  sets;             /* number of disjoint sets                   */
    int  use_rank;         /* optimization 1: union by rank             */
    int  use_compression;  /* optimization 2: path compression          */
} UnionFind;

void uf_init(UnionFind *uf, int n, int use_rank, int use_compression);
void uf_free(UnionFind *uf);
int  uf_find(UnionFind *uf, int x);              /* root of x's set     */
int  uf_union(UnionFind *uf, int a, int b);      /* 1 = merged two sets */
int  uf_connected(UnionFind *uf, int a, int b);

#endif
