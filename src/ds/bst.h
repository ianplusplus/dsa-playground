#ifndef BST_H
#define BST_H

#include <stddef.h>

typedef struct BstNode {
    int             key;
    struct BstNode *left;    /* all keys smaller */
    struct BstNode *right;   /* all keys larger  */
} BstNode;

typedef struct {
    BstNode *root;
    size_t   size;
} Bst;

typedef void (*BstVisit)(int key, void *user);

void bst_init(Bst *t);
void bst_free(Bst *t);
int  bst_insert(Bst *t, int key);          /* 1 = inserted, 0 = duplicate */
int  bst_contains(const Bst *t, int key);
int  bst_remove(Bst *t, int key);          /* 1 = removed                 */
int  bst_height(const BstNode *n);         /* empty = 0, leaf = 1         */

/* The four classic traversals. */
void bst_inorder(const BstNode *n, BstVisit fn, void *user);    /* L, N, R */
void bst_preorder(const BstNode *n, BstVisit fn, void *user);   /* N, L, R */
void bst_postorder(const BstNode *n, BstVisit fn, void *user);  /* L, R, N */
void bst_levelorder(const Bst *t, BstVisit fn, void *user);     /* by depth */

#endif
