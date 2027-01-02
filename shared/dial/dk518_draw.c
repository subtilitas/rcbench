/**
 * @file
 * @brief The Guition JC3636K518C's faces drawn natively at 360 x 360 from
 *        the scene shared/dial builds (dk518_face.h).
 *
 * The scene (dial_scene_build()) says what a face shows: the title, the pill,
 * the link bars and the battery, six cells and six rings or the body blocks, a
 * list's rim ticks, a rim decoration, two press hints. This file and the
 * glass's figures (dial_glass_360, dial_lay.c) say where, at the K518's size:
 * the title tag at row 63, the pill at 99 with the bars to its left and the
 * battery to its right, 9px clear of it, the cells in three rows of two about
 * columns 114 and 246 and rows 150, 198 and 246, the hints at rows 281 and
 * 302, and six rings of 2px from radius 176 inward at a pitch of 4px, each
 * from 12 o'clock clockwise to its reading's share (anticlockwise for a ring
 * marked ccw, a negative share) over a full-circle track of its colour mixed
 * 22% onto the background. Every string's cells lie inside radius 150
 * (DK518_R_TEXT) of the display's middle, every shape inside 151.
 *
 * The other faces' body blocks stand on the scene's rows taken about the
 * display's middle at 3/2 (row 120 of the M5's 240 is row 180 here), in
 * the next larger font of the K518's chain (10x20 for the M5's 8x16, up to
 * 20x36), wrapped onto the block's lines; a text too wide steps down the
 * chain, then drops its last part, two spaces apart, and a part that holds
 * a digit is dropped whole, never cut.  Numerals stand in the 32x44 face,
 * then 24x30, their unit 9px behind.  A list's rim ticks run from radius
 * 159 to 174 over 270 degrees; LINK LOST's 24 dashes of 8 degrees from
 * radius 165 to 174; the bind and wait faces' rings at radius 172 and 160.
 *
 * A change of the scene draws the whole face again; an unchanged scene
 * draws nothing.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "dial_lay.h"
#include "dk518_face.h"
#include "ui_theme.h"

/** @brief The display's middle, column and row. */
#define MID (DK518_SIZE / 2)
/** @brief The pill: middle row, height, padding, SAFE's width. @{ */
#define PILL_Y    99
#define PILL_H    28  /**< height */
#define PILL_PAD  18  /**< width beyond the text */
#define PILL_SAFE 114 /**< the least width while not ARMED */
#define ICON_GAP  9   /**< from the pill to an icon */
/** @} */
/** @brief The link bars: 4 of 4px at a 6px pitch, bottom row 108. @{ */
#define BARS_W      22
#define BARS_BOTTOM 108 /**< the bars' bottom row */
/** @} */
/** @brief The battery glyph: top row and size, the nub included. @{ */
#define BATT_Y 93
#define BATT_W 27 /**< width with the nub */
#define BATT_H 13 /**< height */
/** @} */
/** @brief The rows of the two hints' capitals' middles. */
static const int k_hint_y[2] = { 281, 302 };
/** @brief The track: a ring's colour mixed 22% onto the background. */
#define TRACK_MIX 56u
/** @brief Readings at half strength while SAFE: 50%. */
#define DIM_MIX 128u
/** @brief The rings of the bind and wait faces' decorations, pixels. @{ */
#define DECO_R_OUT 172
#define DECO_R_IN  160 /**< the bind face's inner ring */
/** @} */
/** @brief This file's glass. */
#define GLASS (&dial_glass_360)

gfx_color_t dk518_color(uint8_t id, unsigned k)
{
    return dial_mix(id, k);
}

/** @brief A theme colour at full strength. @param id ui_color_id_t
 *  @return the colour */
static gfx_color_t col(uint8_t id)
{
    return dk518_color(id, 255u);
}

bool dk518_box_inside(gfx_rect_t b, int r)
{
    return dial_lay_inside(GLASS, b, r);
}

