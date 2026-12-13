/*
 * demo_linked_list.c - Interactive view of ds/linked_list.c
 */
#include "viz/demos.h"
#include "viz/draw.h"
#include "ds/linked_list.h"
#include "common/rng.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static const OpCost OPS[] = {
    { "push_front / pop_front",  "O(1)" },
    { "push_back (tail pointer)", "O(1)" },
    { "get(i) / find(value)",    "O(n)  walk from head" },
    { "insert after known node", "O(1)" },
    { "memory per element",      "value + 8-byte pointer + malloc overhead" },
};

static const InfoCard CARD = {
    "Singly linked list", "src/ds/linked_list.c",
    "Each value lives in its own heap-allocated node that points to the next node. "
    "Nodes can be anywhere in memory; only the pointers tie them together, so splicing "
    "nodes in or out never moves other elements.",
    OPS, sizeof OPS / sizeof OPS[0],
    "You insert/remove at the front a lot, splice lists together, need element addresses "
    "that never move, or implement a stack/queue without reallocation.",
    "You need indexing or fast iteration. Walking a list chases pointers to scattered "
    "memory and is often many times slower than an array, even though both are O(n)."
};

/* Print "head -> [ 7 ] -> [ 3 ] -> NULL", wrapping at the terminal width. */
static void draw_list(const LinkedList *l, long highlight, long walked, int show_addr)
{
    int width = ui_term_width() - 4, col = 2;
    printf("  %shead%s", C_BOLD, C_RESET);
    col += 4;
    long i = 0;
    for (const ListNode *n = l->head; n; n = n->next, i++) {
        char box[64];
        int len;
        if (show_addr)
            len = snprintf(box, sizeof box, "[ %d @%04lx ]", n->value,
                           (unsigned long)((uintptr_t)n & 0xFFFF));
        else
            len = snprintf(box, sizeof box, "[ %d ]", n->value);
        if (col + len + 4 > width) { printf("\n     "); col = 5; }
        const char *hl = i == highlight ? C_GREEN : (i <= walked ? C_YELLOW : "");
        printf(" %s->%s %s%s%s%s", C_GRAY, C_RESET, hl, *hl ? C_BOLD : "", box, C_RESET);
        if (n == l->tail) printf("%s<tail%s", C_MAGENTA, C_RESET), col += 5;
        col += len + 4;
    }
    if (col + 8 > width) printf("\n     ");
    printf(" %s-> NULL%s\n", C_GRAY, C_RESET);
}

void demo_linked_list(void)
{
    LinkedList l;
    ll_init(&l);
    for (int i = 0; i < 5; i++) ll_push_back(&l, rng_range(1, 99));

    char status[256] = "Try 'pushf 5', 'find <v>' (yellow = nodes walked), 'rev', or "
                       "'mem' to see that nodes live at scattered addresses.";
    int show_addr = 0;
    long highlight = -1, walked = -1;   /* set by find/get, shown on next redraw */
    Cmd cmd;

    for (;;) {
        ui_clear();
        ui_title("Singly linked list", "nodes connected by pointers   (src/ds/linked_list.c)");
        printf("  size = %s%zu%s\n\n", C_BOLD, l.size, C_RESET);
        draw_list(&l, highlight, walked, show_addr);
        demo_prompt(&cmd, status,
                    "pushf <v> | pushb <v> | popf | ins <i> <v> | del <v> | find <v> | "
                    "get <i> | rev | fill <n> | mem | clear");

        int x, y;
        highlight = walked = -1;
        if (cmd_is(&cmd, "q")) break;
        else if (cmd_is(&cmd, "?")) demo_show_card(&CARD);
        else if (cmd_is(&cmd, "pushf") && cmd_int(&cmd, 1, &x)) {
            ll_push_front(&l, x);
            snprintf(status, sizeof status, "New node %d now points at the old head; head points "
                     "at it. O(1): no other node moved.", x);
        } else if (cmd_is(&cmd, "pushb") && cmd_int(&cmd, 1, &x)) {
            ll_push_back(&l, x);
            snprintf(status, sizeof status, "Old tail now points at %d; tail updated. O(1) only "
                     "because we keep a tail pointer.", x);
        } else if (cmd_is(&cmd, "popf")) {
            if (ll_pop_front(&l, &x)) snprintf(status, sizeof status, "Removed head %d: O(1).", x);
            else snprintf(status, sizeof status, "List is empty.");
        } else if (cmd_is(&cmd, "ins") && cmd_int(&cmd, 1, &x) && cmd_int(&cmd, 2, &y)) {
            if (x < 0 || !ll_insert_at(&l, (size_t)x, y))
                snprintf(status, sizeof status, "Index must be 0..%zu.", l.size);
            else
                snprintf(status, sizeof status, "Walked %d node(s) to reach position %d, then "
                         "spliced %d in with two pointer writes. The walk is the O(n) part.",
                         x > 0 ? x - 1 : 0, x, y);
        } else if (cmd_is(&cmd, "del") && cmd_int(&cmd, 1, &x)) {
            long idx = ll_find(&l, x);
            if (ll_remove_value(&l, x))
                snprintf(status, sizeof status, "Found %d at position %ld and bypassed it "
                         "(previous->next = node->next), then freed it.", x, idx);
            else snprintf(status, sizeof status, "%d not in list.", x);
        } else if (cmd_is(&cmd, "find") && cmd_int(&cmd, 1, &x)) {
            long idx = ll_find(&l, x);
            if (idx >= 0) {
                snprintf(status, sizeof status, "Found %d at position %ld: had to follow %ld "
                         "pointer(s) from head (yellow).", x, idx, idx);
                highlight = idx; walked = idx - 1;
            } else {
                snprintf(status, sizeof status, "%d not found after walking all %zu nodes.", x, l.size);
                walked = (long)l.size;
            }
        } else if (cmd_is(&cmd, "get") && cmd_int(&cmd, 1, &x)) {
            if (x >= 0 && ll_get(&l, (size_t)x, &y)) {
                snprintf(status, sizeof status, "Element %d is %d. Unlike an array we had to walk "
                         "%d node(s): O(n) indexing.", x, y, x);
                highlight = x; walked = x - 1;
            } else {
                snprintf(status, sizeof status, "Out of range.");
            }
        } else if (cmd_is(&cmd, "rev")) {
            ll_reverse(&l);
            snprintf(status, sizeof status, "Reversed in one pass by flipping every next pointer "
                     "(prev/cur/next trick). O(n) time, O(1) extra memory.");
        } else if (cmd_is(&cmd, "fill") && cmd_int(&cmd, 1, &x) && x > 0 && x <= 200) {
            for (int i = 0; i < x; i++) ll_push_back(&l, rng_range(1, 99));
            snprintf(status, sizeof status, "Appended %d random nodes.", x);
        } else if (cmd_is(&cmd, "mem")) {
            show_addr = !show_addr;
            snprintf(status, sizeof status, show_addr
                     ? "Showing the low 16 bits of each node's address. Nodes are separate "
                       "allocations: neighbours in the list need not be neighbours in memory."
                     : "Addresses hidden.");
        } else if (cmd_is(&cmd, "clear")) {
            ll_free(&l);
            snprintf(status, sizeof status, "Freed every node.");
        } else {
            snprintf(status, sizeof status, "Unknown command or missing number.");
        }
    }
    ll_free(&l);
}
