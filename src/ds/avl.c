/*
 * avl.c - AVL tree: a binary search tree that keeps itself balanced
 *
 * IDEA
 *   Same ordering rule as a BST, plus one invariant: at every node, the
 *   heights of the left and right subtrees differ by at most 1.  This
 *   guarantees height <= 1.44 log2(n), so every operation is O(log n) no
 *   matter what order keys arrive in.
 *
 *   After each insert/remove we walk back up the path and fix any node
 *   whose "balance factor" (height(left) - height(right)) became +2 or -2
 *   using ROTATIONS.  A rotation re-hangs three nodes while preserving the
 *   left < node < right order:
 *
 *     rotate right at y:            y                x
 *                                  / \              / \
 *                                 x   C    ==>     A   y
 *                                / \                  / \
 *                               A   B                B   C
 *
 *   Four imbalance shapes, fixed with one or two rotations:
 *     Left-Left   (bf +2, left child leans left)   -> rotate right
 *     Right-Right (bf -2, right child leans right) -> rotate left
 *     Left-Right  (bf +2, left child leans right)  -> rotate left child left, then right
 *     Right-Left  (bf -2, right child leans left)  -> rotate right child right, then left
 *
 * COST
 *   insert / remove / find .. O(log n) guaranteed
 *   min / max ............... O(log n)
 *   in-order iteration ...... O(n), keys come out sorted
 *
 * COMPARED TO
 *   Red-black trees (used by C++ std::map, Java TreeMap) are a looser
 *   balance: slightly taller trees but fewer rotations on insert/delete.
 *   AVL is stricter and therefore a little faster for lookups.
 *
 *   Recursion here is safe: the height is O(log n), about 30 levels for
 *   a million keys.
 */
#include "ds/avl.h"
#include "common/util.h"

int avl_node_height(const AvlNode *n) { return n ? n->height : 0; }

int avl_balance(const AvlNode *n)
{
    return n ? avl_node_height(n->left) - avl_node_height(n->right) : 0;
}

static void update_height(AvlNode *n)
{
    int l = avl_node_height(n->left), r = avl_node_height(n->right);
    n->height = 1 + (l > r ? l : r);
}

static AvlNode *rotate_right(AvlTree *t, AvlNode *y)
{
    AvlNode *x = y->left;
    if (t->on_rotate) t->on_rotate("rotate right", y->key, t->hook_user);
    y->left = x->right;   /* subtree B moves across */
    x->right = y;
    update_height(y);     /* y is now lower, so update it first */
    update_height(x);
    return x;             /* x is the new root of this subtree */
}

static AvlNode *rotate_left(AvlTree *t, AvlNode *x)
{
    AvlNode *y = x->right;
    if (t->on_rotate) t->on_rotate("rotate left", x->key, t->hook_user);
    x->right = y->left;
    y->left = x;
    update_height(x);
    update_height(y);
    return y;
}

/* Restore the AVL invariant at node n (its children are already valid). */
static AvlNode *rebalance(AvlTree *t, AvlNode *n)
{
    update_height(n);
    int bf = avl_balance(n);

    if (bf > 1) {                                   /* left side too tall  */
        if (avl_balance(n->left) < 0)               /* Left-Right case     */
            n->left = rotate_left(t, n->left);
        return rotate_right(t, n);                  /* Left-Left case      */
    }
    if (bf < -1) {                                  /* right side too tall */
        if (avl_balance(n->right) > 0)              /* Right-Left case     */
            n->right = rotate_right(t, n->right);
        return rotate_left(t, n);                   /* Right-Right case    */
    }
    return n;                                       /* already balanced    */
}

static AvlNode *insert_rec(AvlTree *t, AvlNode *n, int key, int *inserted)
{
    if (!n) {                                       /* found the empty spot */
        AvlNode *leaf = xmalloc(sizeof *leaf);
        leaf->key = key;
        leaf->height = 1;
        leaf->left = leaf->right = NULL;
        *inserted = 1;
        return leaf;
    }
    if (key < n->key)      n->left  = insert_rec(t, n->left,  key, inserted);
    else if (key > n->key) n->right = insert_rec(t, n->right, key, inserted);
    else                   return n;                /* duplicate: no change */

    return rebalance(t, n);    /* fix balance on the way back up */
}

static AvlNode *remove_rec(AvlTree *t, AvlNode *n, int key, int *removed)
{
    if (!n) return NULL;

    if (key < n->key) {
        n->left = remove_rec(t, n->left, key, removed);
    } else if (key > n->key) {
        n->right = remove_rec(t, n->right, key, removed);
    } else {
        *removed = 1;
        if (!n->left || !n->right) {                /* 0 or 1 child */
            AvlNode *child = n->left ? n->left : n->right;
            free(n);
            return child;
        }
        /* 2 children: take the successor's key, then delete the successor */
        AvlNode *succ = n->right;
        while (succ->left) succ = succ->left;
        n->key = succ->key;
        n->right = remove_rec(t, n->right, succ->key, removed);
    }
    return rebalance(t, n);
}

void avl_init(AvlTree *t)
{
    t->root = NULL;
    t->size = 0;
    t->on_rotate = NULL;
    t->hook_user = NULL;
}

static void free_rec(AvlNode *n)
{
    if (!n) return;
    free_rec(n->left);
    free_rec(n->right);
    free(n);
}

void avl_free(AvlTree *t)
{
    free_rec(t->root);
    t->root = NULL;
    t->size = 0;
}

int avl_insert(AvlTree *t, int key)
{
    int inserted = 0;
    t->root = insert_rec(t, t->root, key, &inserted);
    t->size += (size_t)inserted;
    return inserted;
}

int avl_remove(AvlTree *t, int key)
{
    int removed = 0;
    t->root = remove_rec(t, t->root, key, &removed);
    t->size -= (size_t)removed;
    return removed;
}

int avl_contains(const AvlTree *t, int key)
{
    const AvlNode *n = t->root;            /* identical to a BST lookup */
    while (n) {
        if (key == n->key) return 1;
        n = key < n->key ? n->left : n->right;
    }
    return 0;
}

int avl_min(const AvlTree *t, int *out)
{
    const AvlNode *n = t->root;
    if (!n) return 0;
    while (n->left) n = n->left;           /* leftmost node is smallest */
    *out = n->key;
    return 1;
}

void avl_inorder(const AvlNode *n, AvlVisit fn, void *user)
{
    if (!n) return;
    avl_inorder(n->left, fn, user);
    fn(n->key, user);
    avl_inorder(n->right, fn, user);
}