/**
 * @brief Draw a string with its cells' top-left at (@p x, @p y) and tell
 *        the renderer's watcher.
 * @param r    the renderer
 * @param c    the canvas
 * @param f    the font
 * @param s    the text; "" draws nothing
 * @param x    the left edge
 * @param y    the top row
 * @param fg   the colour
 * @param cell the grid cell, or -1
 */
static void put(dk518_render_t *r, gfx_canvas_t *c, const gfx_font_t *f,
                const char *s, int x, int y, gfx_color_t fg, int cell)
{
    if (s[0] == '\0') {
        return;
    }
    gfx_text(c, x, y, s, f, fg, 1);
    if (r->seen != NULL) {
        const dk518_seen_t t = {
            s, gfx_rect_make(x, y, gfx_text_width(f, s, 1), f->height), cell,
        };
        r->seen(r->seen_ctx, &t);
    }
}

/** @brief Draw a placed line (put()).  @param r the renderer @param c the
 *         canvas @param l the line @param fg the colour */
static void put_line(dk518_render_t *r, gfx_canvas_t *c, const dial_line_t *l,
                     gfx_color_t fg)
{
    put(r, c, l->font, l->text, l->x, l->y, fg, -1);
}

/** @brief The title tag in the accent, its text in 12x24, else 10x20, else
 *         8x16, cut only in the last. @param r the renderer @param c the
 *         canvas @param s the scene */
static void draw_title(dk518_render_t *r, gfx_canvas_t *c,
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
    put_line(r, c, &l, col(s->title_dim ? UI_C_TEXT_DIM : UI_C_TEXT_ON_FILL));
}

/** @brief The pill, the link bars and the battery.  @param r the renderer
 *         @param c the canvas @param s the scene */
static void draw_pill_row(dk518_render_t *r, gfx_canvas_t *c,
                          const dial_scene_t *s)
{
    const gfx_font_t *f = &gfx_font_12x24;
    int left = 0;
    int right = 0;
    for (int k = 0; k < 2; ++k) {
        int w = gfx_text_width(f, s->pill_text, 1) + PILL_PAD;
        if (s->pill != DIAL_PILL_ARMED && w < PILL_SAFE) {
            w = PILL_SAFE;
        }
        left = MID - w / 2;
        right = left + w - 1;
        if (dk518_box_inside(gfx_rect_make(left - ICON_GAP - BARS_W,
                                           BARS_BOTTOM - 17, BARS_W, 18),
                             DK518_R_SHAPE)
            && dk518_box_inside(gfx_rect_make(right + 1 + ICON_GAP, BATT_Y,
                                              BATT_W, BATT_H),
                                DK518_R_SHAPE)) {
            break;
        }
        f = &gfx_font_10x20;
    }
    if (s->pill != DIAL_PILL_NONE) {
        const bool armed = s->pill == DIAL_PILL_ARMED;
        const int w = right - left + 1;
        gfx_fill_round_rect(c, left, PILL_Y - PILL_H / 2, w, PILL_H,
                            PILL_H / 2,
                            col(armed ? UI_C_DANGER_FILL : UI_C_PANEL_SUNK));
        if (!armed) {
            gfx_draw_round_rect(c, left, PILL_Y - PILL_H / 2, w, PILL_H,
                                PILL_H / 2, col(UI_C_EDGE));
        }
        const int tw = gfx_text_width(f, s->pill_text, 1);
        put(r, c, f, s->pill_text, MID - tw / 2, PILL_Y - dial_metric(f)->mid,
            col(armed ? UI_C_TEXT_ON_FILL : UI_C_TEXT), -1);
    }
    const uint8_t icon = s->icons_dim ? UI_C_TEXT_FAINT : UI_C_TEXT_DIM;
    /* Four bars, 4px wide, 6, 10, 14 and 18px tall, 9px left of the pill. */
    const int bx = left - ICON_GAP - BARS_W;
    for (int i = 0; i < 4; ++i) {
        const int h = 6 + 4 * i;
        gfx_fill_rect(c, bx + 6 * i, BARS_BOTTOM - h + 1, 4, h,
                      col(i < s->bars ? s->bars_color : UI_C_PANEL_HI));
    }
    /* The battery 9px right of the pill: a 24 x 13 body and a 3 x 5 nub,
     * its fill by the reading, a dash for an unknown one; or USB. */
    const int x = right + 1 + ICON_GAP;
    if (s->usb) {
        put(r, c, &gfx_font_10x20, "USB", x,
            PILL_Y - dial_metric(&gfx_font_10x20)->mid, col(icon), -1);
        return;
    }
    gfx_draw_round_rect(c, x, BATT_Y, BATT_W - 3, BATT_H, 3, col(icon));
    gfx_fill_rect(c, x + BATT_W - 3, BATT_Y + 4, 3, 5, col(icon));
    if (!s->batt_known) {
        gfx_fill_rect(c, x + 8, BATT_Y + 6, 8, 1, col(icon));
    } else if (s->batt_pct > 0u) {
        const uint8_t fc = s->icons_dim ? UI_C_TEXT_FAINT
                           : s->batt_pct > 30u ? UI_C_OK
                           : s->batt_pct > 15u ? UI_C_WARN : UI_C_DANGER;
        const int fw = (18 * s->batt_pct + 50) / 100;
        gfx_fill_rect(c, x + 3, BATT_Y + 3, fw < 1 ? 1 : fw, 7, col(fc));
    }
}

