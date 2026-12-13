/*
 * draw.c - Rendering helpers.  This is presentation code; the data
 * structures themselves live in src/ds and src/algo.
 */
#include "viz/draw.h"
#include "common/ui.h"
#include "common/util.h"

#include <stdio.h>
#include <string.h>

const char *hl_color(int hl)
{
    switch (hl) {
    case HL_YELLOW:  return ui_c(COL_YELLOW);
    case HL_GREEN:   return ui_c(COL_GREEN);
    case HL_RED:     return ui_c(COL_RED);
    case HL_CYAN:    return ui_c(COL_CYAN);
    case HL_MAGENTA: return ui_c(COL_MAGENTA);
    case HL_GRAY:    return ui_c(COL_GRAY);
    case HL_BOLD:    return ui_c(COL_BOLD);
    case HL_BLUE:    return ui_c(COL_BLUE);
    default:         return "";
    }
}

/* ======================= canvas ======================= */

Canvas *canvas_new(int w, int h)
{
    Canvas *c = xmalloc(sizeof *c);
    c->w = w;
    c->h = h;
    c->cell = xmalloc((size_t)(w * h) * sizeof(int));
    c->color = xcalloc((size_t)(w * h), 1);
    for (int i = 0; i < w * h; i++) c->cell[i] = ' ';
    return c;
}

void canvas_free(Canvas *c)
{
    if (!c) return;
    free(c->cell);
    free(c->color);
    free(c);
}

void canvas_text(Canvas *c, int row, int col, const char *s, int hl)
{
    if (row < 0 || row >= c->h) return;
    for (; *s; s++, col++) {
        if (col < 0 || col >= c->w) continue;
        c->cell[row * c->w + col] = (unsigned char)*s;
        c->color[row * c->w + col] = (unsigned char)hl;
    }
}

void canvas_glyph(Canvas *c, int row, int col, int glyph, int hl)
{
    if (row < 0 || row >= c->h || col < 0 || col >= c->w) return;
    c->cell[row * c->w + col] = -(glyph + 1);
    c->color[row * c->w + col] = (unsigned char)hl;
}

void canvas_print(const Canvas *c, int indent)
{
    for (int r = 0; r < c->h; r++) {
        int last = c->w - 1;                       /* trim trailing blanks */
        while (last >= 0 && c->cell[r * c->w + last] == ' ') last--;
        printf("%*s", indent, "");
        int cur = HL_NONE;
        for (int x = 0; x <= last; x++) {
            int hl = c->color[r * c->w + x];
            if (hl != cur) {
                printf("%s%s", C_RESET, hl_color(hl));
                cur = hl;
            }
            int v = c->cell[r * c->w + x];
            if (v >= 0) putchar(v);
            else        fputs(ui_glyph(-v - 1), stdout);
        }
        printf("%s\n", C_RESET);
    }
}

/* ======================= tree renderer =======================
 *
 * Layout trick: give every node its own column range in IN-ORDER
 * sequence.  In-order = left subtree, node, right subtree, which is
 * exactly left-to-right on screen, so nodes can never overlap and every
 * parent sits horizontally between its subtrees.  Depth picks the row.
 *
 *          8
 *     ┌────┴───┐        row 2*depth     : labels
 *     3        10       row 2*depth + 1 : connectors
 *   ┌─┴─┐        └──┐
 *   1   6           14
 */
#define TREE_MAX_NODES 80

typedef struct {
    int  depth, x, width, center;
    int  left, right;          /* indices into the node table, -1 = none */
    int  hl;
    char label[16];
} TNode;

typedef struct {
    const TreeView *v;
    TNode nodes[TREE_MAX_NODES];
    int   count, cursor, max_depth, overflow;
} TreeLayout;

