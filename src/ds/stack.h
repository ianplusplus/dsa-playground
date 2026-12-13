#ifndef STACK_H
#define STACK_H

#include <stddef.h>

typedef struct {
    int    *data;
    size_t  size;      /* number of items; data[size-1] is the top */
    size_t  capacity;
} Stack;

void stack_init(Stack *s);
void stack_free(Stack *s);
void stack_push(Stack *s, int value);
int  stack_pop(Stack *s, int *out);         /* 0 if empty */
int  stack_peek(const Stack *s, int *out);  /* 0 if empty */
static inline int stack_empty(const Stack *s) { return s->size == 0; }

#endif
