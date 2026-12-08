/**
 * @file
 * @brief The round GUI's scenes on the C6-1.47's landscape frame,
 *        320 x 172 (dkr_face.h).
 *
 * Where things stand.  One top row, its middle on row TOP_Y (26, lower
 * where rings or ticks take more of the rim): the title tag from the
 * outline's left, its text in 12x24 down to 6x12 so it ends 8px short of
 * the pill's link bars; the link bars, the pill and the battery ending at
 * the outline's right.  The two hints, when the scene has one, stand in a
 * column right of column COL_X (212), centered on column 262 between the
 * top row and row COL_BOT (132), each in 8x16 or 6x12 on up to 3 lines,
 * with a 1px line at COL_X; the body
 * blocks then stand centered on column 104, else on column 160.  A body
 * block's row is the scene's row (the M5 face's 240 x 240) taken from
 * row 87 at 7/6, row 87 lying 30 rows under the top row's middle.  The
 * reading faces' cells stand in two rows of three (dkr_cell_at()).
 *
 * The ANGLE face (DIAL_FACE_ANGLE).  Block 0 (DEFLECTION) starts at column
 * LX (24) on row TOP_Y + 26; block 1, the numeral with its unit, ends 8px
 * left of COL_X with its middle on row 96; blocks 2 and 3 (TRAILING EDGE
 * and the travel, or HOLD TO ZERO) start at LX on the bottom row's
 * baseline, row 148, and the second hint ends there at column W - LX; the
 * blocks' fonts step down from their own, 10x20 at most, until the row
 * fits, the hint in
 * 8x16 and then in 6x12 at each step.  Block 4 and the
 * first hint stand in the right column.  Ring 0, the angle, is a bar 4px
 * tall along the top edge from the middle column, to the right for a
 * clockwise arc and to the left for an anticlockwise one, half a turn
 * taking the straight edge's half (W / 2 - DKR_OUTLINE_R, 104px); a mark
 * 2px wide and 8px tall stands at the middle.  Its track follows the
 * outline as every ring does.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <string.h>

#include "dk518_face.h"
#include "dkr_int.h"
#include "ui_theme.h"

/** @brief The frame, pixels. @{ */
#define W DKR_H
#define H DKR_W /**< height */
/** @} */
/** @brief The top row's middle row at the least. */
#define TOP_Y_MIN 26
/** @brief The hint column's divider column. */
#define COL_X 212
/** @brief The hint column's middle column. */
#define COL_MID 262
/** @brief The hint column's last row: the outline's corners start under
 *         it. */
#define COL_BOT 132
/** @brief The ANGLE face's left column of text, and the right one's end
 *         (W - LX). */
#define LX 24
/** @brief The ANGLE face's numeral's middle row. */
#define NUM_Y 96
/** @brief The ANGLE face's bottom row's baseline: the first row under it. */
#define BASE_Y 148
/** @brief Readings at half strength while SAFE: 50%. */
#define DIM_MIX 128u
/** @brief The angle bar's height and the mark's size, pixels. @{ */
#define BAR_H  4
#define MARK_W 2 /**< the mark's width */
#define MARK_H 8 /**< its height */
/** @} */

/** @brief The top row's middle row for a text inset.  @param in the inset
 *  @return the row */
static int top_y(int in)
{
    return in + 14 > TOP_Y_MIN ? in + 14 : TOP_Y_MIN;
}

/** @brief The first column a box of rows y to y + h - 1 starts at inside
 *  the outline.  @param y its top row @param h its height @param in the
 *  inset @return the column */
static int first_col(int y, int h, int in)
{
    int x = in;
    while (x < W / 2 && !dkr_inside(W, H, gfx_rect_make(x, y, 1, h), in)) {
        ++x;
    }
    return x;
}

/**
 * @brief The link bars, the pill and the battery at the top row's right.
 * @param r the renderer
 * @param c the canvas
 * @param s the scene
 * @param y the top row's middle
 * @return the link bars' first column
 */
static int draw_status(dkr_render_t *r, gfx_canvas_t *c,
                       const dial_scene_t *s, int y)
{
    const gfx_font_t *f = &gfx_font_10x20;
    const int pw = s->pill != DIAL_PILL_NONE
                       ? gfx_text_width(f, s->pill_text, 1) + DKR_PILL_PAD
                       : 2 * DKR_PILL_PAD;
    /* The battery's last column mirrors the bars' first: both inside. */
    const int end = W - first_col(y - 6, 14, r->text_in - 1);
    const int right = end - DKR_BATT_W - DKR_ICON_GAP - 1;
    const int left = right - pw + 1;
    dkr_icons(r, c, s, f, left, right, y);
    return left - DKR_ICON_GAP - DKR_BARS_W;
}

