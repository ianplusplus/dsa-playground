/*
 * ui.c - Terminal plumbing.  See ui.h.  Not needed to understand any
 * data structure; feel free to skip this file.
 */
#include "common/ui.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

int g_use_color = 1;
int g_use_ascii = 0;

const char *ui_c(int color)
{
    static const char *codes[COL_COUNT] = {
        "\x1b[0m", "\x1b[1m", "\x1b[2m", "\x1b[31m", "\x1b[32m", "\x1b[33m",
        "\x1b[34m", "\x1b[35m", "\x1b[36m", "\x1b[90m", "\x1b[7m"
    };
    if (!g_use_color || color < 0 || color >= COL_COUNT) return "";
    return codes[color];
}

const char *ui_glyph(int glyph)
{
    static const char *uni[G_COUNT] = {
        "\xe2\x94\x80", "\xe2\x94\x82", "\xe2\x94\x8c", "\xe2\x94\x90",
        "\xe2\x94\x94", "\xe2\x94\x98", "\xe2\x94\xb4", "\xe2\x94\xac",
        "\xe2\x94\x9c", "\xe2\x94\xa4", "\xe2\x94\xbc",
        "\xe2\x96\x88", "\xc2\xb7"
    };
    static const char *ascii[G_COUNT] = {
        "-", "|", "+", "+", "+", "+", "+", "+", "+", "+", "+", "#", "."
    };
    if (glyph < 0 || glyph >= G_COUNT) return "?";
    return g_use_ascii ? ascii[glyph] : uni[glyph];
}

void ui_clear(void)          { if (g_use_color) printf("\x1b[2J\x1b[H"); else printf("\n\n"); }
void ui_cursor_home(void)    { if (g_use_color) printf("\x1b[H"); }
void ui_cursor_visible(int s){ if (g_use_color) printf(s ? "\x1b[?25h" : "\x1b[?25l"); }

void ui_sleep_ms(int ms)
{
    if (ms <= 0) return;
    struct timespec ts = { ms / 1000, (long)(ms % 1000) * 1000000L };
    fflush(stdout);
    nanosleep(&ts, NULL);
}

int ui_term_width(void)
{
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 20)
        return ws.ws_col;
    const char *env = getenv("COLUMNS");
    if (env && atoi(env) > 20) return atoi(env);
    return 100;
}

void ui_hr(void)
{
    int w = ui_term_width();
    if (w > 100) w = 100;
    printf("%s", C_GRAY);
    for (int i = 0; i < w; i++) printf("%s", ui_glyph(G_H));
    printf("%s\n", C_RESET);
}

void ui_title(const char *title, const char *subtitle)
{
    printf("%s%s %s %s\n", C_BOLD, ui_c(COL_INVERSE), title, C_RESET);
    if (subtitle && *subtitle) printf("%s%s%s\n", C_GRAY, subtitle, C_RESET);
    printf("\n");
}

/* Word-wrap `text`.  If `hanging` is set the first line is NOT indented
 * (the caller already printed a prefix of `indent` columns). */
static void wrap_impl(const char *text, int indent, int hanging)
{
    int width = ui_term_width();
    if (width > 100) width = 100;
    width -= indent + 1;
    if (width < 30) width = 30;

    const char *p = text;
    int first = 1;
    while (*p) {
        const char *line_end = strchr(p, '\n');      /* respect explicit newlines */
        size_t remaining = line_end ? (size_t)(line_end - p) : strlen(p);

        if (!(first && hanging)) printf("%*s", indent, "");
        first = 0;
        if ((int)remaining <= width) {
            printf("%.*s\n", (int)remaining, p);
            p += remaining;
            if (*p == '\n') p++;
            continue;
        }
        int cut = width;                              /* last space that fits */
        while (cut > 0 && p[cut] != ' ') cut--;
        if (cut == 0) cut = width;
        printf("%.*s\n", cut, p);
        p += cut;
        while (*p == ' ') p++;
    }
}

void ui_wrap(const char *text, int indent)      { wrap_impl(text, indent, 0); }
void ui_wrap_hang(const char *text, int indent) { wrap_impl(text, indent, 1); }

void ui_read_line(const char *prompt, char *buf, size_t size)
{
    if (prompt) printf("%s%s%s", C_CYAN, prompt, C_RESET);
    fflush(stdout);
    if (!fgets(buf, (int)size, stdin)) {
        printf("\n");
        ui_cursor_visible(1);
        exit(0);                      /* end of input: leave gracefully */
    }
    buf[strcspn(buf, "\r\n")] = '\0';
}

int ui_ask_int(const char *prompt, int def, int lo, int hi)
{
    char buf[64], full[256];
    snprintf(full, sizeof full, "%s [%d]: ", prompt, def);
    for (;;) {
        ui_read_line(full, buf, sizeof buf);
        if (buf[0] == '\0') return def;
        char *end;
        long v = strtol(buf, &end, 10);
        if (*end == '\0' && v >= lo && v <= hi) return (int)v;
        printf("  please enter a number from %d to %d\n", lo, hi);
    }
}

int ui_ask_yes_no(const char *prompt, int def)
{
    char buf[32], full[256];
    snprintf(full, sizeof full, "%s %s ", prompt, def ? "[Y/n]" : "[y/N]");
    ui_read_line(full, buf, sizeof buf);
    if (buf[0] == '\0') return def;
    return tolower((unsigned char)buf[0]) == 'y';
}

void ui_pause(void)
{
    char buf[16];
    ui_read_line("\n  press Enter to continue...", buf, sizeof buf);
}

int ui_split(char *line, char **argv, int max)
{
    int n = 0;
    char *p = line;
    while (*p && n < max) {
        while (isspace((unsigned char)*p)) p++;
        if (!*p) break;
        argv[n++] = p;
        while (*p && !isspace((unsigned char)*p)) p++;
        if (*p) *p++ = '\0';
    }
    return n;
}

int ui_menu(const char *title, const char *subtitle,
            const char *const *items, int count)
{
    int selectable = 0;
    for (int i = 0; i < count; i++) if (items[i][0] != '#') selectable++;

    for (;;) {
        ui_clear();
        ui_title(title, subtitle);
        int num = 0;
        for (int i = 0; i < count; i++) {
            if (items[i][0] == '#') {
                printf("\n  %s%s%s\n", C_BOLD, items[i] + 1, C_RESET);
            } else {
                num++;
                printf("   %s%2d%s  %s\n", C_YELLOW, num, C_RESET, items[i]);
            }
        }
        printf("\n   %s q%s  back / quit\n\n", C_YELLOW, C_RESET);

        char buf[32];
        ui_read_line("choose> ", buf, sizeof buf);
        if (buf[0] == 'q' || buf[0] == 'b' || buf[0] == '0') return -1;
        int v = atoi(buf);
        if (v >= 1 && v <= selectable) return v - 1;
    }
}

void ui_card(const InfoCard *c)
{
    printf("%s%s%s   %s(code: %s)%s\n\n", C_BOLD, c->name, C_RESET,
           C_GRAY, c->file, C_RESET);
    ui_wrap(c->idea, 2);
    printf("\n  %s%-34s %s%s\n", C_BOLD, "Operation", "Cost", C_RESET);
    for (int i = 0; i < c->op_count; i++)
        printf("  %-34s %s%s%s\n", c->ops[i].op, C_CYAN, c->ops[i].cost, C_RESET);
    printf("\n  %sUse it when:%s\n", C_GREEN, C_RESET);
    ui_wrap(c->use_when, 4);
    printf("  %sAvoid it when:%s\n", C_RED, C_RESET);
    ui_wrap(c->avoid_when, 4);
}
