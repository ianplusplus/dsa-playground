#ifndef LINKED_LIST_H
#define LINKED_LIST_H

#include <stddef.h>

typedef struct ListNode {
    int              value;
    struct ListNode *next;
} ListNode;

typedef struct {
    ListNode *head;   /* first node, or NULL when empty           */
    ListNode *tail;   /* last node: makes push_back O(1)          */
    size_t    size;
} LinkedList;

void ll_init(LinkedList *list);
void ll_free(LinkedList *list);
void ll_push_front(LinkedList *list, int value);
void ll_push_back(LinkedList *list, int value);
int  ll_pop_front(LinkedList *list, int *out);              /* 0 if empty  */
int  ll_insert_at(LinkedList *list, size_t index, int value);
int  ll_remove_value(LinkedList *list, int value);          /* first match */
long ll_find(const LinkedList *list, int value);            /* index or -1 */
int  ll_get(const LinkedList *list, size_t index, int *out);
void ll_reverse(LinkedList *list);

#endif
