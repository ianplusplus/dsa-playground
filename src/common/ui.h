/*
 * ui.h - Terminal helpers shared by every demo: colors, menus, prompts.
 *
 * Nothing in here is about data structures.  It is plumbing, kept apart
 * so the files in src/ds and src/algo stay readable.  Everything is plain
 * ANSI escape codes, so no external library (like ncurses) is required.
 */
#ifndef UI_H
#define UI_H

#include <stddef.h>

/* ---- global settings, set from command-line flags in main.c ---------- */
extern int g_use_color;   /* 0 = never print ANSI color codes            */
extern int g_use_ascii;   /* 1 = plain ASCII instead of Unicode box lines */

/* ---- colors: each returns "" when colors are disabled ---------------- */
enum {
    COL_RESET, COL_BOLD, COL_DIM, COL_RED, COL_GREEN, COL_YELLOW,
    COL_BLUE, COL_MAGENTA, COL_CYAN, COL_GRAY, COL_INVERSE, COL_COUNT
};
const char *ui_c(int color);

#define C_RESET   ui_c(COL_RESET)
#define C_BOLD    ui_c(COL_BOLD)
#define C_DIM     ui_c(COL_DIM)
#define C_RED     ui_c(COL_RED)
#define C_GREEN   ui_c(COL_GREEN)
#define C_YELLOW  ui_c(COL_YELLOW)
#define C_BLUE    ui_c(COL_BLUE)
#define C_MAGENTA ui_c(COL_MAGENTA)
#define C_CYAN    ui_c(COL_CYAN)
#define C_GRAY    ui_c(COL_GRAY)

/* ---- line-drawing glyphs (Unicode, or ASCII with --ascii) ------------ */
enum {
    G_H, G_V, G_TL, G_TR, G_BL, G_BR,        /* ─ │ ┌ ┐ └ ┘ */
    G_TEE_UP, G_TEE_DOWN, G_TEE_RIGHT,       /* ┴ ┬ ├       */
    G_TEE_LEFT, G_CROSS,                      /* ┤ ┼         */
    G_BLOCK, G_DOT, G_COUNT                   /* █ ·         */
};
const char *ui_glyph(int glyph);

/* ---- screen ------------------------------------------------------------ */
void ui_clear(void);              /* clear screen, cursor to top-left       */
void ui_cursor_home(void);        /* cursor to top-left (for animation)     */
void ui_cursor_visible(int show);
void ui_sleep_ms(int ms);
int  ui_term_width(void);         /* columns, falls back to 100             */
void ui_title(const char *title, const char *subtitle);
void ui_hr(void);                 /* horizontal rule                        */
void ui_wrap(const char *text, int indent);  /* word-wrapped paragraph     */
void ui_wrap_hang(const char *text, int indent); /* same, first line not indented */

/* ---- input --------------------------------------------------------------
 * All input is line based.  End of input (Ctrl-D, or a pipe running dry)
 * exits the program cleanly, so the playground can also be scripted.     */
void ui_read_line(const char *prompt, char *buf, size_t size);
int  ui_ask_int(const char *prompt, int def, int lo, int hi);
int  ui_ask_yes_no(const char *prompt, int def);
void ui_pause(void);
int  ui_split(char *line, char **argv, int max);  /* in-place tokenizer   */

/* Menu: items beginning with '#' are section headers (not selectable).
 * Returns the 0-based index among selectable items, or -1 for "back". */
int  ui_menu(const char *title, const char *subtitle,
             const char *const *items, int count);

/* ---- "info card": complexity table + when to use / avoid ------------- */
typedef struct { const char *op; const char *cost; } OpCost;

typedef struct {
    const char   *name;
    const char   *file;        /* where the implementation lives */
    const char   *idea;        /* one-paragraph explanation       */
    const OpCost *ops;
    int           op_count;
    const char   *use_when;
    const char   *avoid_when;
} InfoCard;

void ui_card(const InfoCard *card);

#endif
