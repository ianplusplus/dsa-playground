/*
 * demo_util.c - Command-loop helpers shared by the interactive demos.
 */
#include "viz/demos.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int g_anim_delay_ms = 40;

void demo_prompt(Cmd *cmd, const char *status, const char *help)
{
    printf("\n");
    if (status && *status) {
        printf("  %s>>%s ", C_MAGENTA, C_RESET);
        ui_wrap_hang(status, 5);
    }
    printf("\n  %scommands:%s ", C_GRAY, C_RESET);
    printf("%s%s%s\n", C_GRAY, help, C_RESET);
    printf("  %s?%s info card   %sq%s back\n", C_YELLOW, C_RESET, C_YELLOW, C_RESET);
    do {
        ui_read_line("> ", cmd->line, sizeof cmd->line);
        cmd->argc = ui_split(cmd->line, cmd->argv, 8);
    } while (cmd->argc == 0);
}

int cmd_is(const Cmd *cmd, const char *name)
{
    return cmd->argc > 0 && strcmp(cmd->argv[0], name) == 0;
}

int cmd_int(const Cmd *cmd, int index, int *out)
{
    if (index >= cmd->argc) return 0;
    char *end;
    long v = strtol(cmd->argv[index], &end, 10);
    if (*end != '\0' || v < -999999 || v > 999999) return 0;
    *out = (int)v;
    return 1;
}

void demo_show_card(const InfoCard *card)
{
    ui_clear();
    ui_card(card);
    ui_pause();
}

void ask_anim_speed(void)
{
    static const char *const items[] = {
        "Slow    (150 ms per step)", "Medium  (40 ms per step)",
        "Fast    (8 ms per step)",   "Instant (just show the result)"
    };
    static const int delays[] = { 150, 40, 8, 0 };
    int choice = ui_menu("Animation speed", NULL, items, 4);
    if (choice >= 0) g_anim_delay_ms = delays[choice];
}