/**
 * @brief The title tag at the top row's left, its text in 12x24, else
 *        10x20, else 8x16, else 6x12 cut, ending 8px before @p limit.
 * @param r     the renderer
 * @param c     the canvas
 * @param s     the scene
 * @param y     the top row's middle
 * @param limit the first column it leaves free
 */
static void draw_tag(dkr_render_t *r, gfx_canvas_t *c, const dial_scene_t *s,
                     int y, int limit)
{
    static const gfx_font_t *const fonts[] = {
        &gfx_font_12x24, &gfx_font_10x20, &gfx_font_8x16, &gfx_font_6x12,
    };
    if (!s->has_title || s->title[0] == '\0') {
        return;
    }
    const int x = first_col(y - DKR_TAG_H / 2, DKR_TAG_H, r->text_in - 1);
    const int room = limit - 8 - x - DKR_TAG_PAD;
    char t[DK_TITLE_MAX + 1];
    const gfx_font_t *f = fonts[0];
    for (size_t k = 0; k < sizeof fonts / sizeof fonts[0]; ++k) {
        f = fonts[k];
        dk_text_copy(t, sizeof t, s->title);
        if (gfx_text_width(f, t, 1) <= room) {
            break;
        }
    }
    for (int cells = gfx_text_cells(t);
         cells > 0 && gfx_text_width(f, t, 1) > room; --cells) {
        t[gfx_text_prefix(s->title, cells - 1)] = '\0';
    }
    if (strcmp(t, s->title) != 0) {
        ++r->shortened;
    }
    const int w = gfx_text_width(f, t, 1) + DKR_TAG_PAD;
    gfx_fill_chamfer_rect_ex(c, x, y - DKR_TAG_H / 2, w, DKR_TAG_H, 0,
                             DKR_TAG_CUT, 0, DKR_TAG_CUT,
                             dkr_col(s->title_dim ? UI_C_PANEL_HI
                                                  : UI_C_ACCENT));
    dkr_put(r, c, f, t, x + DKR_TAG_PAD / 2, y + 1 - dkr_metric(f)->mid,
            dkr_col(s->title_dim ? UI_C_TEXT_DIM : UI_C_TEXT_ON_LIGHT), -1);
}

/** @brief A block's first font of the chain.  @param b the block
 *  @return the index into dkr_chain */
static int top_font(const dial_block_t *b)
{
    return b->font >= DIAL_FONT_BIG ? 5 : b->font + 1;
}

/** @brief An area of the frame.  @param x the column the lines stand on
 *  @param left the first column @param right the column after the last
 *  @param align DKR_AL_* @return the area */
static dkr_area_t area(int x, int left, int right, uint8_t align)
{
    const dkr_area_t a = { W, H, x, left, right, align };
    return a;
}

/**
 * @brief The hint column's lines: up to two texts stacked about the
 *        column's middle row, each on up to 3 lines.
 * @param r   the renderer
 * @param c   the canvas
 * @param b   the two blocks; one with no text leaves its place to the other
 * @param top the column's first row
 * @param bot the row after its last
 */
static void draw_column(dkr_render_t *r, gfx_canvas_t *c,
                        const dial_block_t *const b[2], int top, int bot)
{
    const dkr_area_t a = area(COL_MID, COL_X + 4, W, DKR_AL_CENTER);
    const bool both = b[0]->text[0] != '\0' && b[1]->text[0] != '\0';
    const int mid = (top + bot) / 2;
    const int q = (bot - top) / 4;
    for (int i = 0; i < 2; ++i) {
        const int y = both ? (i == 0 ? mid - q : mid + q) : mid;
        const int room = both ? q - 1 : 2 * q - 1;
        const int f = top_font(b[i]) < 1 ? top_font(b[i]) : 1;
        if (b[i]->text[0] == '\0') {
            continue;
        }
        dkr_block(r, c, &a, b[i], y, f, room);
    }
}

/** @brief A scene row on the landscape frame.  @param y the M5 row
 *  @param top the top row's middle @return the row here */
