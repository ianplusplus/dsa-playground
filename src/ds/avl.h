#ifndef AVL_H
#define AVL_H

#include <stddef.h>

typedef struct AvlNode {
    int             key;
    int             height;   /* leaf = 1 */
    struct AvlNode *left;
    struct AvlNode *right;
} AvlNode;

typedef struct AvlTree {
    AvlNode *root;
    size_t   size;

    /* Optional hook for the visualizer: called on every rotation with a
     * description like "rotate right" and the key at the pivot. */
    void (*on_rotate)(const char *what, int key, void *user);
    void  *hook_user;
} AvlTree;

typedef void (*AvlVisit)(int key, void *user);

void avl_init(AvlTree *t);
void avl_free(AvlTree *t);
int  avl_insert(AvlTree *t, int key);    /* 1 = inserted, 0 = duplicate */
int  avl_remove(AvlTree *t, int key);    /* 1 = removed                 */
int  avl_contains(const AvlTree *t, int key);
int  avl_min(const AvlTree *t, int *out);
int  avl_node_height(const AvlNode *n);
int  avl_balance(const AvlNode *n);      /* height(left) - height(right) */
void avl_inorder(const AvlNode *n, AvlVisit fn, void *user);

#endif
