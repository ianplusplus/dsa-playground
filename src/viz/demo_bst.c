/*
 * demo_bst.c - Interactive view of ds/bst.c
 */
#include "viz/demos.h"
#include "viz/draw.h"
#include "ds/bst.h"
#include "common/rng.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static const OpCost OPS[] = {
    { "find / insert / remove",   "O(h): O(log n) if balanced, O(n) if not" },
    { "in-order traversal",       "O(n), visits keys in sorted order" },
    { "min / max",                "O(h)" },
    { "height after random keys", "~2.99 log2(n)" },
    { "height after sorted keys", "n  (it becomes a linked list!)" },
};

static const InfoCard CARD = {
    "Binary search tree (unbalanced)", "src/ds/bst.c",
    "Left subtree < node < right subtree. Each comparison discards one side, so a search "
    "costs one step per level. Simple and fast on random data, but nothing stops it from "
    "becoming a long chain when keys arrive in sorted order.",
    OPS, sizeof OPS / sizeof OPS[0],
    "Learning, or when keys are known to arrive in random order and you need ordered "
    "operations (sorted iteration, min/max, floor/ceiling).",
    "Input may be sorted or adversarial. In real code use a balanced tree (AVL, red-black, "
    "B-tree) which keeps the same interface with guaranteed O(log n)."
};

/* --- highlight state for the search path --- */
typedef struct { int path[64]; int path_len; int found_key; int has_found; } BstCtx;

static const void *b_left(const void *n, void *ctx)  { (void)ctx; return ((const BstNode *)n)->left; }
static const void *b_right(const void *n, void *ctx) { (void)ctx; return ((const BstNode *)n)->right; }
static void b_label(const void *n, char *buf, size_t size, void *ctx)
{
    (void)ctx;
    snprintf(buf, size, "%d", ((const BstNode *)n)->key);
}
static int b_color(const void *n, void *ctx)
{
    BstCtx *c = ctx;
    int key = ((const BstNode *)n)->key;
    if (c->has_found && key == c->found_key) return HL_GREEN;
    for (int i = 0; i < c->path_len; i++) if (c->path[i] == key) return HL_YELLOW;
    return HL_NONE;
}

static void record_path(const Bst *t, int key, BstCtx *c)
{
    c->path_len = 0;
    c->has_found = 0;
    for (const BstNode *n = t->root; n && c->path_len < 64; ) {
        c->path[c->path_len++] = n->key;
        if (key == n->key) { c->has_found = 1; c->found_key = key; return; }
        n = key < n->key ? n->left : n->right;
    }
}

typedef struct { char buf[600]; size_t len; } Out;
static void collect(int key, void *user)
{
    Out *o = user;
    if (o->len < sizeof o->buf - 12)
        o->len += (size_t)snprintf(o->buf + o->len, sizeof o->buf - o->len, "%d ", key);
}

