/*
 * demos.h - One interactive demo per topic, plus small shared helpers.
 */
#ifndef DEMOS_H
#define DEMOS_H

#include "common/ui.h"

void demo_dynarray(void);
void demo_linked_list(void);
void demo_stack(void);
void demo_deque(void);
void demo_hash_table(void);
void demo_heap(void);
void demo_bst(void);
void demo_avl(void);
void demo_trie(void);
void demo_union_find(void);
void demo_sorting(void);
void demo_selection(void);
void demo_wmedian_animate(int pivot_rule, int sorted_input);  /* demo_wmedian.c */
void demo_wmedian_town(void);
void demo_searching(void);
void demo_graphs(void);
void demo_pathfinding(void);
void demo_code_map(void);

/* ---- helpers shared by the interactive command loops ---- */
typedef struct {
    char  line[256];
    char *argv[8];
    int   argc;
} Cmd;

/* Print the status line and the command help, then read one command. */
void demo_prompt(Cmd *cmd, const char *status, const char *help);
int  cmd_is(const Cmd *cmd, const char *name);          /* argv[0] == name   */
int  cmd_int(const Cmd *cmd, int index, int *out);      /* 1 if parsed       */
void demo_show_card(const InfoCard *card);              /* card + pause      */

/* Animation speed shared by the animated demos (ms per step). */
extern int g_anim_delay_ms;
void ask_anim_speed(void);

#endif