static int layout_rec(TreeLayout *L, const void *node, int depth)
{
    if (!node) return -1;
    if (L->count >= TREE_MAX_NODES || depth > 12) { L->overflow = 1; return -1; }

    int left = layout_rec(L, L->v->left(node, L->v->ctx), depth + 1);
    if (L->count >= TREE_MAX_NODES) { L->overflow = 1; return -1; }

    int idx = L->count++;
    TNode *t = &L->nodes[idx];
    L->v->label(node, t->label, sizeof t->label, L->v->ctx);
    t->depth = depth;
    t->width = (int)strlen(t->label);
    t->x = L->cursor;
    t->center = t->x + (t->width - 1) / 2;
    t->hl = L->v->color ? L->v->color(node, L->v->ctx) : HL_NONE;
    L->cursor += t->width + 1;
    if (depth > L->max_depth) L->max_depth = depth;

    int right = layout_rec(L, L->v->right(node, L->v->ctx), depth + 1);
    L->nodes[idx].left = left;      /* re-index: array may not move, but be explicit */
    L->nodes[idx].right = right;
    return idx;
}

/* Fallback for big trees: rotated 90 degrees, root on the left. */
static void sideways_rec(const TreeView *v, const void *node, char *prefix,
                         size_t plen, int is_tail, int depth)
{
    if (!node || depth > 40) return;
    const void *r = v->right(node, v->ctx), *l = v->left(node, v->ctx);
    size_t add = strlen(is_tail ? "|   " : "    ");

    if (r && plen + 8 < 256) {
        strcpy(prefix + plen, is_tail ? "|   " : "    ");
        sideways_rec(v, r, prefix, plen + add, 0, depth + 1);
        prefix[plen] = '\0';
    }
    char label[16];
    v->label(node, label, sizeof label, v->ctx);
    int hl = v->color ? v->color(node, v->ctx) : HL_NONE;
    printf("  %s%s%s%s%s%s\n", C_GRAY, prefix, is_tail ? "`-- " : ".-- ",
           C_RESET, hl_color(hl), label);
    printf("%s", C_RESET);
    if (l && plen + 8 < 256) {
        strcpy(prefix + plen, is_tail ? "    " : "|   ");
        sideways_rec(v, l, prefix, plen + add, 1, depth + 1);
        prefix[plen] = '\0';
    }
}

void tree_draw(const void *root, const TreeView *v)
{
    if (!root) {
        printf("  %s(empty tree)%s\n", C_GRAY, C_RESET);
        return;
    }
    TreeLayout *L = xcalloc(1, sizeof *L);
    L->v = v;
    layout_rec(L, root, 0);

    if (L->overflow || L->cursor > ui_term_width() - 4) {
        if (L->overflow && L->count >= TREE_MAX_NODES) {
            printf("  %s(tree too large for the top-down view; showing it sideways,"
                   " root on the left)%s\n", C_GRAY, C_RESET);
        } else {
            printf("  %s(tree too wide/deep for the top-down view; showing it sideways,"
                   " root on the left)%s\n", C_GRAY, C_RESET);
        }
        char prefix[256] = "";
        sideways_rec(v, root, prefix, 0, 1, 0);
        free(L);
        return;
    }

    Canvas *c = canvas_new(L->cursor, L->max_depth * 2 + 1);
    for (int i = 0; i < L->count; i++) {
        TNode *t = &L->nodes[i];
        int row = t->depth * 2;
        canvas_text(c, row, t->x, t->label, t->hl);
        if (t->left < 0 && t->right < 0) continue;

        /* connector row: ┌───┴───┐ (or ┘ / └ when one child is missing) */
        int lc = t->left  >= 0 ? L->nodes[t->left].center  : t->center;
        int rc = t->right >= 0 ? L->nodes[t->right].center : t->center;
        for (int x = lc; x <= rc; x++) canvas_glyph(c, row + 1, x, G_H, HL_GRAY);
        if (t->left >= 0)  canvas_glyph(c, row + 1, lc, G_TL, HL_GRAY);
        if (t->right >= 0) canvas_glyph(c, row + 1, rc, G_TR, HL_GRAY);
        int joint = (t->left >= 0 && t->right >= 0) ? G_TEE_UP
                  : (t->left >= 0) ? G_BR : G_BL;
        canvas_glyph(c, row + 1, t->center, joint, HL_GRAY);
    }
    canvas_print(c, 2);
    canvas_free(c);
    free(L);
}

