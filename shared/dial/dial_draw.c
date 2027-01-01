/**
 * @file
 * @brief The faces drawn from a scene, in full or by what changed.  See
 *        include/dial_face.h.
 *
 * The display's rows fall into bands that a repaint clears and draws
 * alone: the title tag (32 to 51, drawn in full only), the pill's row (56
 * to 77), the body (78 to 176, or the six cells there on a reading face)
 * and the press hints (177 to 206).  A band is cleared only inside radius
 * DIAL_R_CLEAR, so the rings, the rim ticks and the rim decorations
 * outside it are never touched by a clear.  The rings and the ticks are
 * painted onto a fixed background colour, so a repaint of one equals its
 * first paint.  The text's layout, the cells' and the rings' places, the
 * ticks and the dashes are dial_lay.h's, with the figures of dial_glass_240.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "dial_face.h"
#include "dial_lay.h"
#include "ui_theme.h"

/** @brief The display's center, continuous coordinates: a pixel's center
 *         is its index plus 0.5. */
#define MID 120
/** @brief The bands' rows, first and last. @{ */
#define BAND_PILL_Y0 56
#define BAND_PILL_Y1 77  /**< the pill's row, last */
#define BAND_BODY_Y0 78  /**< the body, first */
#define BAND_BODY_Y1 175 /**< the body, last: the bottom cells' last row */
#define BAND_HINT_Y0 176 /**< the hints, first: an umlaut's dots on the
                              first hint, at y 183, start here */
#define BAND_HINT_Y1 206 /**< the hints, last */
/** @} */
/** @brief The pill: middle row, height, padding, SAFE's width. @{ */
#define PILL_Y     66
#define PILL_H     19 /**< height */
#define PILL_PAD   12 /**< width beyond the text */
#define PILL_SAFE  76 /**< the least width while not ARMED */
#define ICON_GAP   6  /**< from the pill to an icon */
/** @} */
/** @brief The link bars: 4 of 3px at a 4px pitch, bottom row 72. @{ */
#define BARS_W      15
#define BARS_BOTTOM 72 /**< the bars' bottom row */
/** @} */
/** @brief The battery glyph: top row and size, the nub included. @{ */
#define BATT_Y 62
#define BATT_W 18 /**< width with the nub */
#define BATT_H 9  /**< height */
/** @} */
/** @brief The track: a ring's colour mixed this many 255ths onto the
 *         background (22%). */
#define TRACK_MIX 56u
/** @brief Readings at half strength while SAFE: 50%. */
#define DIM_MIX 128u

/** @brief This file's glass. */
#define GLASS (&dial_glass_240)

/** @brief A palette colour. @param id ui_color_id_t
 *  @return the colour, RGB565 */
static gfx_color_t col(uint8_t id)
{
    return dial_mix(id, 255u);
}

bool dial_box_inside(gfx_rect_t b, int r)
{
    return dial_lay_inside(GLASS, b, r);
}

/**
 * @brief Draw a placed line and tell the test.
 * @param r    the renderer
 * @param c    the canvas
 * @param l    the line
 * @param fg   its colour
 * @param cell the grid cell, or -1
 * @param band the band a partial draw clears for it
 */
static void draw_line(dial_render_t *r, gfx_canvas_t *c, const dial_line_t *l,
                      gfx_color_t fg, int cell, dial_band_t band)
{
    if (l->text[0] == '\0') {
        return;
    }
    gfx_text(c, l->x, l->y, l->text, l->font, fg, 1);
    if (r->seen != NULL) {
        const dial_seen_t t = { l->text, l->font, l->x, l->y, cell, band };
        r->seen(r->seen_ctx, &t);
    }
}

/* -------------------------------------------------------------- shapes */

/** @brief Whether a pixel's center lies within a radius of the display's
 *         center. @param x its column @param y its row @param r the radius
 *         @return true when the pixel lies inside the radius */
static bool px_inside(int x, int y, int r)
{
    return dial_box_inside(gfx_rect_make(x, y, 1, 1), r);
}

