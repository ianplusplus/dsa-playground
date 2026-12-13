/*
 * demo_dynarray.c - Interactive view of ds/dynarray.c
 */
#include "viz/demos.h"
#include "viz/draw.h"
#include "ds/dynarray.h"
#include "common/rng.h"

#include <stdio.h>
#include <string.h>

static const OpCost OPS[] = {
    { "get / set a[i]",             "O(1)" },
    { "push_back / pop_back",       "O(1) amortized" },
    { "insert / remove at index i", "O(n)  (shift n-i elements)" },
    { "find value",                 "O(n)" },
    { "memory",                     "n ints + up to n spare slots" },
};

static const InfoCard CARD = {
    "Dynamic array", "src/ds/dynarray.c",
    "One contiguous block of memory. When it fills up, a block twice as big is "
    "allocated and everything is copied over. Doubling keeps pushes O(1) on average, "
    "and contiguity makes iteration extremely cache friendly.",
    OPS, sizeof OPS / sizeof OPS[0],
    "You need fast indexing, mostly add/remove at the end, or you iterate a lot. "
    "This is the right default container in most programs.",
    "You constantly insert/remove at the front or middle of large arrays, or you "
    "need stable addresses for elements (growing moves them in memory)."
};

void demo_dynarray(void)
{
    DynArray a;
    da_init(&a);
    for (int i = 0; i < 5; i++) da_push_back(&a, rng_range(1, 99));

    char status[256] = "Try 'push 42', then 'ins 0 7' to watch elements shift, "
                       "or 'fill 20' to watch capacity double.";
    unsigned char colors[4096];
    Cmd cmd;

    for (;;) {
        ui_clear();
        ui_title("Dynamic array", "contiguous memory + doubling growth   (src/ds/dynarray.c)");
        printf("  size = %s%zu%s   capacity = %s%zu%s   reallocations so far = %zu   "
               "unused slots = %zu\n\n",
               C_BOLD, a.size, C_RESET, C_BOLD, a.capacity, C_RESET,
               a.grow_count, a.capacity - a.size);

        size_t shown = a.capacity < 4096 ? a.capacity : 4096;
        ArrayView v = { a.data, shown, a.size, NULL, colors, NULL, 1 };
        array_draw(&v);
        memset(colors, HL_NONE, sizeof colors);

        demo_prompt(&cmd, status,
                    "push <v> | pop | ins <i> <v> | del <i> | get <i> | set <i> <v> | "
                    "find <v> | fill <n> | clear");

        int x, y;
        size_t before_cap = a.capacity;
        if (cmd_is(&cmd, "q")) break;
        else if (cmd_is(&cmd, "?")) demo_show_card(&CARD);
        else if (cmd_is(&cmd, "push") && cmd_int(&cmd, 1, &x)) {
            da_push_back(&a, x);
            colors[a.size - 1] = HL_GREEN;
            if (a.capacity != before_cap)
                snprintf(status, sizeof status, "Array was full: allocated %zu slots, copied %zu "
                         "elements, then appended %d. This O(n) copy is rare, so pushes are "
                         "O(1) amortized.", a.capacity, a.size - 1, x);
            else
                snprintf(status, sizeof status, "Appended %d into a spare slot: O(1), nothing moved.", x);
        } else if (cmd_is(&cmd, "pop")) {
            if (da_pop_back(&a, &x)) snprintf(status, sizeof status, "Popped %d from the end: O(1).", x);
            else snprintf(status, sizeof status, "Array is empty.");
        } else if (cmd_is(&cmd, "ins") && cmd_int(&cmd, 1, &x) && cmd_int(&cmd, 2, &y)) {
            if (x < 0 || !da_insert(&a, (size_t)x, y)) {
                snprintf(status, sizeof status, "Index must be 0..%zu.", a.size);
            } else {
                for (size_t i = (size_t)x + 1; i < a.size && i < 4096; i++) colors[i] = HL_YELLOW;
                colors[x] = HL_GREEN;
                snprintf(status, sizeof status, "Inserted %d at index %d: shifted %zu element(s) "
                         "one slot right (yellow). Inserting near the front of a big array is O(n).",
                         y, x, a.size - 1 - (size_t)x);
            }
        } else if (cmd_is(&cmd, "del") && cmd_int(&cmd, 1, &x)) {
            if (x < 0 || !da_remove(&a, (size_t)x, &y)) {
                snprintf(status, sizeof status, "Index must be 0..%zu.", a.size ? a.size - 1 : 0);
            } else {
                for (size_t i = (size_t)x; i < a.size && i < 4096; i++) colors[i] = HL_YELLOW;
                snprintf(status, sizeof status, "Removed %d from index %d: shifted %zu element(s) "
                         "left (yellow).", y, x, a.size - (size_t)x);
            }
        } else if (cmd_is(&cmd, "get") && cmd_int(&cmd, 1, &x)) {
            if (x < 0 || (size_t)x >= a.size) snprintf(status, sizeof status, "Out of range.");
            else {
                colors[x] = HL_CYAN;
                snprintf(status, sizeof status, "a[%d] = %d. O(1): its address is simply "
                         "base + %d * %zu bytes, no searching.", x, da_get(&a, (size_t)x), x, sizeof(int));
            }
        } else if (cmd_is(&cmd, "set") && cmd_int(&cmd, 1, &x) && cmd_int(&cmd, 2, &y)) {
            if (x < 0 || (size_t)x >= a.size) snprintf(status, sizeof status, "Out of range.");
            else { da_set(&a, (size_t)x, y); colors[x] = HL_GREEN;
                   snprintf(status, sizeof status, "a[%d] = %d (O(1)).", x, y); }
        } else if (cmd_is(&cmd, "find") && cmd_int(&cmd, 1, &x)) {
            long idx = da_find(&a, x);
            if (idx >= 0) {
                for (long i = 0; i < idx && i < 4096; i++) colors[i] = HL_GRAY;
                colors[idx] = HL_GREEN;
                snprintf(status, sizeof status, "Found %d at index %ld after checking %ld element(s). "
                         "Unsorted array => linear scan, O(n).", x, idx, idx + 1);
            } else {
                snprintf(status, sizeof status, "%d not found after checking all %zu elements.", x, a.size);
            }
        } else if (cmd_is(&cmd, "fill") && cmd_int(&cmd, 1, &x) && x > 0 && x <= 500) {
            size_t grows = a.grow_count;
            for (int i = 0; i < x; i++) da_push_back(&a, rng_range(1, 99));
            snprintf(status, sizeof status, "Pushed %d random values; capacity grew %zu time(s), "
                     "now %zu. Notice capacity is always a power of two times 4.",
                     x, a.grow_count - grows, a.capacity);
        } else if (cmd_is(&cmd, "clear")) {
            da_free(&a);
            snprintf(status, sizeof status, "Freed the memory.");
        } else {
            snprintf(status, sizeof status, "Unknown command or missing number.");
        }
    }
    da_free(&a);
}