gfx_rect_t dk518_cell_rect(int i)
{
    return dial_lay_cell(GLASS, i);
}

int dk518_ring_radius(int i)
{
    return dial_lay_ring(GLASS, i);
}

/**
 * @brief A cell of the grid: the label faint in 10x20, 25px above the
 *        row's middle; the value in 16x28 with its unit in 10x20 directly
 *        behind it on one baseline 11px below the middle, in the type's
 *        colour, at half strength while SAFE.  A value too wide for the
 *        cell is drawn in 12x24, then in 10x20.
 * @param r the renderer
 * @param c the canvas
 * @param s the scene
 * @param i the cell
 */
static void draw_cell(dk518_render_t *r, gfx_canvas_t *c,
                      const dial_scene_t *s, int i)
{
    static const gfx_font_t *const values[] = {
        &gfx_font_16x28, &gfx_font_12x24, &gfx_font_10x20,
    };
    const dial_cell_t *e = &s->cell[i];
    if (!e->used) {
        return;
    }
    const int cx = GLASS->col[i % 2];
    const int cy = GLASS->row[i / 2];
    const gfx_color_t fg = s->dim ? dk518_color(e->color, DIM_MIX)
                                  : col(e->color);
    const gfx_font_t *lf = &gfx_font_10x20;
    put(r, c, lf, e->label, cx - gfx_text_width(lf, e->label, 1) / 2,
        cy - 25 - dial_metric(lf)->mid, col(UI_C_TEXT_FAINT), i);
    const gfx_font_t *uf = &gfx_font_10x20;
    const int wu = gfx_text_width(uf, e->unit, 1);
    const gfx_font_t *vf = values[0];
    int total = 0;
    for (size_t k = 0; k < sizeof values / sizeof values[0]; ++k) {
        vf = values[k];
        total = gfx_text_width(vf, e->value, 1) + (wu > 0 ? 2 + wu : 0);
        if (total <= DK518_CELL_W) {
            break;
        }
    }
    const int vx = cx - total / 2;
    put(r, c, vf, e->value, vx, cy + 11 - dial_metric(vf)->base, fg, i);
    put(r, c, uf, e->unit, vx + gfx_text_width(vf, e->value, 1) + 2,
        cy + 11 - dial_metric(uf)->base, fg, i);
}

/** @brief A scene row of the M5's 240 x 240 face taken about the middle
 *         at 3/2.  @param y the M5 row @return the K518's row */
static int row(int y)
{
    return MID + (y - 120) * 3 / 2;
}

/**
 * @brief A numeral with its unit: the numeral in the largest numeral face
 *        it fits in, the unit 9px behind it on its baseline, dimmed.  A
 *        numeral that fits in none is not drawn.
 * @param r the renderer
 * @param c the canvas
 * @param b the block
 * @param y its middle row
 */
