/*
 * bst.c - Binary search tree (unbalanced)
 *
 * IDEA
 *   Every node's left subtree holds smaller keys and its right subtree
 *   holds larger keys.  To find a key, start at the root and go left or
 *   right at each node: each step discards a whole subtree.
 *
 *              8                find 6:  8 -> left (6 < 8)
 *            /   \                       3 -> right (6 > 3)
 *           3     10                     6 found, 3 steps
 *          / \      \
 *         1   6      14         An in-order walk (left, node, right)
 *                               visits keys in sorted order: 1 3 6 8 10 14
 *
 * COST  (h = height of the tree)
 *   insert / find / remove .. O(h)
 *   random insertion order .. h ~ 2.99 log2 n on average  -> O(log n)
 *   SORTED insertion order .. every key goes right: h = n -> O(n)
 *
 *       1                      This is the BST's big weakness: inserting
 *        \                     1, 2, 3, 4 produces a "tree" that is really
 *         2                    a linked list.  Self-balancing trees (see
 *          \                   avl.c) fix this by rotating as they go.
 *           3
 *            \
 *             4
 *
 * NOTE ON STYLE
 *   insert/find/remove/free are written iteratively (loops, no recursion)
 *   on purpose: a degenerate tree can be 100,000 levels deep, which would
 *   overflow the call stack if we recursed.  The traversals and height are
 *   recursive because that is the clearest way to express them; they are
 *   only used on small trees in the demos.
 */
#include "ds/bst.h"
#include "common/util.h"

void bst_init(Bst *t)
{
    t->root = NULL;
    t->size = 0;
}

/*
 * Free all nodes without recursion: rotate left children up until the
 * current node has no left child, then free it and move right.  This
 * flattens the tree into a list as it goes.  O(n) time, O(1) memory.
 */
void bst_free(Bst *t)
{
    BstNode *n = t->root;
    while (n) {
        if (n->left) {
            BstNode *l = n->left;   /* rotate right around n */
            n->left = l->right;
            l->right = n;
            n = l;
        } else {
            BstNode *r = n->right;
            free(n);
            n = r;
        }
    }
    bst_init(t);
}

/*
 * `link` is a pointer to the pointer we may need to change (root, or some
 * node's left/right field).  Walking with it means we never have to track
 * "parent" or special-case the empty tree.
 */
int bst_insert(Bst *t, int key)
{
    BstNode **link = &t->root;
    while (*link) {
        if (key == (*link)->key) return 0;           /* no duplicates */
        link = key < (*link)->key ? &(*link)->left : &(*link)->right;
    }
    BstNode *n = xmalloc(sizeof *n);
    n->key = key;
    n->left = n->right = NULL;
    *link = n;                                       /* hang the new leaf */
    t->size++;
    return 1;
}

int bst_contains(const Bst *t, int key)
{
    const BstNode *n = t->root;
    while (n) {
        if (key == n->key) return 1;
        n = key < n->key ? n->left : n->right;
    }
    return 0;
}

/*
 * Removal has three cases:
 *   1. no children ....... just unlink the node
 *   2. one child ......... replace the node by its child
 *   3. two children ...... copy in the in-order SUCCESSOR (smallest key of
 *                          the right subtree), then remove that successor,
 *                          which has at most one (right) child.
 */
int bst_remove(Bst *t, int key)
{
    BstNode **link = &t->root;
    while (*link && (*link)->key != key)
        link = key < (*link)->key ? &(*link)->left : &(*link)->right;
    if (!*link) return 0;                            /* not found */

    BstNode *node = *link;
    if (!node->left) {
        *link = node->right;                         /* cases 1 and 2 */
    } else if (!node->right) {
        *link = node->left;                          /* case 2 */
    } else {                                         /* case 3 */
        BstNode **succ_link = &node->right;
        while ((*succ_link)->left)
            succ_link = &(*succ_link)->left;
        BstNode *succ = *succ_link;
        node->key = succ->key;                       /* copy key up        */
        *succ_link = succ->right;                    /* unlink successor   */
        node = succ;                                 /* free that one      */
    }
    free(node);
    t->size--;
    return 1;
}

int bst_height(const BstNode *n)
{
    if (!n) return 0;
    int l = bst_height(n->left), r = bst_height(n->right);
    return 1 + (l > r ? l : r);
}

void bst_inorder(const BstNode *n, BstVisit fn, void *user)
{
    if (!n) return;
    bst_inorder(n->left, fn, user);
    fn(n->key, user);
    bst_inorder(n->right, fn, user);
}

void bst_preorder(const BstNode *n, BstVisit fn, void *user)
{
    if (!n) return;
    fn(n->key, user);
    bst_preorder(n->left, fn, user);
    bst_preorder(n->right, fn, user);
}

void bst_postorder(const BstNode *n, BstVisit fn, void *user)
{
    if (!n) return;
    bst_postorder(n->left, fn, user);
    bst_postorder(n->right, fn, user);
    fn(n->key, user);
}

/* Breadth-first: visit the root, then all depth-1 nodes, then depth-2...
 * A FIFO queue (here a plain array, since we know the size) drives it. */
void bst_levelorder(const Bst *t, BstVisit fn, void *user)
{
    if (!t->root) return;
    const BstNode **queue = xmalloc(t->size * sizeof *queue);
    size_t head = 0, tail = 0;
    queue[tail++] = t->root;
    while (head < tail) {
        const BstNode *n = queue[head++];
        fn(n->key, user);
        if (n->left)  queue[tail++] = n->left;
        if (n->right) queue[tail++] = n->right;
    }
    free(queue);
}