/**
 * @brief Fill the pixels of a box that lie inside DIAL_R_CLEAR with the
 *        background.
 * @param c  the canvas
 * @param x0 the first column
 * @param y0 the first row
 * @param x1 the last column
 * @param y1 the last row
 */
static void clear_disc(gfx_canvas_t *c, int x0, int y0, int x1, int y1)
{
    const gfx_color_t bg = col(UI_C_BG);
    for (int y = y0; y <= y1; ++y) {
        int a = x0;
        int b = x1;
        while (a <= b && !px_inside(a, y, DIAL_R_CLEAR)) {
            ++a;
        }
        while (b >= a && !px_inside(b, y, DIAL_R_CLEAR)) {
            --b;
        }
        if (a <= b) {
            gfx_fill_rect(c, a, y, b - a + 1, 1, bg);
        }
    }
}

/**
 * @brief Paint a ring of the stack in full.
 * @param r     the renderer
 * @param c     the canvas
 * @param i     the ring
 * @param end   the arc's end
 * @param color ui_color_id_t, or UI_C_BG to take it off
 */
static void ring_full(dial_render_t *r, gfx_canvas_t *c, int i,
                      uint32_t end, uint8_t color)
{
    const gfx_color_t on = color == UI_C_BG ? col(UI_C_BG) : col(color);
    const gfx_color_t tr = color == UI_C_BG ? col(UI_C_BG)
                                            : dial_mix(color, TRACK_MIX);
    gfx_ring_aa(c, &r->ring[i], 0, GFX_RING_TURN, end, on, tr, col(UI_C_BG));
}

/** @brief The rim decoration of a face. @param r the renderer
 *  @param c the canvas @param deco DIAL_DECO_* */
static void decoration(dial_render_t *r, gfx_canvas_t *c, uint8_t deco)
{
    const gfx_color_t bg = col(UI_C_BG);
    if (deco == DIAL_DECO_DASHED) {
        dial_lay_dashes(GLASS, c);
    } else if (deco == DIAL_DECO_BIND) {
        gfx_ring_aa(c, &r->ring[1], 0, GFX_RING_TURN, GFX_RING_TURN,
                    col(UI_C_EDGE), bg, bg);
        gfx_ring_aa(c, &r->ring[4], 0, GFX_RING_TURN, GFX_RING_TURN,
                    col(UI_C_GRID), bg, bg);
    } else if (deco == DIAL_DECO_WAIT) {
        gfx_ring_aa(c, &r->ring[1], 0, GFX_RING_TURN, GFX_RING_TURN,
                    col(UI_C_GRID), bg, bg);
    }
}

/** @brief The title tag: the text on the accent, or dimmed.  A title too
 *         wide for 8x16 is drawn in 6x12, cut only when that does not
 *         hold it either, so the tag stays inside DIAL_R_SHAPE.
 *         @param r the renderer @param c the canvas @param s the scene */
static void draw_title(dial_render_t *r, gfx_canvas_t *c,
                       const dial_scene_t *s)
{
    dial_line_t l;
    gfx_rect_t t;
    if (!s->has_title || s->title[0] == '\0') {
        return;
    }
    if (!dial_lay_title(GLASS, s->title, &l, &t)) {
        ++r->shortened;
    }
    gfx_fill_chamfer_rect_ex(c, t.x, t.y, t.w, t.h, 0, GLASS->tag_cut,
                             0, GLASS->tag_cut,
                             col(s->title_dim ? UI_C_PANEL_HI : UI_C_ACCENT));
    draw_line(r, c, &l, col(s->title_dim ? UI_C_TEXT_DIM
                                         : UI_C_TEXT_ON_FILL), -1,
              DIAL_BAND_TITLE);
}

/** @brief Where the pill's row lies: the pill's columns and its font. */
typedef struct {
    int left;               /**< the pill's first column */
    int right;              /**< its last */
    const gfx_font_t *font; /**< its text's font */
    bool usb;               /**< USB is drawn in the battery's place */
} pill_row_t;

