/*
 * demo_stack.c - Interactive view of ds/stack.c, plus a real use:
 * checking that brackets in an expression are balanced.
 */
#include "viz/demos.h"
#include "viz/draw.h"
#include "ds/stack.h"
#include "common/rng.h"

#include <stdio.h>
#include <string.h>

static const OpCost OPS[] = {
    { "push / pop / peek", "O(1)" },
    { "search",            "O(n)  (not what stacks are for)" },
};

static const InfoCard CARD = {
    "Stack (LIFO)", "src/ds/stack.c",
    "Last in, first out: you only touch the top. Backed by an array, the top is just "
    "the last used slot, so push and pop never shift anything.",
    OPS, sizeof OPS / sizeof OPS[0],
    "Undo history, matching brackets/tags, depth-first search, backtracking, evaluating "
    "expressions, and anything that must be 'unwound' in reverse order.",
    "You need to access items in arrival order (use a queue) or by priority (use a heap)."
};

static void draw_stack(const Stack *s, int highlight_top)
{
    if (s->size == 0) printf("        %s(empty)%s\n", C_GRAY, C_RESET);
    size_t first = s->size > 12 ? s->size - 12 : 0;
    for (size_t i = s->size; i-- > first; ) {
        int top = i == s->size - 1;
        printf("        %s%s%s %s%s%5d%s  %s%s%s", C_GRAY, ui_glyph(G_V), C_RESET,
               top && highlight_top ? C_GREEN : "", top ? C_BOLD : "", s->data[i], C_RESET,
               C_GRAY, ui_glyph(G_V), C_RESET);
        if (top) printf("  %s<- top%s", C_MAGENTA, C_RESET);
        printf("\n");
    }
    if (first > 0) printf("        %s ... %zu more%s\n", C_GRAY, first, C_RESET);
    printf("        %s%s", C_GRAY, ui_glyph(G_BL));
    for (int k = 0; k < 8; k++) printf("%s", ui_glyph(G_H));
    printf("%s%s\n", ui_glyph(G_BR), C_RESET);
}

/* Bracket matcher: push openers, pop and compare on closers. */
static void bracket_check(const char *expr)
{
    Stack s;
    stack_init(&s);
    printf("\n  Checking: %s%s%s\n\n", C_BOLD, expr, C_RESET);
    int ok = 1;
    for (const char *p = expr; *p && ok; p++) {
        char ch = *p;
        if (ch == '(' || ch == '[' || ch == '{') {
            stack_push(&s, ch);
            printf("  read '%c'  -> push            ", ch);
        } else if (ch == ')' || ch == ']' || ch == '}') {
            char want = ch == ')' ? '(' : ch == ']' ? '[' : '{';
            int top;
            if (!stack_pop(&s, &top)) {
                printf("  read '%c'  -> %sstack empty: nothing to match!%s\n", ch, C_RED, C_RESET);
                ok = 0;
                break;
            }
            if (top != want) {
                printf("  read '%c'  -> pop '%c' %sMISMATCH%s\n", ch, top, C_RED, C_RESET);
                ok = 0;
                break;
            }
            printf("  read '%c'  -> pop '%c' matches  ", ch, top);
        } else {
            continue;
        }
        printf("stack: ");
        for (size_t i = 0; i < s.size; i++) printf("%c", s.data[i]);
        printf("\n");
        ui_sleep_ms(g_anim_delay_ms * 3);
    }
    if (ok && s.size) {
        printf("  %send of input but %zu opener(s) never closed%s\n", C_RED, s.size, C_RESET);
        ok = 0;
    }
    printf("\n  Result: %s%s%s\n", ok ? C_GREEN : C_RED, ok ? "BALANCED" : "NOT balanced", C_RESET);
    stack_free(&s);
    ui_pause();
}

void demo_stack(void)
{
    Stack s;
    stack_init(&s);
    for (int i = 0; i < 4; i++) stack_push(&s, rng_range(1, 99));

    char status[256] = "Push and pop, then try a real use: brackets {[()()]}  or  brackets (]";
    int fresh_top = 0;
    Cmd cmd;

    for (;;) {
        ui_clear();
        ui_title("Stack", "last in, first out   (src/ds/stack.c)");
        printf("  size = %s%zu%s\n\n", C_BOLD, s.size, C_RESET);
        draw_stack(&s, fresh_top);
        fresh_top = 0;

        demo_prompt(&cmd, status, "push <v> | pop | peek | brackets <expression> | clear");
        int x;
        if (cmd_is(&cmd, "q")) break;
        else if (cmd_is(&cmd, "?")) demo_show_card(&CARD);
        else if (cmd_is(&cmd, "push") && cmd_int(&cmd, 1, &x)) {
            stack_push(&s, x);
            fresh_top = 1;
            snprintf(status, sizeof status, "Pushed %d on top. O(1).", x);
        } else if (cmd_is(&cmd, "pop")) {
            if (stack_pop(&s, &x)) snprintf(status, sizeof status, "Popped %d: the most recent push comes out first.", x);
            else snprintf(status, sizeof status, "Stack is empty (underflow).");
        } else if (cmd_is(&cmd, "peek")) {
            if (stack_peek(&s, &x)) { fresh_top = 1; snprintf(status, sizeof status, "Top is %d (not removed).", x); }
            else snprintf(status, sizeof status, "Stack is empty.");
        } else if (cmd_is(&cmd, "brackets") && cmd.argc >= 2) {
            char expr[256] = "";
            for (int i = 1; i < cmd.argc; i++) {
                strncat(expr, cmd.argv[i], sizeof expr - strlen(expr) - 1);
            }
            bracket_check(expr);
            snprintf(status, sizeof status, "Each opener is pushed; each closer must match the "
                     "top. The stack remembers what is still open, innermost first.");
        } else if (cmd_is(&cmd, "clear")) {
            stack_free(&s);
            snprintf(status, sizeof status, "Cleared.");
        } else {
            snprintf(status, sizeof status, "Unknown command or missing number.");
        }
    }
    stack_free(&s);
}