static int lrow(int y, int top)
{
    return top + 30 + (y - 87) * 7 / 6;
}

/**
 * @brief The rows free above and below a body block's middle for more
 *        lines, as dkr_draw.c's room_of() on the landscape rows: the top
 *        row bounds it above, the text area's bottom below.
 * @param s   the scene
 * @param i   the block
 * @param top the top row's middle
 * @param in  the text inset
 * @return rows, 0 or more; -1 for a focus or a numeral
 */
static int lroom(const dial_scene_t *s, int i, int top, int in)
{
    if (s->block[i].kind != DIAL_B_TEXT) {
        return -1;
    }
    const int y = lrow(s->block[i].y, top);
    int up = y - (top + 15);
    int down = H - in - 2 - y;
    for (int k = 0; k < DIAL_BLOCKS; ++k) {
        const dial_block_t *o = &s->block[k];
        if (k == i || o->text[0] == '\0') {
            continue;
        }
        const int oy = lrow(o->y, top);
        const int gap = oy > y ? oy - y : y - oy;
        const int free = o->kind == DIAL_B_NUMBER ? gap - 24
                         : o->kind == DIAL_B_FOCUS ? gap - 23 : gap / 2 - 1;
        if (oy <= y && free < up) {
            up = free;
        } else if (oy > y && free < down) {
            down = free;
        }
    }
    const int room = up < down ? up : down;
    return room > 0 ? room : 0;
}

/** @brief The hint column's divider.  @param c the canvas @param top its
 *  first row @param bot the row after its last */
static void divider(gfx_canvas_t *c, int top, int bot)
{
    gfx_fill_rect(c, COL_X, top, 1, bot - top, dkr_col(UI_C_PANEL_HI));
}

/**
 * @brief A face of body blocks: the blocks centered on the body's column,
 *        the hints in the right column; or the reading faces' cells with
 *        the hints in the right column's place below them.
 * @param r   the renderer
 * @param c   the canvas
 * @param s   the scene
 * @param top the top row's middle
 */
static void draw_stack(dkr_render_t *r, gfx_canvas_t *c,
                       const dial_scene_t *s, int top)
{
    const bool col = s->hint[0].text[0] != '\0'
                     || s->hint[1].text[0] != '\0';
    const int bot = H - r->text_in - 4;
    if (s->face == DIAL_FACE_READING) {
        for (int i = 0; i < DIAL_CELLS; ++i) {
            dkr_cell(r, c, s, i);
        }
        for (int i = 0; i < 2; ++i) {
            const dkr_area_t a = i == 0 ? area(W / 2 - 8, 0, W / 2 - 8,
                                               DKR_AL_RIGHT)
                                        : area(W / 2 + 8, W / 2 + 8, W,
                                               DKR_AL_LEFT);
            dkr_block(r, c, &a, &s->hint[i], bot - 6, 1, -1);
        }
        return;
    }
    const dkr_area_t a = col ? area(COL_X / 2, 0, COL_X - 4, DKR_AL_CENTER)
                             : area(W / 2, 0, W, DKR_AL_CENTER);
    for (int i = 0; i < DIAL_BLOCKS; ++i) {
        const dial_block_t *b = &s->block[i];
        dkr_block(r, c, &a, b, lrow(b->y, top), top_font(b),
                  lroom(s, i, top, r->text_in));
    }
    if (col) {
        const dial_block_t *const h[2] = { &s->hint[0], &s->hint[1] };
        divider(c, top + 20, COL_BOT - 2);
        draw_column(r, c, h, top + 18, COL_BOT);
    }
}

/**
 * @brief The ANGLE face's bottom row: blocks 2 and 3 from column LX, the
 *        second hint ending at W - LX, all on one baseline, their fonts
 *        stepped down together until the row fits.
 * @param r the renderer
 * @param c the canvas
 * @param s the scene
 */