/**
 * @brief Lay out the pill's row: ARMED's text in the 10x20 face, or in the
 *        8x16 one when the icons beside it would leave DIAL_R_SHAPE.
 * @param s   the scene
 * @param out the row
 */
static void pill_row(const dial_scene_t *s, pill_row_t *out)
{
    out->font = &gfx_font_10x20;
    out->usb = false;
    for (int k = 0; k < 2; ++k) {
        int w = gfx_text_width(out->font, s->pill_text, 1) + PILL_PAD;
        if (s->pill != DIAL_PILL_ARMED && w < PILL_SAFE) {
            w = PILL_SAFE;
        }
        out->left = MID - w / 2;
        out->right = out->left + w - 1;
        const int bars_x = out->left - ICON_GAP - BARS_W;
        const int batt_x = out->right + 1 + ICON_GAP;
        if (dial_box_inside(gfx_rect_make(bars_x, BARS_BOTTOM - 12, BARS_W,
                                          13), DIAL_R_SHAPE)
            && dial_box_inside(gfx_rect_make(batt_x, BATT_Y, BATT_W, BATT_H),
                               DIAL_R_SHAPE)) {
            break;
        }
        out->font = &gfx_font_8x16;
    }
    if (s->usb) {
        gfx_rect_t ink;
        const int batt_x = out->right + 1 + ICON_GAP;
        out->usb = !dial_ink(&gfx_font_8x16, "USB", batt_x,
                             PILL_Y - dial_metric(&gfx_font_8x16)->mid, &ink)
                   || dial_box_inside(ink, DIAL_R_SHAPE);
    }
}

/** @brief The pill, the link bars and the battery.  @param r the renderer
 *         @param c the canvas @param s the scene */
static void draw_pill_row(dial_render_t *r, gfx_canvas_t *c,
                          const dial_scene_t *s)
{
    pill_row_t p;
    const uint8_t icon = s->icons_dim ? UI_C_TEXT_FAINT : UI_C_TEXT_DIM;
    pill_row(s, &p);
    if (s->pill != DIAL_PILL_NONE) {
        const bool armed = s->pill == DIAL_PILL_ARMED;
        const int w = p.right - p.left + 1;
        dial_line_t l;
        gfx_fill_round_rect(c, p.left, PILL_Y - PILL_H / 2, w, PILL_H,
                            PILL_H / 2,
                            col(armed ? UI_C_DANGER_FILL : UI_C_PANEL_SUNK));
        if (!armed) {
            gfx_draw_round_rect(c, p.left, PILL_Y - PILL_H / 2, w, PILL_H,
                                PILL_H / 2, col(UI_C_EDGE));
        }
        l.font = p.font;
        dk_text_copy(l.text, sizeof l.text, s->pill_text);
        (void)dial_lay_line(GLASS, &l, PILL_Y);
        draw_line(r, c, &l, col(armed ? UI_C_TEXT_ON_FILL : UI_C_TEXT), -1,
                  DIAL_BAND_PILL);
    }
    /* Four bars, 3px wide, 4, 7, 10 and 13px tall, ending 6px left of the
     * pill. */
    const int bx = p.left - ICON_GAP - BARS_W;
    for (int i = 0; i < 4; ++i) {
        const int h = 4 + 3 * i;
        gfx_fill_rect(c, bx + 4 * i, BARS_BOTTOM - h + 1, 3, h,
                      col(i < s->bars ? s->bars_color : UI_C_PANEL_HI));
    }
    /* The battery 6px right of the pill: a 16 x 9 body and a nub, its fill
     * by the reading, a dash for an unknown reading; or USB. */
    const int x = p.right + 1 + ICON_GAP;
    if (p.usb) {
        dial_line_t l;
        l.font = &gfx_font_8x16;
        dk_text_copy(l.text, sizeof l.text, "USB");
        l.x = x;
        l.y = PILL_Y - dial_metric(l.font)->mid;
        draw_line(r, c, &l, col(icon), -1, DIAL_BAND_PILL);
        return;
    }
    gfx_draw_round_rect(c, x, BATT_Y, BATT_W - 2, BATT_H, 2, col(icon));
    gfx_fill_rect(c, x + BATT_W - 2, BATT_Y + 3, 2, 3, col(icon));
    if (!s->batt_known) {
        gfx_fill_rect(c, x + 5, BATT_Y + 4, 6, 1, col(icon));
    } else if (s->batt_pct > 0u) {
        const uint8_t fc = s->icons_dim ? UI_C_TEXT_FAINT
                           : s->batt_pct > 30u ? UI_C_OK
                           : s->batt_pct > 15u ? UI_C_WARN : UI_C_DANGER;
        const int fw = (12 * s->batt_pct + 50) / 100;
        gfx_fill_rect(c, x + 2, BATT_Y + 2, fw < 1 ? 1 : fw, 5, col(fc));
    }
}

