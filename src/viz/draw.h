/*
 * draw.h - Reusable drawing helpers for the demos: a character canvas,
 * a binary-tree renderer, and an array-of-boxes renderer.
 */
#ifndef DRAW_H
#define DRAW_H

#include <stddef.h>

/* Highlight colors used by every drawing helper. */
enum { HL_NONE, HL_YELLOW, HL_GREEN, HL_RED, HL_CYAN, HL_MAGENTA, HL_GRAY, HL_BOLD, HL_BLUE };
const char *hl_color(int hl);

/* ---- canvas: a 2D grid of characters/glyphs with per-cell color ---- */
typedef struct {
    int            w, h;
    int           *cell;    /* >= 0: ASCII char;  < 0: glyph -(G_xxx + 1) */
    unsigned char *color;   /* HL_* per cell                              */
} Canvas;

Canvas *canvas_new(int w, int h);
void    canvas_free(Canvas *c);
void    canvas_text(Canvas *c, int row, int col, const char *s, int hl);
void    canvas_glyph(Canvas *c, int row, int col, int glyph, int hl);
void    canvas_print(const Canvas *c, int indent);

/* ---- binary tree renderer (works for BST, AVL, heap, ...) ----
 * Nodes are opaque pointers; the adapter tells us how to walk them. */
typedef struct {
    const void *(*left)(const void *node, void *ctx);
    const void *(*right)(const void *node, void *ctx);
    void        (*label)(const void *node, char *buf, size_t size, void *ctx);
    int         (*color)(const void *node, void *ctx);   /* may be NULL */
    void         *ctx;
} TreeView;

void tree_draw(const void *root, const TreeView *view);

/* ---- array renderer: a row of boxes with optional colors & markers ---- */
typedef struct {
    const int           *values;
    size_t               count;    /* boxes to draw                           */
    size_t               used;     /* boxes >= used are drawn empty (unless   */
    const unsigned char *filled;   /*   `filled` is given: per-box flag)      */
    const unsigned char *colors;   /* per-box HL_* (optional)                 */
    const char *const   *marks;    /* per-box label under the box (optional)  */
    int                  show_index;
} ArrayView;

void array_draw(const ArrayView *view);

#endif
