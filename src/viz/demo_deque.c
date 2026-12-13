/*
 * demo_deque.c - Interactive view of ds/deque.c (ring buffer)
 */
#include "viz/demos.h"
#include "viz/draw.h"
#include "ds/deque.h"
#include "common/util.h"

#include <stdio.h>
#include <string.h>

static const OpCost OPS[] = {
    { "push/pop at front or back", "O(1) amortized" },
    { "get(i)",                    "O(1)  slot = (head + i) mod capacity" },
    { "insert in the middle",      "O(n)" },
};

static const InfoCard CARD = {
    "Queue / deque on a ring buffer", "src/ds/deque.c",
    "An array treated as a circle. A head index marks the front; removing from the front "
    "just moves head forward instead of shifting every element. When the end of the array "
    "is reached, positions wrap around to slot 0.",
    OPS, sizeof OPS / sizeof OPS[0],
    "FIFO queues (BFS, job queues, I/O buffers), sliding windows, or any time you need "
    "cheap operations at both ends plus array-speed iteration.",
    "You need sorted order, fast search, or frequent insertion in the middle."
};

static void draw_deque(const Deque *d, int changed_slot)
{
    if (d->capacity == 0) {
        printf("  %s(no buffer allocated yet)%s\n", C_GRAY, C_RESET);
        return;
    }
    unsigned char *filled = xcalloc(d->capacity, 1);
    unsigned char *colors = xcalloc(d->capacity, 1);
    const char **marks = xcalloc(d->capacity, sizeof *marks);
    for (size_t i = 0; i < d->size; i++) filled[(d->head + i) & (d->capacity - 1)] = 1;

    size_t tail = (d->head + d->size) & (d->capacity - 1);
    marks[d->head] = "H";
    if (d->size < d->capacity) marks[tail] = (tail == d->head) ? "H/T" : "T";
    if (changed_slot >= 0) colors[changed_slot] = HL_GREEN;

    printf("  %sraw slots in memory%s (H = head/front, T = tail: next free slot at the back)\n",
           C_BOLD, C_RESET);
    ArrayView v = { d->data, d->capacity, 0, filled, colors, marks, 1 };
    array_draw(&v);

    printf("\n  %slogical order%s  front ", C_BOLD, C_RESET);
    for (size_t i = 0; i < d->size; i++) printf("%s%d%s ", C_CYAN, dq_get(d, i), C_RESET);
    printf("back\n");
    if (d->size && d->head + d->size > d->capacity)
        printf("  %s(the contents wrap around the end of the array: that is the 'ring')%s\n",
               C_YELLOW, C_RESET);
    free(filled);
    free(colors);
    free(marks);
}

void demo_deque(void)
{
    Deque d;
    dq_init(&d);
    for (int i = 1; i <= 5; i++) dq_push_back(&d, i * 10);
    int x;
    dq_pop_front(&d, &x);
    dq_pop_front(&d, &x);

    char status[256] = "Two items were already popped from the front: see how H moved instead "
                       "of everything shifting. Keep doing 'pushb' to make it wrap around.";
    int changed = -1;
    Cmd cmd;

    for (;;) {
        ui_clear();
        ui_title("Queue / deque (ring buffer)", "O(1) at both ends   (src/ds/deque.c)");
        printf("  size = %s%zu%s   capacity = %s%zu%s   head = %zu\n\n",
               C_BOLD, d.size, C_RESET, C_BOLD, d.capacity, C_RESET, d.head);
        draw_deque(&d, changed);
        changed = -1;

        demo_prompt(&cmd, status, "pushb <v> | pushf <v> | popf | popb | clear");
        size_t cap_before = d.capacity;
        if (cmd_is(&cmd, "q")) break;
        else if (cmd_is(&cmd, "?")) demo_show_card(&CARD);
        else if (cmd_is(&cmd, "pushb") && cmd_int(&cmd, 1, &x)) {
            dq_push_back(&d, x);
            changed = (int)((d.head + d.size - 1) & (d.capacity - 1));
            if (d.capacity != cap_before)
                snprintf(status, sizeof status, "Buffer was full: allocated %zu slots and copied "
                         "the elements in logical order (unwrapped, head back to 0).", d.capacity);
            else
                snprintf(status, sizeof status, "Wrote %d at the tail slot %d and advanced T "
                         "(wrapping to 0 past the end). Enqueue = O(1).", x, changed);
        } else if (cmd_is(&cmd, "pushf") && cmd_int(&cmd, 1, &x)) {
            dq_push_front(&d, x);
            changed = (int)d.head;
            snprintf(status, sizeof status, "Moved H one slot backwards (wrapping) and wrote %d "
                     "there. O(1): nothing shifted.", x);
        } else if (cmd_is(&cmd, "popf")) {
            if (dq_pop_front(&d, &x))
                snprintf(status, sizeof status, "Dequeued %d: just advanced H. A plain array would "
                         "have shifted all %zu remaining elements left.", x, d.size);
            else snprintf(status, sizeof status, "Empty.");
        } else if (cmd_is(&cmd, "popb")) {
            if (dq_pop_back(&d, &x)) snprintf(status, sizeof status, "Removed %d from the back. O(1).", x);
            else snprintf(status, sizeof status, "Empty.");
        } else if (cmd_is(&cmd, "clear")) {
            dq_free(&d);
            snprintf(status, sizeof status, "Cleared.");
        } else {
            snprintf(status, sizeof status, "Unknown command or missing number.");
        }
    }
    dq_free(&d);
}
