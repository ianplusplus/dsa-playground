/*
 * heap.c - Binary min-heap (the standard priority queue)
 *
 * IDEA
 *   A complete binary tree where every parent is <= its children, so the
 *   minimum is always at the root.  "Complete" means every level is full
 *   except possibly the last, which fills left to right.  That shape lets
 *   us store the tree in a plain array with NO pointers:
 *
 *              1                index:  0  1  2  3  4  5
 *            /   \              array: [1, 3, 2, 7, 4, 9]
 *           3     2
 *          / \   /              parent(i) = (i - 1) / 2
 *         7   4 9               left(i)   = 2i + 1
 *                               right(i)  = 2i + 2
 *
 *   push: put the new item at the end, then "sift up": swap with its parent
 *         while it is smaller than the parent.
 *   pop:  take the root, move the last item to the root, then "sift down":
 *         swap with the smaller child while it is larger than that child.
 *   Both walk one root-to-leaf path, and the tree height is log2(n).
 *
 * COST
 *   peek (min) ......... O(1)
 *   push / pop ......... O(log n)
 *   build from n items . O(n)     (Floyd's method, see heap_build)
 *   find arbitrary key . O(n)     (a heap is NOT a search structure)
 *
 * USE IT FOR
 *   "Always give me the most urgent thing next": schedulers, Dijkstra and
 *   A* shortest paths, merging k sorted lists, top-k queries, heap sort.
 */
#include "ds/heap.h"
#include "common/util.h"

#define PARENT(i) (((i) - 1) / 2)
#define LEFT(i)   (2 * (i) + 1)

void heap_init(MinHeap *h)
{
    h->items = NULL;
    h->size = h->capacity = 0;
    h->on_swap = NULL;
    h->hook_user = NULL;
}

void heap_free(MinHeap *h)
{
    free(h->items);
    h->items = NULL;
    h->size = h->capacity = 0;
}

static void swap_items(MinHeap *h, size_t i, size_t j)
{
    HeapItem t = h->items[i];
    h->items[i] = h->items[j];
    h->items[j] = t;
    if (h->on_swap) h->on_swap(h, i, j, h->hook_user);
}

static void sift_up(MinHeap *h, size_t i)
{
    while (i > 0 && h->items[i].key < h->items[PARENT(i)].key) {
        swap_items(h, i, PARENT(i));
        i = PARENT(i);
    }
}

static void sift_down(MinHeap *h, size_t i)
{
    for (;;) {
        size_t smallest = i;
        size_t l = LEFT(i), r = l + 1;
        if (l < h->size && h->items[l].key < h->items[smallest].key) smallest = l;
        if (r < h->size && h->items[r].key < h->items[smallest].key) smallest = r;
        if (smallest == i) return;          /* heap property restored */
        swap_items(h, i, smallest);
        i = smallest;
    }
}

static void ensure_capacity(MinHeap *h, size_t needed)
{
    if (needed <= h->capacity) return;
    size_t cap = h->capacity ? h->capacity : 8;
    while (cap < needed) cap *= 2;
    h->items = xrealloc(h->items, cap * sizeof h->items[0]);
    h->capacity = cap;
}

void heap_push(MinHeap *h, int key, int value)
{
    ensure_capacity(h, h->size + 1);
    h->items[h->size].key = key;
    h->items[h->size].value = value;
    h->size++;
    sift_up(h, h->size - 1);
}

int heap_pop(MinHeap *h, int *key_out, int *value_out)
{
    if (h->size == 0) return 0;
    if (key_out)   *key_out = h->items[0].key;
    if (value_out) *value_out = h->items[0].value;

    h->size--;
    if (h->size > 0) {
        h->items[0] = h->items[h->size];   /* last leaf becomes the root */
        sift_down(h, 0);
    }
    return 1;
}

int heap_peek(const MinHeap *h, int *key_out)
{
    if (h->size == 0) return 0;
    *key_out = h->items[0].key;
    return 1;
}

/*
 * Floyd's heap construction: copy everything in, then sift down every
 * internal node from the bottom up.  Most nodes are near the bottom and
 * sift only a step or two, so the total work is O(n), not O(n log n).
 */
void heap_build(MinHeap *h, const int *keys, size_t n)
{
    ensure_capacity(h, n);
    for (size_t i = 0; i < n; i++) {
        h->items[i].key = keys[i];
        h->items[i].value = (int)i;
    }
    h->size = n;
    for (size_t i = n / 2; i-- > 0; )
        sift_down(h, i);
}
