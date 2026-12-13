/*
 * demo_heap.c - Interactive view of ds/heap.c: the same heap drawn as a
 * tree and as the array it really is.
 */
#include "viz/demos.h"
#include "viz/draw.h"
#include "ds/heap.h"
#include "common/rng.h"
#include "common/util.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static const OpCost OPS[] = {
    { "peek min",          "O(1)" },
    { "push / pop min",    "O(log n)" },
    { "build from n keys", "O(n)  (Floyd's bottom-up method)" },
    { "search any key",    "O(n)" },
};

static const InfoCard CARD = {
    "Binary min-heap (priority queue)", "src/ds/heap.c",
    "A complete binary tree where every parent is <= its children, stored in a plain array: "
    "children of slot i are 2i+1 and 2i+2. Push adds at the end and sifts up; pop moves the "
    "last item to the root and sifts down. Each walks one root-to-leaf path: O(log n).",
    OPS, sizeof OPS / sizeof OPS[0],
    "You repeatedly need the smallest (or largest) item: schedulers, event simulation, "
    "Dijkstra/A*, top-k, merging sorted streams.",
    "You need to search for arbitrary keys, iterate in sorted order, or remove arbitrary "
    "items (use a balanced tree instead)."
};

/* --- tree adapter: a "node" is (index + 1) cast to a pointer --- */
typedef struct { const MinHeap *h; long hot_a, hot_b; } HeapCtx;

static const void *idx_node(const MinHeap *h, size_t i)
{
    return i < h->size ? (const void *)(uintptr_t)(i + 1) : NULL;
}
static size_t node_idx(const void *n) { return (size_t)(uintptr_t)n - 1; }

/* height (in edges) of a complete binary tree with n nodes: floor(log2 n) */
static int heap_height(size_t n)
{
    int h = 0;
    while (n > 1) { n /= 2; h++; }
    return h;
}

static const void *h_left(const void *n, void *ctx)
{
    return idx_node(((HeapCtx *)ctx)->h, 2 * node_idx(n) + 1);
}
static const void *h_right(const void *n, void *ctx)
{
    return idx_node(((HeapCtx *)ctx)->h, 2 * node_idx(n) + 2);
}
static void h_label(const void *n, char *buf, size_t size, void *ctx)
{
    snprintf(buf, size, "%d", ((HeapCtx *)ctx)->h->items[node_idx(n)].key);
}
static int h_color(const void *n, void *ctx)
{
    HeapCtx *c = ctx;
    long i = (long)node_idx(n);
    if (i == c->hot_a) return HL_GREEN;
    if (i == c->hot_b) return HL_YELLOW;
    return i == 0 ? HL_CYAN : HL_NONE;
}

/* --- swap log via the heap's on_swap hook --- */
typedef struct { char text[400]; size_t len; int count; long last; } SwapLog;

static void on_swap(const MinHeap *h, size_t i, size_t j, void *user)
{
    SwapLog *log = user;
    log->count++;
    log->last = (long)j;
    if (log->len < sizeof log->text - 40)
        log->len += (size_t)snprintf(log->text + log->len, sizeof log->text - log->len,
                                     "%s%d<->%d", log->count > 1 ? ", " : "",
                                     h->items[i].key, h->items[j].key);
}

void demo_heap(void)
{
    MinHeap h;
    heap_init(&h);
    SwapLog log;
    h.on_swap = on_swap;
    h.hook_user = &log;
    for (int i = 0; i < 7; i++) heap_push(&h, rng_range(1, 99), 0);

    char status[600] = "Push a small number like 'push 1' to watch it sift all the way up, "
                       "or 'pop' to watch the last leaf sift down.";
    HeapCtx ctx = { &h, -1, -1 };
    Cmd cmd;

    for (;;) {
        ui_clear();
        ui_title("Binary min-heap", "a tree stored in an array   (src/ds/heap.c)");
        printf("  size = %s%zu%s   min (root) = %s", C_BOLD, h.size, C_RESET, C_CYAN);
        if (h.size) printf("%d", h.items[0].key); else printf("-");
        printf("%s\n\n  %sAs a tree%s (every parent <= its children)\n\n", C_RESET, C_BOLD, C_RESET);

        TreeView tv = { h_left, h_right, h_label, h_color, &ctx };
        tree_draw(idx_node(&h, 0), &tv);

        printf("\n  %sAs it is stored%s: children of i are 2i+1 and 2i+2\n", C_BOLD, C_RESET);
        int *keys = xmalloc((h.size ? h.size : 1) * sizeof *keys);
        unsigned char *colors = xcalloc(h.size ? h.size : 1, 1);
        for (size_t i = 0; i < h.size; i++) keys[i] = h.items[i].key;
        if (ctx.hot_a >= 0 && (size_t)ctx.hot_a < h.size) colors[ctx.hot_a] = HL_GREEN;
        ArrayView av = { keys, h.size, h.size, NULL, colors, NULL, 1 };
        if (h.size) array_draw(&av); else printf("  %s(empty)%s\n", C_GRAY, C_RESET);
        free(keys);
        free(colors);
        ctx.hot_a = ctx.hot_b = -1;

        demo_prompt(&cmd, status, "push <k> | pop | rand <n> | build <n> (Floyd, O(n)) | clear");
        int k;
        memset(&log, 0, sizeof log);
        log.last = -1;
        if (cmd_is(&cmd, "q")) break;
        else if (cmd_is(&cmd, "?")) demo_show_card(&CARD);
        else if (cmd_is(&cmd, "push") && cmd_int(&cmd, 1, &k)) {
            heap_push(&h, k, 0);
            ctx.hot_a = log.last >= 0 ? log.last : (long)h.size - 1;
            snprintf(status, sizeof status, "Placed %d in the next free leaf (slot %zu), then sifted "
                     "up with %d swap(s)%s%s. The height is %d, so it can never take more swaps than that.",
                     k, h.size - 1, log.count, log.count ? ": " : "", log.text, heap_height(h.size));
        } else if (cmd_is(&cmd, "pop")) {
            int key;
            if (heap_pop(&h, &key, NULL)) {
                ctx.hot_a = log.last;
                snprintf(status, sizeof status, "Removed min %d. Moved the last leaf to the root and "
                         "sifted it down with %d swap(s)%s%s.", key, log.count,
                         log.count ? ": " : "", log.text);
            } else snprintf(status, sizeof status, "Heap is empty.");
        } else if (cmd_is(&cmd, "rand") && cmd_int(&cmd, 1, &k) && k > 0 && k <= 60) {
            for (int i = 0; i < k; i++) heap_push(&h, rng_range(1, 99), 0);
            snprintf(status, sizeof status, "Pushed %d random keys one by one (O(n log n) total).", k);
        } else if (cmd_is(&cmd, "build") && cmd_int(&cmd, 1, &k) && k > 0 && k <= 60) {
            int vals[60];
            for (int i = 0; i < k; i++) vals[i] = rng_range(1, 99);
            heap_free(&h);
            h.size = 0;
            heap_build(&h, vals, (size_t)k);
            snprintf(status, sizeof status, "Built a heap from %d keys with Floyd's method: copied "
                     "them in, then sifted down each parent from the bottom up. %d swap(s) total; "
                     "O(n), cheaper than %d separate pushes.", k, log.count, k);
        } else if (cmd_is(&cmd, "clear")) {
            h.size = 0;
            snprintf(status, sizeof status, "Cleared.");
        } else {
            snprintf(status, sizeof status, "Unknown command or missing number (rand/build take 1..60).");
        }
    }
    heap_free(&h);
}