static void bottom_row(dkr_render_t *r, gfx_canvas_t *c,
                       const dial_scene_t *s)
{
    const dial_block_t *const b[3] = { &s->block[2], &s->block[3],
                                       &s->hint[1] };
    const gfx_font_t *f[3] = { NULL, NULL, NULL };
    int w[3] = { 0, 0, 0 };
    bool fits = false;
    /* The blocks' fonts from their own, 10x20 at most, down, at each the
     * hint in 8x16, then in 6x12: the travel keeps its size before the
     * hint does. */
    for (int k = 5; k >= 0 && !fits; --k) {
        const int cap = k / 2;
        bool held = true;
        int total = 0;
        int parts = 0;
        for (int i = 0; i < 3; ++i) {
            const int top = i == 2 ? k % 2 : top_font(b[i]);
            f[i] = dkr_chain[top < cap || i == 2 ? top : cap];
            w[i] = gfx_text_width(f[i], b[i]->text, 1);
            held = held && dkr_holds(f[i], b[i]->text);
            if (w[i] > 0) {
                total += w[i] + (parts > 0 ? (i == 2 ? 12 : 8) : 0);
                ++parts;
            }
        }
        fits = held && total <= W - 2 * LX;
        /* Each part inside the outline: a tall font reaches the corners. */
        int x = LX;
        for (int i = 0; i < 3 && fits; ++i) {
            const int at = i == 2 ? W - LX - w[i] : x;
            const int y = BASE_Y - dkr_metric(f[i])->base;
            fits = dkr_inside(W, H, gfx_rect_make(at, y, w[i], f[i]->height),
                              r->text_in);
            x += w[i] > 0 ? w[i] + 8 : 0;
        }
    }
    if (!fits) {
        ++r->shortened;
        return;
    }
    int x = LX;
    for (int i = 0; i < 2; ++i) {
        if (w[i] > 0) {
            dkr_put(r, c, f[i], b[i]->text, x, BASE_Y - dkr_metric(f[i])->base,
                    dkr_col(b[i]->color), -1);
            x += w[i] + 8;
        }
    }
    dkr_put(r, c, f[2], b[2]->text, W - LX - w[2],
            BASE_Y - dkr_metric(f[2])->base, dkr_col(b[2]->color), -1);
}

/**
 * @brief Ring 0 of the ANGLE face as a bar along the top edge from the
 *        middle column, and the middle's mark.
 * @param c the canvas
 * @param s the scene
 */
static void angle_bar(gfx_canvas_t *c, const dial_scene_t *s)
{
    const dial_ring_t *g = &s->ring[0];
    const int y = DKR_RING_IN0;
    if (g->used && g->end > 0u) {
        const float share = fminf((float)g->end
                                  / ((float)GFX_RING_TURN / 2.0f), 1.0f);
        const int n = (int)lroundf(share * ((float)(W - 2 * DKR_OUTLINE_R) / 2.0f));
        const gfx_color_t fg = s->dim ? dk518_color(g->color, DIM_MIX)
                                      : dkr_col(g->color);
        gfx_fill_rect(c, g->ccw ? W / 2 - n : W / 2, y, n, BAR_H, fg);
    }
    gfx_fill_rect(c, W / 2 - MARK_W / 2, 0, MARK_W, MARK_H,
                  dkr_col(UI_C_TEXT_DIM));
}

/**
 * @brief The ANGLE face's columns (the file's comment).
 * @param r   the renderer
 * @param c   the canvas
 * @param s   the scene
 * @param top the top row's middle
 */
static void draw_angle(dkr_render_t *r, gfx_canvas_t *c,
                       const dial_scene_t *s, int top)
{
    const dkr_area_t lab = area(LX, 0, COL_X - 4, DKR_AL_LEFT);
    const dkr_area_t num = area(COL_X - 8, 0, COL_X - 4, DKR_AL_RIGHT);
    angle_bar(c, s);
    dkr_block(r, c, &lab, &s->block[0], top + 26, top_font(&s->block[0]),
              -1);
    dkr_block(r, c, &num, &s->block[1], NUM_Y, top_font(&s->block[1]), -1);
    bottom_row(r, c, s);
    const dial_block_t *const h[2] = { &s->block[4], &s->hint[0] };
    divider(c, top + 20, COL_BOT - 2);
    draw_column(r, c, h, top + 18, COL_BOT);
}

void dkr_land_full(dkr_render_t *r, gfx_canvas_t *c, const dial_scene_t *s)
{
    const bool angle = s->face == DIAL_FACE_ANGLE;
    const int top = top_y(r->text_in);
    gfx_clear(c, dkr_col(UI_C_BG));
    dkr_rim(c, s, angle);
    const int limit = draw_status(r, c, s, top);
    draw_tag(r, c, s, top, limit);
    if (angle) {
        draw_angle(r, c, s, top);
    } else {
        draw_stack(r, c, s, top);
    }
}