static void draw_number(dk518_render_t *r, gfx_canvas_t *c,
                        const dial_block_t *b, int y)
{
    dial_line_t n;
    dial_line_t u;
    if (!dial_lay_number(GLASS, b, y, &n, &u)) {
        ++r->shortened;
        return;
    }
    put_line(r, c, &n, col(b->color));
    put_line(r, c, &u, col(UI_C_TEXT_DIM));
}

/**
 * @brief A body block or a hint at row @p y: its lines from the chain's
 *        font @p top down, and a focus's corner brackets 18px clear of the
 *        text, 30 rows above and below, 12px arms 3px wide.
 * @param r   the renderer
 * @param c   the canvas
 * @param b   the block
 * @param y   its middle row
 * @param top the chain's first font
 */
static void draw_block(dk518_render_t *r, gfx_canvas_t *c,
                       const dial_block_t *b, int y, int top)
{
    dial_laid_t laid;
    if (b->text[0] == '\0') {
        return;
    }
    if (b->kind == DIAL_B_NUMBER) {
        draw_number(r, c, b, y);
        return;
    }
    if (!dial_lay_text(GLASS, &laid, b->text, y, top, b->lines)) {
        ++r->shortened;
    }
    for (int i = 0; i < laid.n; ++i) {
        put_line(r, c, &laid.line[i], col(b->color));
    }
    if (b->kind == DIAL_B_FOCUS && laid.n > 0) {
        dial_lay_marks(GLASS, c, &laid.line[0], y);
    }
}

/** @brief A face's rim decoration.  @param c the canvas
 *  @param deco DIAL_DECO_* */
static void decoration(gfx_canvas_t *c, uint8_t deco)
{
    if (deco == DIAL_DECO_DASHED) {
        dial_lay_dashes(GLASS, c);
    } else if (deco == DIAL_DECO_BIND) {
        gfx_arc(c, MID, MID, DECO_R_OUT, DK518_RING_W, 0.0f, 360.0f,
                col(UI_C_EDGE));
        gfx_arc(c, MID, MID, DECO_R_IN, DK518_RING_W, 0.0f, 360.0f,
                col(UI_C_GRID));
    } else if (deco == DIAL_DECO_WAIT) {
        gfx_arc(c, MID, MID, DECO_R_OUT, DK518_RING_W, 0.0f, 360.0f,
                col(UI_C_GRID));
    }
}

/** @brief The whole face. @param r the renderer @param c the canvas
 *  @param s the scene */
static void draw_full(dk518_render_t *r, gfx_canvas_t *c,
                      const dial_scene_t *s)
{
    gfx_clear(c, col(UI_C_BG));
    decoration(c, s->deco);
    for (int i = 0; i < DIAL_RINGS; ++i) {
        const dial_ring_t *g = &s->ring[i];
        if (!g->used) {
            continue;
        }
        const int rad = dk518_ring_radius(i);
        gfx_arc(c, MID, MID, rad, DK518_RING_W, 0.0f, 360.0f,
                dk518_color(g->color, TRACK_MIX));
        if (g->end > 0u) {
            /* Clockwise is a falling angle for gfx_arc(); a ccw arc is
             * its mirror about the vertical through the middle. */
            const float sweep = 360.0f * (float)g->end / (float)GFX_RING_TURN;
            gfx_arc(c, MID, MID, rad, DK518_RING_W, 90.0f,
                    g->ccw ? 90.0f + sweep : 90.0f - sweep,
                    s->dim ? dk518_color(g->color, DIM_MIX) : col(g->color));
        }
    }
    for (int i = 0; i < s->ticks; ++i) {
        dial_lay_tick(GLASS, c, i, s->ticks, i == s->tick_cur, false);
    }
    draw_title(r, c, s);
    draw_pill_row(r, c, s);
    if (s->face == DIAL_FACE_READING) {
        for (int i = 0; i < DIAL_CELLS; ++i) {
            draw_cell(r, c, s, i);
        }
    } else {
        for (int i = 0; i < DIAL_BLOCKS; ++i) {
            const dial_block_t *b = &s->block[i];
            draw_block(r, c, b, row(b->y),
                       b->font >= DIAL_FONT_BIG ? 4 : b->font + 1);
        }
    }
    /* The hints in 10x20, then 8x16, at their own rows. */
    for (int i = 0; i < 2; ++i) {
        draw_block(r, c, &s->hint[i], k_hint_y[i], 1);
    }
}