void demo_bst(void)
{
    Bst t;
    bst_init(&t);
    int seed_keys[] = { 50, 30, 70, 20, 40, 60, 80, 35 };
    for (int i = 0; i < 8; i++) bst_insert(&t, seed_keys[i]);

    char status[800] = "Try 'find 35' to see the search path, then 'clear' and 'sorted 12' to "
                       "watch the tree collapse into a list.";
    BstCtx ctx = { {0}, 0, 0, 0 };
    Cmd cmd;

    for (;;) {
        ui_clear();
        ui_title("Binary search tree", "left < node < right   (src/ds/bst.c)");
        int h = bst_height(t.root);
        int ideal = t.size ? (int)ceil(log2((double)t.size + 1)) : 0;
        printf("  size = %s%zu%s   height = %s%d%s   best possible height = %d%s\n\n",
               C_BOLD, t.size, C_RESET, h > 2 * ideal ? C_RED : C_BOLD, h, C_RESET, ideal,
               h > 2 * ideal && t.size > 4 ? "   <- badly unbalanced!" : "");
        TreeView tv = { b_left, b_right, b_label, b_color, &ctx };
        tree_draw(t.root, &tv);
        ctx.path_len = 0;
        ctx.has_found = 0;

        demo_prompt(&cmd, status,
                    "ins <k> | del <k> | find <k> | rand <n> | sorted <n> | trav (traversals) | clear");
        int k;
        if (cmd_is(&cmd, "q")) break;
        else if (cmd_is(&cmd, "?")) demo_show_card(&CARD);
        else if (cmd_is(&cmd, "ins") && cmd_int(&cmd, 1, &k)) {
            int added = bst_insert(&t, k);
            record_path(&t, k, &ctx);
            snprintf(status, sizeof status, added
                     ? "Inserted %d: walked %d level(s) comparing keys (yellow), then hung a new leaf."
                     : "%d already present (BSTs here store unique keys); path length %d.",
                     k, ctx.path_len - 1);
        } else if (cmd_is(&cmd, "del") && cmd_int(&cmd, 1, &k)) {
            const BstNode *n = t.root;
            while (n && n->key != k) n = k < n->key ? n->left : n->right;
            const char *kind = !n ? "" : (!n->left && !n->right) ? "a leaf: simply unlinked it."
                             : (!n->left || !n->right) ? "one child: replaced the node by that child."
                             : "two children: copied in the in-order successor (smallest key on the "
                               "right), then removed the successor.";
            if (bst_remove(&t, k)) snprintf(status, sizeof status, "Removed %d, which had %s", k, kind);
            else snprintf(status, sizeof status, "%d not found.", k);
        } else if (cmd_is(&cmd, "find") && cmd_int(&cmd, 1, &k)) {
            record_path(&t, k, &ctx);
            snprintf(status, sizeof status, ctx.has_found
                     ? "Found %d after %d comparison(s). Yellow = path taken; every step skipped a whole subtree."
                     : "%d not found after %d comparison(s): fell off the tree at a NULL child.",
                     k, ctx.path_len);
        } else if (cmd_is(&cmd, "rand") && cmd_int(&cmd, 1, &k) && k > 0 && k <= 200) {
            for (int i = 0; i < k; i++) bst_insert(&t, rng_range(1, 999));
            snprintf(status, sizeof status, "Inserted %d random keys. Random order keeps the tree "
                     "reasonably bushy (height ~ 3 log2 n).", k);
        } else if (cmd_is(&cmd, "sorted") && cmd_int(&cmd, 1, &k) && k > 0 && k <= 200) {
            int base = 1;
            while (bst_contains(&t, base)) base++;
            for (int i = 0; i < k; i++) bst_insert(&t, base + i);
            snprintf(status, sizeof status, "Inserted %d..%d in ascending order. Each key is larger "
                     "than everything so far, so it always goes right: height %d. Finding the "
                     "last key now takes %d steps, like a linked list. Compare with the AVL demo.",
                     base, base + k - 1, bst_height(t.root), bst_height(t.root));
        } else if (cmd_is(&cmd, "trav")) {
            Out in = { "", 0 }, pre = { "", 0 }, post = { "", 0 }, lvl = { "", 0 };
            bst_inorder(t.root, collect, &in);
            bst_preorder(t.root, collect, &pre);
            bst_postorder(t.root, collect, &post);
            bst_levelorder(&t, collect, &lvl);
            ui_clear();
            ui_title("Tree traversals", "four ways to visit every node once");
            TreeView tv2 = { b_left, b_right, b_label, NULL, NULL };
            tree_draw(t.root, &tv2);
            printf("\n  %sIn-order%s    (left, node, right)  -> sorted!\n    %s\n", C_BOLD, C_RESET, in.buf);
            printf("  %sPre-order%s   (node, left, right)  -> copy/serialize a tree\n    %s\n", C_BOLD, C_RESET, pre.buf);
            printf("  %sPost-order%s  (left, right, node)  -> delete a tree, evaluate expressions\n    %s\n", C_BOLD, C_RESET, post.buf);
            printf("  %sLevel-order%s (row by row, queue)  -> breadth-first search\n    %s\n", C_BOLD, C_RESET, lvl.buf);
            ui_pause();
            snprintf(status, sizeof status, "The first three are recursive (implicit stack, depth-first); "
                     "level-order uses an explicit FIFO queue (breadth-first).");
        } else if (cmd_is(&cmd, "clear")) {
            bst_free(&t);
            snprintf(status, sizeof status, "Cleared.");
        } else {
            snprintf(status, sizeof status, "Unknown command or missing number (rand/sorted take 1..200).");
        }
    }
    bst_free(&t);
}
