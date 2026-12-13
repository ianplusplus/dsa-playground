/*
 * linked_list.c - Singly linked list with head and tail pointers
 *
 * IDEA
 *   Each element lives in its own separately allocated "node" that stores
 *   the value plus a pointer to the next node.  Nodes can be anywhere in
 *   memory; the pointers chain them together.
 *
 *     head                                   tail
 *      |                                      |
 *      v                                      v
 *    [ 7 | *-]--> [ 3 | *-]--> [ 9 | *-]--> [ 4 | / ]
 *
 * COST
 *   push_front / pop_front ...... O(1)   just re-point head
 *   push_back ................... O(1)   thanks to the tail pointer
 *   insert/remove after a node .. O(1)   if you already hold the node
 *   get(i) / find(value) ........ O(n)   must walk from the head
 *
 * THE CATCH
 *   Big-O says lists are great at insertion, but every step of a walk is a
 *   pointer dereference to a possibly far-away address (a likely cache
 *   miss).  Iterating a list is often 3-20x slower than an array even
 *   though both are O(n).  Each node also carries an 8-byte pointer plus
 *   malloc overhead.
 */
#include "ds/linked_list.h"
#include "common/util.h"

static ListNode *node_new(int value, ListNode *next)
{
    ListNode *n = xmalloc(sizeof *n);
    n->value = value;
    n->next = next;
    return n;
}

void ll_init(LinkedList *list)
{
    list->head = list->tail = NULL;
    list->size = 0;
}

void ll_free(LinkedList *list)
{
    ListNode *cur = list->head;
    while (cur) {
        ListNode *next = cur->next;   /* save before freeing! */
        free(cur);
        cur = next;
    }
    ll_init(list);
}

void ll_push_front(LinkedList *list, int value)
{
    list->head = node_new(value, list->head);
    if (!list->tail) list->tail = list->head;     /* list was empty */
    list->size++;
}

void ll_push_back(LinkedList *list, int value)
{
    ListNode *n = node_new(value, NULL);
    if (list->tail) list->tail->next = n;
    else            list->head = n;              /* list was empty */
    list->tail = n;
    list->size++;
}

int ll_pop_front(LinkedList *list, int *out)
{
    ListNode *old = list->head;
    if (!old) return 0;
    if (out) *out = old->value;
    list->head = old->next;
    if (!list->head) list->tail = NULL;          /* list is now empty */
    free(old);
    list->size--;
    return 1;
}

int ll_insert_at(LinkedList *list, size_t index, int value)
{
    if (index > list->size) return 0;
    if (index == 0)          { ll_push_front(list, value); return 1; }
    if (index == list->size) { ll_push_back(list, value);  return 1; }

    /* Walk to the node just BEFORE the insertion point: O(index). */
    ListNode *prev = list->head;
    for (size_t i = 0; i + 1 < index; i++)
        prev = prev->next;

    prev->next = node_new(value, prev->next);   /* the O(1) splice */
    list->size++;
    return 1;
}

int ll_remove_value(LinkedList *list, int value)
{
    ListNode *prev = NULL, *cur = list->head;
    while (cur && cur->value != value) {
        prev = cur;
        cur = cur->next;
    }
    if (!cur) return 0;

    if (prev) prev->next = cur->next;           /* bypass cur */
    else      list->head = cur->next;
    if (cur == list->tail) list->tail = prev;
    free(cur);
    list->size--;
    return 1;
}

long ll_find(const LinkedList *list, int value)
{
    long i = 0;
    for (const ListNode *n = list->head; n; n = n->next, i++)
        if (n->value == value) return i;
    return -1;
}

int ll_get(const LinkedList *list, size_t index, int *out)
{
    if (index >= list->size) return 0;
    const ListNode *n = list->head;
    while (index--) n = n->next;                /* the O(n) walk */
    *out = n->value;
    return 1;
}

/*
 * Reverse in place: the classic interview question.
 * Walk the list once, flipping each `next` pointer to point backwards.
 *
 *   before:  NULL   1 -> 2 -> 3 -> NULL
 *   step:    prev   cur  next
 */
void ll_reverse(LinkedList *list)
{
    ListNode *prev = NULL, *cur = list->head;
    list->tail = list->head;
    while (cur) {
        ListNode *next = cur->next;   /* remember the rest of the list */
        cur->next = prev;             /* flip this pointer             */
        prev = cur;                   /* advance both                  */
        cur = next;
    }
    list->head = prev;
}