bool dk518_scene_same(const dial_scene_t *a, const dial_scene_t *b)
{
    if (a->face != b->face || a->lang != b->lang || a->deco != b->deco
        || a->ticks != b->ticks || a->tick_cur != b->tick_cur
        || a->has_title != b->has_title || a->title_dim != b->title_dim
        || strcmp(a->title, b->title) != 0 || a->pill != b->pill
        || strcmp(a->pill_text, b->pill_text) != 0 || a->bars != b->bars
        || a->bars_color != b->bars_color || a->icons_dim != b->icons_dim
        || a->batt_known != b->batt_known || a->batt_pct != b->batt_pct
        || a->usb != b->usb || a->dim != b->dim) {
        return false;
    }
    for (int i = 0; i < DIAL_CELLS; ++i) {
        const dial_cell_t *x = &a->cell[i];
        const dial_cell_t *y = &b->cell[i];
        if (x->used != y->used || x->color != y->color
            || strcmp(x->label, y->label) != 0
            || strcmp(x->value, y->value) != 0
            || strcmp(x->unit, y->unit) != 0) {
            return false;
        }
    }
    for (int i = 0; i < DIAL_RINGS; ++i) {
        if (a->ring[i].used != b->ring[i].used
            || a->ring[i].end != b->ring[i].end
            || a->ring[i].ccw != b->ring[i].ccw
            || a->ring[i].color != b->ring[i].color) {
            return false;
        }
    }
    for (int i = 0; i < DIAL_BLOCKS + 2; ++i) {
        const dial_block_t *x = i < DIAL_BLOCKS ? &a->block[i]
                                                : &a->hint[i - DIAL_BLOCKS];
        const dial_block_t *y = i < DIAL_BLOCKS ? &b->block[i]
                                                : &b->hint[i - DIAL_BLOCKS];
        if (x->y != y->y || x->font != y->font || x->color != y->color
            || x->lines != y->lines || x->kind != y->kind
            || strcmp(x->text, y->text) != 0
            || strcmp(x->unit, y->unit) != 0) {
            return false;
        }
    }
    return true;
}

bool dk518_render_init(dk518_render_t *r)
{
    if (r == NULL) {
        return false;
    }
    memset(r, 0, sizeof *r);
    return true;
}

dk518_draw_t dk518_render_scene(dk518_render_t *r, gfx_canvas_t *c,
                                const dial_scene_t *s)
{
    if (r == NULL || c == NULL || s == NULL || c->width != DK518_SIZE
        || c->height != DK518_SIZE) {
        return DK518_NONE;
    }
    r->lang = s->lang;
    if (r->valid && dk518_scene_same(s, &r->shown)) {
        return DK518_SAME;
    }
    draw_full(r, c, s);
    r->shown = *s;
    r->valid = true;
    return DK518_DRAWN;
}

dk518_draw_t dk518_render(dk518_render_t *r, gfx_canvas_t *c,
                          const dk_face_t *f, const dial_face_view_t *v)
{
    if (r == NULL || c == NULL || f == NULL || v == NULL
        || c->width != DK518_SIZE || c->height != DK518_SIZE) {
        return DK518_NONE;
    }
    dial_scene_t s;
    /* The K518's press is a still touch on the glass: its faces say TAP. */
    dial_face_view_t tv = *v;
    tv.touch_press = true;
    dial_scene_build(&s, f, &tv, r->lang);
    return dk518_render_scene(r, c, &s);
}
