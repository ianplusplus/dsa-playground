/*
 * stack.c - Stack (LIFO: last in, first out), backed by a growable array
 *
 * IDEA
 *   Like a pile of plates: you only ever touch the top.  An array is the
 *   natural home: the top is simply the last used slot, so push and pop
 *   never shift anything.
 *
 *        |  42  |  <- top  (data[size-1])
 *        |  17  |
 *        |   8  |
 *        +------+
 *
 * COST
 *   push / pop / peek .... O(1)  (push is amortized; see dynarray.c)
 *   search ............... O(n)  (but if you need search, you want a
 *                                 different structure)
 *
 * WHERE STACKS SHOW UP
 *   function calls (the "call stack"), undo history, matching brackets,
 *   depth-first search, evaluating expressions, backtracking.
 */
#include "ds/stack.h"
#include "common/util.h"

void stack_init(Stack *s)
{
    s->data = NULL;
    s->size = s->capacity = 0;
}

void stack_free(Stack *s)
{
    free(s->data);
    stack_init(s);
}

void stack_push(Stack *s, int value)
{
    if (s->size == s->capacity) {
        s->capacity = s->capacity ? s->capacity * 2 : 8;
        s->data = xrealloc(s->data, s->capacity * sizeof s->data[0]);
    }
    s->data[s->size++] = value;
}

int stack_pop(Stack *s, int *out)
{
    if (s->size == 0) return 0;
    s->size--;
    if (out) *out = s->data[s->size];
    return 1;
}

int stack_peek(const Stack *s, int *out)
{
    if (s->size == 0) return 0;
    *out = s->data[s->size - 1];
    return 1;
}