/* ---------------------------------------------------------------- body */

gfx_rect_t dial_cell_rect(int i)
{
    return dial_lay_cell(GLASS, i);
}

bool dial_band_rows(dial_band_t band, int *y0, int *y1)
{
    static const int16_t rows[][2] = {
        { 0, BAND_PILL_Y0 - 1 },
        { BAND_PILL_Y0, BAND_PILL_Y1 },
        { BAND_BODY_Y0, BAND_BODY_Y1 },
        { BAND_HINT_Y0, BAND_HINT_Y1 },
    };
    if (y0 == NULL || y1 == NULL || (unsigned)band >= 4u) {
        return false;
    }
    *y0 = rows[band][0];
    *y1 = rows[band][1];
    return true;
}

int dial_ring_radius(int i)
{
    return dial_lay_ring(GLASS, i);
}

/**
 * @brief A cell of the grid: the label faint, 17px above the row's middle;
 *        the value in the 10x20 face and its unit in the 8x16 one directly
 *        behind it, on one baseline 7px below the middle, in the type's
 *        colour; at half strength while SAFE.  A value too wide for the
 *        cell is drawn in the 8x16 face.
 * @param r the renderer
 * @param c the canvas
 * @param s the scene
 * @param i the cell
 */
static void draw_cell(dial_render_t *r, gfx_canvas_t *c,
                      const dial_scene_t *s, int i)
{
    const dial_cell_t *e = &s->cell[i];
    const int cx = GLASS->col[i % 2];
    const int cy = GLASS->row[i / 2];
    const gfx_color_t fg = s->dim ? dial_mix(e->color, DIM_MIX) : col(e->color);
    dial_line_t v;
    dial_line_t u;
    dial_line_t l;
    if (!e->used) {
        return;
    }
    l.font = &gfx_font_8x16;
    dk_text_copy(l.text, sizeof l.text, e->label);
    l.x = cx - gfx_text_width(l.font, l.text, 1) / 2;
    l.y = cy - 17 - dial_metric(l.font)->mid;
    draw_line(r, c, &l, col(UI_C_TEXT_FAINT), i, DIAL_BAND_CELL);

    u.font = &gfx_font_8x16;
    dk_text_copy(u.text, sizeof u.text, e->unit);
    dk_text_copy(v.text, sizeof v.text, e->value);
    v.font = &gfx_font_10x20;
    int wu = gfx_text_width(u.font, u.text, 1);
    int total = gfx_text_width(v.font, v.text, 1) + (wu > 0 ? 1 + wu : 0);
    if (total > DIAL_CELL_W) {
        v.font = &gfx_font_8x16;
        total = gfx_text_width(v.font, v.text, 1) + (wu > 0 ? 1 + wu : 0);
    }
    v.x = cx - total / 2;
    v.y = cy + 7 - dial_metric(v.font)->base;
    u.x = v.x + gfx_text_width(v.font, v.text, 1) + 1;
    u.y = cy + 7 - dial_metric(u.font)->base;
    draw_line(r, c, &v, fg, i, DIAL_BAND_CELL);
    draw_line(r, c, &u, fg, i, DIAL_BAND_CELL);
}

