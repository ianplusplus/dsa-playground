/*
 * demo_avl.c - Interactive view of ds/avl.c, showing every rotation.
 */
#include "viz/demos.h"
#include "viz/draw.h"
#include "ds/avl.h"
#include "common/rng.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static const OpCost OPS[] = {
    { "find / insert / remove", "O(log n) guaranteed" },
    { "height",                 "<= 1.44 log2(n)" },
    { "rotations per insert",   "at most 2" },
    { "in-order traversal",     "O(n), sorted" },
};

static const InfoCard CARD = {
    "AVL tree (self-balancing BST)", "src/ds/avl.c",
    "A binary search tree that stores each node's height and, after every insert or "
    "remove, fixes any node whose subtrees differ in height by 2 using one or two "
    "rotations. Rotations re-hang three nodes without breaking the left < node < right order.",
    OPS, sizeof OPS / sizeof OPS[0],
    "You need an ordered map/set with guaranteed O(log n): sorted iteration, min/max, "
    "range queries, floor/ceiling, and input order you do not control.",
    "You only need membership/lookup (a hash table is faster), or the data is static "
    "(a sorted array is smaller and faster to search)."
};

typedef struct {
    int show_balance;
    int hot_key, has_hot;
    int rotated[32], rotated_count;
} AvlCtx;

static const void *a_left(const void *n, void *ctx)  { (void)ctx; return ((const AvlNode *)n)->left; }
static const void *a_right(const void *n, void *ctx) { (void)ctx; return ((const AvlNode *)n)->right; }
static void a_label(const void *n, char *buf, size_t size, void *ctx)
{
    const AvlNode *node = n;
    if (((AvlCtx *)ctx)->show_balance)
        snprintf(buf, size, "%d(%+d)", node->key, avl_balance(node));
    else
        snprintf(buf, size, "%d", node->key);
}
static int a_color(const void *n, void *ctx)
{
    AvlCtx *c = ctx;
    int key = ((const AvlNode *)n)->key;
    if (c->has_hot && key == c->hot_key) return HL_GREEN;
    for (int i = 0; i < c->rotated_count; i++) if (c->rotated[i] == key) return HL_MAGENTA;
    return HL_NONE;
}

typedef struct { char text[500]; size_t len; int count; AvlCtx *ctx; } RotLog;

static void on_rotate(const char *what, int key, void *user)
{
    RotLog *log = user;
    log->count++;
    if (log->ctx->rotated_count < 32) log->ctx->rotated[log->ctx->rotated_count++] = key;
    if (log->len < sizeof log->text - 40)
        log->len += (size_t)snprintf(log->text + log->len, sizeof log->text - log->len,
                                     "%s%s at %d", log->count > 1 ? ", then " : "", what, key);
}

void demo_avl(void)
{
    AvlTree t;
    avl_init(&t);
    AvlCtx ctx = { 0, 0, 0, {0}, 0 };
    RotLog log;
    t.on_rotate = on_rotate;
    t.hook_user = &log;
    log.ctx = &ctx;

    char status[700] = "Try 'sorted 15': the same input that wrecks a plain BST. Watch the "
                       "rotations keep it balanced. 'bal' shows balance factors.";
    Cmd cmd;

    for (;;) {
        ui_clear();
        ui_title("AVL tree", "a BST that rotates to stay balanced   (src/ds/avl.c)");
        int h = avl_node_height(t.root);
        int ideal = t.size ? (int)ceil(log2((double)t.size + 1)) : 0;
        printf("  size = %s%zu%s   height = %s%d%s   best possible = %d   AVL bound = %.1f\n",
               C_BOLD, t.size, C_RESET, C_BOLD, h, C_RESET, ideal,
               t.size ? 1.44 * log2((double)t.size + 2) : 0.0);
        printf("  %sgreen%s = key just touched, %smagenta%s = pivot of a rotation\n\n",
               C_GREEN, C_RESET, C_MAGENTA, C_RESET);
        TreeView tv = { a_left, a_right, a_label, a_color, &ctx };
        tree_draw(t.root, &tv);
        ctx.has_hot = 0;
        ctx.rotated_count = 0;

        demo_prompt(&cmd, status, "ins <k> | del <k> | find <k> | rand <n> | sorted <n> | bal | clear");
        memset(log.text, 0, sizeof log.text);
        log.len = 0;
        log.count = 0;
        int k;
        if (cmd_is(&cmd, "q")) break;
        else if (cmd_is(&cmd, "?")) demo_show_card(&CARD);
        else if (cmd_is(&cmd, "ins") && cmd_int(&cmd, 1, &k)) {
            int added = avl_insert(&t, k);
            ctx.hot_key = k; ctx.has_hot = 1;
            if (!added) snprintf(status, sizeof status, "%d already present.", k);
            else if (log.count)
                snprintf(status, sizeof status, "Inserted %d. A node became unbalanced (heights "
                         "differ by 2) so we did: %s.", k, log.text);
            else
                snprintf(status, sizeof status, "Inserted %d; every node still balanced, no rotation needed.", k);
        } else if (cmd_is(&cmd, "del") && cmd_int(&cmd, 1, &k)) {
            if (!avl_remove(&t, k)) snprintf(status, sizeof status, "%d not found.", k);
            else snprintf(status, sizeof status, "Removed %d.%s%s", k,
                          log.count ? " Rebalanced: " : " No rotation needed.", log.text);
        } else if (cmd_is(&cmd, "find") && cmd_int(&cmd, 1, &k)) {
            int steps = 0;
            const AvlNode *n = t.root;
            while (n) { steps++; if (n->key == k) break; n = k < n->key ? n->left : n->right; }
            ctx.hot_key = k; ctx.has_hot = n != NULL;
            snprintf(status, sizeof status, n ? "Found %d in %d comparison(s)." :
                     "%d not found after %d comparison(s).", k, steps);
        } else if (cmd_is(&cmd, "rand") && cmd_int(&cmd, 1, &k) && k > 0 && k <= 200) {
            for (int i = 0; i < k; i++) avl_insert(&t, rng_range(1, 999));
            snprintf(status, sizeof status, "Inserted %d random keys with %d rotation(s) along the way.", k, log.count);
            ctx.rotated_count = 0;
        } else if (cmd_is(&cmd, "sorted") && cmd_int(&cmd, 1, &k) && k > 0 && k <= 200) {
            int base = 1;
            while (avl_contains(&t, base)) base++;
            for (int i = 0; i < k; i++) avl_insert(&t, base + i);
            snprintf(status, sizeof status, "Inserted %d..%d in ascending order. %d rotation(s) kept the "
                     "height at %d (a plain BST would have height %d).", base, base + k - 1,
                     log.count, avl_node_height(t.root), (int)t.size);
            ctx.rotated_count = 0;
        } else if (cmd_is(&cmd, "bal")) {
            ctx.show_balance = !ctx.show_balance;
            snprintf(status, sizeof status, ctx.show_balance
                     ? "Labels show key(balance) where balance = height(left) - height(right). "
                       "AVL keeps every balance in {-1, 0, +1}."
                     : "Balance factors hidden.");
        } else if (cmd_is(&cmd, "clear")) {
            avl_free(&t);
            snprintf(status, sizeof status, "Cleared.");
        } else {
            snprintf(status, sizeof status, "Unknown command or missing number (rand/sorted take 1..200).");
        }
    }
    avl_free(&t);
}