/* ======================= array renderer ======================= */

void array_draw(const ArrayView *v)
{
    if (v->count == 0) {
        printf("  %s(no slots allocated)%s\n", C_GRAY, C_RESET);
        return;
    }
    /* box width from the widest value */
    int width = 3;
    for (size_t i = 0; i < v->count; i++) {
        int filled = v->filled ? v->filled[i] : i < v->used;
        if (!filled) continue;
        char buf[16];
        int len = snprintf(buf, sizeof buf, "%d", v->values[i]);
        if (len + 2 > width) width = len + 2;
    }
    if (v->marks)
        for (size_t i = 0; i < v->count; i++)
            if (v->marks[i] && (int)strlen(v->marks[i]) + 1 > width)
                width = (int)strlen(v->marks[i]) + 1;

    int per_row = (ui_term_width() - 6) / (width + 1);
    if (per_row < 1) per_row = 1;

    for (size_t start = 0; start < v->count; start += (size_t)per_row) {
        size_t end = start + (size_t)per_row;
        if (end > v->count) end = v->count;

        if (v->show_index) {
            printf("  %s", C_GRAY);
            for (size_t i = start; i < end; i++) printf(" %*zu", width, i);
            printf("%s\n", C_RESET);
        }
        /* top border */
        printf("  %s%s", C_GRAY, ui_glyph(G_TL));
        for (size_t i = start; i < end; i++) {
            for (int k = 0; k < width; k++) printf("%s", ui_glyph(G_H));
            printf("%s", ui_glyph(i + 1 < end ? G_TEE_DOWN : G_TR));
        }
        printf("%s\n  ", C_RESET);
        /* values */
        printf("%s%s%s", C_GRAY, ui_glyph(G_V), C_RESET);
        for (size_t i = start; i < end; i++) {
            int filled = v->filled ? v->filled[i] : i < v->used;
            int hl = v->colors ? v->colors[i] : HL_NONE;
            if (filled) {
                char buf[16];
                int len = snprintf(buf, sizeof buf, "%d", v->values[i]);
                int pad_l = (width - len) / 2, pad_r = width - len - pad_l;
                printf("%*s%s%s%s%s%*s", pad_l, "", hl_color(hl), hl ? C_BOLD : "",
                       buf, C_RESET, pad_r, "");
            } else {
                int pad_l = (width - 1) / 2;
                printf("%*s%s%s%s%*s", pad_l, "", C_GRAY, ui_glyph(G_DOT), C_RESET,
                       width - 1 - pad_l, "");
            }
            printf("%s%s%s", C_GRAY, ui_glyph(G_V), C_RESET);
        }
        /* bottom border */
        printf("\n  %s%s", C_GRAY, ui_glyph(G_BL));
        for (size_t i = start; i < end; i++) {
            for (int k = 0; k < width; k++) printf("%s", ui_glyph(G_H));
            printf("%s", ui_glyph(i + 1 < end ? G_TEE_UP : G_BR));
        }
        printf("%s\n", C_RESET);
        /* markers */
        if (v->marks) {
            int any = 0;
            for (size_t i = start; i < end; i++) if (v->marks[i]) any = 1;
            if (any) {
                printf("  ");
                for (size_t i = start; i < end; i++) {
                    const char *m = v->marks[i] ? v->marks[i] : "";
                    int len = (int)strlen(m);
                    int pad_l = (width + 1 - len) / 2;
                    printf("%*s%s%s%s%*s", pad_l, "", C_MAGENTA, m, C_RESET,
                           width + 1 - len - pad_l, "");
                }
                printf("\n");
            }
        }
    }
}