/**
 * @brief A numeral with its unit: the numeral in the largest numeral face
 *        it fits in, the unit 6px behind it on its baseline, dimmed.
 * @param r the renderer
 * @param c the canvas
 * @param b the block
 * @param band its band
 */
static void draw_number(dial_render_t *r, gfx_canvas_t *c,
                        const dial_block_t *b, dial_band_t band)
{
    dial_line_t n;
    dial_line_t u;
    if (dial_lay_number(GLASS, b, b->y, &n, &u)) {
        draw_line(r, c, &n, col(b->color), -1, band);
        draw_line(r, c, &u, col(UI_C_TEXT_DIM), -1, band);
    }
}

/**
 * @brief A body block or a hint: its lines, and a focus's brackets.
 * @param r the renderer
 * @param c the canvas
 * @param b the block
 * @param band DIAL_BAND_BODY or DIAL_BAND_HINT
 */
static void draw_block(dial_render_t *r, gfx_canvas_t *c,
                       const dial_block_t *b, dial_band_t band)
{
    dial_laid_t laid;
    if (b->text[0] == '\0') {
        return;
    }
    if (b->kind == DIAL_B_NUMBER) {
        draw_number(r, c, b, band);
        return;
    }
    if (!dial_lay_text(GLASS, &laid, b->text, b->y, b->font, b->lines)) {
        ++r->shortened;
    }
    for (int i = 0; i < laid.n; ++i) {
        draw_line(r, c, &laid.line[i], col(b->color), -1, band);
    }
    if (b->kind == DIAL_B_FOCUS && laid.n > 0) {
        dial_lay_marks(GLASS, c, &laid.line[0], b->y);
    }
}

/** @brief Every body block. @param r the renderer @param c the canvas
 *  @param s the scene */
static void draw_body(dial_render_t *r, gfx_canvas_t *c,
                      const dial_scene_t *s)
{
    if (s->face == DIAL_FACE_READING) {
        for (int i = 0; i < DIAL_CELLS; ++i) {
            draw_cell(r, c, s, i);
        }
        return;
    }
    for (int i = 0; i < DIAL_BLOCKS; ++i) {
        draw_block(r, c, &s->block[i], DIAL_BAND_BODY);
    }
}

/* ------------------------------------------------------------- the face */

/** @brief The whole face. @param r the renderer @param c the canvas
 *  @param s the scene */
static void draw_full(dial_render_t *r, gfx_canvas_t *c,
                      const dial_scene_t *s)
{
    gfx_clear(c, col(UI_C_BG));
    decoration(r, c, s->deco);
    for (int i = 0; i < DIAL_RINGS; ++i) {
        if (s->ring[i].used) {
            ring_full(r, c, i, s->ring[i].end, s->ring[i].color);
        }
    }
    for (int i = 0; i < s->ticks; ++i) {
        dial_lay_tick(GLASS, c, i, s->ticks, i == s->tick_cur, false);
    }
    draw_title(r, c, s);
    draw_pill_row(r, c, s);
    draw_body(r, c, s);
    draw_block(r, c, &s->hint[0], DIAL_BAND_HINT);
    draw_block(r, c, &s->hint[1], DIAL_BAND_HINT);
}

/** @brief Whether two scenes differ in what only a full draw redraws.
 *  @param a one @param b the other @return true when they do */
static bool frame_differs(const dial_scene_t *a, const dial_scene_t *b)
{
    return a->face != b->face || a->lang != b->lang || a->deco != b->deco
           || a->has_title != b->has_title || a->title_dim != b->title_dim
           || strcmp(a->title, b->title) != 0 || a->ticks != b->ticks;
}

/** @brief Whether two scenes differ in the pill's row.
 *  @param a one @param b the other @return true when they do */
static bool pill_differs(const dial_scene_t *a, const dial_scene_t *b)
{
    return a->pill != b->pill || strcmp(a->pill_text, b->pill_text) != 0
           || a->bars != b->bars || a->bars_color != b->bars_color
           || a->icons_dim != b->icons_dim || a->batt_known != b->batt_known
           || a->batt_pct != b->batt_pct || a->usb != b->usb;
}

bool dial_render_init(dial_render_t *r)
{
    int at = 0;
    if (r == NULL) {
        return false;
    }
    memset(r, 0, sizeof *r);
    for (int i = 0; i < DIAL_RINGS; ++i) {
        gfx_ring_t *g = &r->ring[i];
        g->px = &dial_ring_px[at];
        g->n = dial_ring_n[i];
        g->cx2 = DIAL_FACE_C2;
        g->cy2 = DIAL_FACE_C2;
        g->r = (int16_t)dial_ring_radius(i);
        at += dial_ring_n[i];
    }
    r->lang = DK_LANG_EN;
    return true;
}

void dial_render_invalidate(dial_render_t *r)
{
    if (r != NULL) {
        r->valid = false;
    }
}

bool dial_render(dial_render_t *r, gfx_canvas_t *c, const dk_face_t *f,
                 const dial_face_view_t *v)
{
    dial_scene_t s;
    bool drew = false;
    if (r == NULL || c == NULL || f == NULL || v == NULL) {
        return false;
    }
    dial_scene_build(&s, f, v, r->lang);
    r->lang = s.lang;
    const dial_scene_t *o = &r->shown;
    if (!r->valid || frame_differs(&s, o)) {
        draw_full(r, c, &s);
        r->shown = s;
        r->valid = true;
        return true;
    }
    if (pill_differs(&s, o)) {
        clear_disc(c, 0, BAND_PILL_Y0, DIAL_FACE_SIZE - 1, BAND_PILL_Y1);
        draw_pill_row(r, c, &s);
        drew = true;
    }
    if (s.face == DIAL_FACE_READING) {
        for (int i = 0; i < DIAL_CELLS; ++i) {
            if (s.dim == o->dim
                && memcmp(&s.cell[i], &o->cell[i], sizeof s.cell[i]) == 0) {
                continue;
            }
            const gfx_rect_t b = dial_cell_rect(i);
            gfx_fill_rect(c, b.x, b.y, b.w, b.h, col(UI_C_BG));
            draw_cell(r, c, &s, i);
            drew = true;
        }
    } else if (memcmp(s.block, o->block, sizeof s.block) != 0) {
        clear_disc(c, 0, BAND_BODY_Y0, DIAL_FACE_SIZE - 1, BAND_BODY_Y1);
        draw_body(r, c, &s);
        drew = true;
    }
    if (memcmp(s.hint, o->hint, sizeof s.hint) != 0) {
        clear_disc(c, 0, BAND_HINT_Y0, DIAL_FACE_SIZE - 1, BAND_HINT_Y1);
        draw_block(r, c, &s.hint[0], DIAL_BAND_HINT);
        draw_block(r, c, &s.hint[1], DIAL_BAND_HINT);
        drew = true;
    }
    for (int i = 0; i < DIAL_RINGS; ++i) {
        const dial_ring_t *n = &s.ring[i];
        const dial_ring_t *w = &o->ring[i];
        if (n->used != w->used || (n->used && n->color != w->color)) {
            ring_full(r, c, i, n->end, n->used ? n->color : (uint8_t)UI_C_BG);
            drew = true;
        } else if (n->used && n->end != w->end) {
            gfx_ring_move(c, &r->ring[i], w->end, n->end, col(n->color),
                          dial_mix(n->color, TRACK_MIX), col(UI_C_BG));
            drew = true;
        }
    }
    if (s.ticks > 0u && s.tick_cur != o->tick_cur) {
        /* The old accent's tick is 3px wide: its footprint goes to the
         * background before the 2px tick is painted there. */
        dial_lay_tick(GLASS, c, o->tick_cur, s.ticks, false, true);
        dial_lay_tick(GLASS, c, o->tick_cur, s.ticks, false, false);
        dial_lay_tick(GLASS, c, s.tick_cur, s.ticks, true, false);
        drew = true;
    }
    r->shown = s;
    return drew;
}
