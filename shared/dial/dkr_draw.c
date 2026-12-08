/**
 * @file
 * @brief The round GUI's scenes drawn on the 172 x 320 portrait display
 *        (dkr_face.h), and the parts the landscape frame shares
 *        (dkr_int.h).
 *
 * Where things stand: the title tag about row 46, the pill about row 80
 * with the link bars to its left and the battery to its right, 6px clear
 * of it; the cells in three rows of two about columns 53 and 119 and rows
 * 120, 170 and 220; the hints on rows 256 and 277; six rings of 2px along
 * the outline, from 1px inside it inward at a pitch of 3px.  The body
 * blocks stand on the scene's rows (the M5 face's 240 x 240) taken about
 * row 166 at 3/2, in the font of the block's chain (8x16 up to 20x36, 6x12 last),
 * wrapped onto the block's lines; a text too wide steps down the chain,
 * then drops its last part, two spaces apart, and a part that holds a
 * digit is dropped whole, never cut.  Numerals stand in the 32x44 face,
 * then 24x30, their unit 6px behind.  A list's rim ticks run across the
 * ring band over three quarters of the path, from 7:30 clockwise;
 * LINK LOST's 24 dashes and the bind and wait faces' rings follow the
 * outline as the rings do.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <string.h>

#include "dk518_face.h"
#include "dkr_int.h"
#include "ui_theme.h"

/** @brief The display's middle column. */
#define MIDX (DKR_W / 2)
/** @brief The body's middle row: the M5 face's row 120. */
#define MIDY 166
/** @brief The title tag's middle row. */
#define TAG_Y 46
/** @brief The pill's middle row. */
#define PILL_Y 80
/** @brief The link bars' bottom row. */
#define BARS_BOTTOM (PILL_Y + 7)
/** @brief The battery glyph's top row. */
#define BATT_Y (PILL_Y - 5)
/** @brief The rows of the two hints' capitals' middles. */
static const int k_hint_y[2] = { 256, 277 };
/** @brief The grid's column middles. */
static const int k_col[2] = { 53, 119 };
/** @brief The grid's row middles. */
static const int k_row[3] = { 120, 170, 220 };
/** @brief The landscape grid's column middles. */
static const int k_lcol[3] = { 82, 160, 238 };
/** @brief The landscape grid's row middles. */
static const int k_lrow[2] = { 74, 122 };
/** @brief A cell's size. @{ */
#define CELL_W 66
#define CELL_H 46 /**< height */
/** @} */
/** @brief The track: a ring's colour mixed 22% onto the background. */
#define TRACK_MIX 56u
/** @brief Readings at half strength while SAFE: 50%. */
#define DIM_MIX 128u
/** @brief A list's rim ticks: the band's middle inside the outline, half
 *         their length, the first tick's side of the sweep and the sweep,
 *         as fractions of the path. @{ */
#define TICK_IN    7.0f
#define TICK_HALF  4.0f /**< half the tick's length */
#define TICK_FROM  0.625f /**< 7:30 */
#define TICK_SWEEP 0.75f  /**< three quarters */
/** @} */

/** @brief Every font a face draws with. */
static const dkr_metric_t k_metric[] = {
    { &gfx_font_6x12, 5, 9, 11 },         { &gfx_font_8x16, 8, 13, 14 },        { &gfx_font_10x20, 9, 15, 18 },
    { &gfx_font_12x24, 11, 19, 22 },      { &gfx_font_16x28, 15, 25, 26 },
    { &gfx_font_20x36, 17, 29, 30 },      { &gfx_font_num_24x30, 15, 29, 32 },
    { &gfx_font_num_32x44, 21, 41, 44 },
};
/* The text chain, smallest first: a block's DIAL_FONT_* plus one is its
 * first font (8x16 for DIAL_FONT_FINE), BIG and NUM at 20x36; 6x12 is the
 * last step for a line that fits in none of the others. */
const gfx_font_t *const dkr_chain[6] = {
    &gfx_font_6x12, &gfx_font_8x16, &gfx_font_10x20, &gfx_font_12x24,
    &gfx_font_16x28, &gfx_font_20x36,
};

const dkr_metric_t *dkr_metric(const gfx_font_t *f)
{
    for (size_t i = 0; i < sizeof k_metric / sizeof k_metric[0]; ++i) {
        if (k_metric[i].font == f) {
            return &k_metric[i];
        }
    }
    return &k_metric[0];
}

gfx_color_t dkr_col(uint8_t id)
{
    return dk518_color(id, 255u);
}

bool dkr_inside(int w, int h, gfx_rect_t b, int inset)
{
    if (b.w <= 0 || b.h <= 0) {
        return true;
    }
    const int r = DKR_OUTLINE_R - inset;
    const int xs[2] = { b.x, b.x + b.w - 1 };
    const int ys[2] = { b.y, b.y + b.h - 1 };
    for (int i = 0; i < 2; ++i) {
        for (int k = 0; k < 2; ++k) {
            /* In half pixels: a pixel's center is 2x + 1. */
            const long px = 2L * xs[i] + 1;
            const long py = 2L * ys[k] + 1;
            if (px < 2L * inset || px > 2L * (w - inset)
                || py < 2L * inset || py > 2L * (h - inset)) {
                return false;
            }
            /* The corner's center in half pixels, and the point's offset
             * from it where the point lies in the corner's square. */
            const long cx = px < 2L * DKR_OUTLINE_R ? 2L * DKR_OUTLINE_R
                            : px > 2L * (w - DKR_OUTLINE_R)
                                ? 2L * (w - DKR_OUTLINE_R) : px;
            const long cy = py < 2L * DKR_OUTLINE_R ? 2L * DKR_OUTLINE_R
                            : py > 2L * (h - DKR_OUTLINE_R)
                                ? 2L * (h - DKR_OUTLINE_R) : py;
            const long dx = px - cx;
            const long dy = py - cy;
            if (dx * dx + dy * dy > 4L * r * r) {
                return false;
            }
        }
    }
    return true;
}

void dkr_frame_size(uint8_t turn, int *w, int *h)
{
    const bool land = turn == DKR_TURN_LEFT || turn == DKR_TURN_RIGHT;
    if (w != NULL) {
        *w = land ? DKR_H : DKR_W;
    }
    if (h != NULL) {
        *h = land ? DKR_W : DKR_H;
    }
}

bool dkr_box_in(uint8_t turn, gfx_rect_t b, int inset)
{
    int w = 0;
    int h = 0;
    dkr_frame_size(turn, &w, &h);
    return dkr_inside(w, h, b, inset);
}

bool dkr_box_inside(gfx_rect_t b, int inset)
{
    return dkr_inside(DKR_W, DKR_H, b, inset);
}

void dkr_turn_point(uint8_t turn, int px, int py, int *x, int *y)
{
    int tx = px;
    int ty = py;
    if (turn == DKR_TURN_LEFT) {
        tx = py;
        ty = DKR_W - 1 - px;
    } else if (turn == DKR_TURN_RIGHT) {
        tx = DKR_H - 1 - py;
        ty = px;
    }
    if (x != NULL) {
        *x = tx;
    }
    if (y != NULL) {
        *y = ty;
    }
}

int dkr_ring_inset(int i)
{
    return DKR_RING_IN0 + DKR_RING_PITCH * i;
}

/** @brief A ring's center line on a frame.  @param w the width @param h
 *  the height @param i the ring @param p receives the path */
static void ring_path(int w, int h, int i, gfx_rrect_t *p)
{
    const float c = (float)dkr_ring_inset(i) + (float)DKR_RING_W / 2.0f;
    gfx_rrect_make(p, c, c, (float)w - c, (float)h - c,
                   (float)DKR_OUTLINE_R - c);
}

void dkr_ring_path(int i, gfx_rrect_t *p)
{
    ring_path(DKR_W, DKR_H, i, p);
}

gfx_rect_t dkr_cell_at(uint8_t turn, int i)
{
    if (i < 0 || i >= DIAL_CELLS) {
        return gfx_rect_make(0, 0, 0, 0);
    }
    if (turn == DKR_TURN_LEFT || turn == DKR_TURN_RIGHT) {
        return gfx_rect_make(k_lcol[i % 3] - CELL_W / 2, k_lrow[i / 3] - 23,
                             CELL_W, CELL_H);
    }
    return gfx_rect_make(k_col[i % 2] - CELL_W / 2, k_row[i / 2] - 23,
                         CELL_W, CELL_H);
}

gfx_rect_t dkr_cell_rect(int i)
{
    return dkr_cell_at(DKR_TURN_NONE, i);
}

void dkr_put(dkr_render_t *r, gfx_canvas_t *c, const gfx_font_t *f,
             const char *s, int x, int y, gfx_color_t fg, int cell)
{
    if (s[0] == '\0') {
        return;
    }
    gfx_text(c, x, y, s, f, fg, 1);
    if (r->seen != NULL) {
        const dkr_seen_t t = {
            s, gfx_rect_make(x, y, gfx_text_width(f, s, 1), f->height), cell,
            r->text_in,
        };
        r->seen(r->seen_ctx, &t);
    }
}

bool dkr_holds(const gfx_font_t *f, const char *t)
{
    const char *p = t;
    for (uint32_t cp = gfx_utf8_next(&p); cp != 0u; cp = gfx_utf8_next(&p)) {
        bool in = cp >= f->first && cp <= f->last;
        for (unsigned k = 0; !in && k < f->extra_count; ++k) {
            in = f->extra[k] == cp;
        }
        if (!in) {
            return false;
        }
    }
    return true;
}

bool dkr_place(const dkr_area_t *a, dkr_line_t *l, int y, int in)
{
    const int w = gfx_text_width(l->font, l->text, 1);
    l->x = a->align == DKR_AL_LEFT    ? a->x
           : a->align == DKR_AL_RIGHT ? a->x - w : a->x - w / 2;
    l->y = y - dkr_metric(l->font)->mid;
    return l->x >= a->left && l->x + w <= a->right
           && dkr_inside(a->w, a->h,
                         gfx_rect_make(l->x, l->y, w, l->font->height), in);
}

/**
 * @brief Wrap a text onto @p n lines in a font, each line taking the most
 *        whole words that fit, the lines centered on row @p y.
 * @param a    the area
 * @param out  the lines
 * @param f    the font
 * @param text the text
 * @param y    the block's middle row
 * @param n    the lines, 1 to 3
 * @param in   the text area's inset
 * @return true when every word is on a line inside the text area
 */
static bool wrap(const dkr_area_t *a, dkr_laid_t *out, const gfx_font_t *f,
                 const char *text, int y, int n, int in)
{
    const char *p = text;
    out->n = 0;
    for (int i = 0; i < n; ++i) {
        dkr_line_t *l = &out->line[i];
        const int ly = y + (2 * i - (n - 1)) * dkr_metric(f)->pitch / 2;
        size_t take = 0;
        l->font = f;
        while (*p == ' ') {
            ++p;
        }
        if (*p == '\0') {
            return false;
        }
        for (size_t k = 1; k < sizeof l->text; ++k) {
            if (p[k] == ' ' || p[k] == '\0') {
                memcpy(l->text, p, k);
                l->text[k] = '\0';
                if (!dkr_place(a, l, ly, in)) {
                    break;
                }
                take = k;
            }
            if (p[k] == '\0') {
                break;
            }
        }
        if (take == 0u) {
            return false;
        }
        memcpy(l->text, p, take);
        l->text[take] = '\0';
        (void)dkr_place(a, l, ly, in);
        p += take;
        out->n = i + 1;
    }
    while (*p == ' ') {
        ++p;
    }
    return *p == '\0';
}

/**
 * @brief Lay a text out at a row: from font @p top of the chain down, the
 *        fewest of @p most lines in which every line fits.
 * @param a    the area
 * @param out  the lines
 * @param text the text
 * @param y    the middle row
 * @param top  the chain's first font
 * @param most the most lines the scene gives the block
 * @param room the rows free above and below the block's middle (dkr_lay())
 * @param in   the text area's inset
 * @return true when it fits
 */
static bool fit(const dkr_area_t *a, dkr_laid_t *out, const char *text,
                int y, int top, int most, int room, int in)
{
    for (int f = top; f >= 0; --f) {
        if (!dkr_holds(dkr_chain[f], text)) {
            continue;
        }
        const int pitch = dkr_metric(dkr_chain[f])->pitch;
        const int extra = dkr_chain[f]->height - pitch;
        int n_max = most;
        if (room >= 0) {
            if (f > 0 && pitch + extra > 2 * room) {
                continue;   /* one line of this font crowds a neighbour */
            }
            n_max = 1;
            while (n_max < 3 && (n_max + 1) * pitch + extra <= 2 * room) {
                ++n_max;
            }
        }
        for (int n = 1; n <= n_max; ++n) {
            if (wrap(a, out, dkr_chain[f], text, y, n, in)) {
                return true;
            }
        }
    }
    return false;
}

bool dkr_lay(const dkr_area_t *a, dkr_laid_t *out, const char *text, int y,
             int top, int most, int room, int in)
{
    char t[DIAL_TXT];
    dk_text_copy(t, sizeof t, text);
    if (fit(a, out, t, y, top, most, room, in)) {
        return true;
    }
    for (;;) {
        char *gap = NULL;
        for (char *p = strstr(t, "  "); p != NULL; p = strstr(p + 1, "  ")) {
            gap = p;
        }
        if (gap == NULL) {
            break;
        }
        *gap = '\0';
        if (fit(a, out, t, y, top, most, room, in)) {
            return false;
        }
    }
    out->n = 0;
    if (strpbrk(t, "0123456789") != NULL) {
        return false;
    }
    dkr_line_t *l = &out->line[0];
    l->font = dkr_chain[0];
    dk_text_copy(l->text, sizeof l->text, t);
    for (int cells = gfx_text_cells(t); cells > 0; --cells) {
        l->text[gfx_text_prefix(t, cells)] = '\0';
        if (dkr_place(a, l, y, in)) {
            out->n = 1;
            return false;
        }
    }
    return false;
}

/** @brief The portrait frame's area: every line centered on the middle
 *  column. */
static const dkr_area_t k_portrait = {
    DKR_W, DKR_H, MIDX, 0, DKR_W, DKR_AL_CENTER,
};

/** @brief The title tag in the accent, its text in 12x24, else 10x20, else
 *         8x16, else 6x12, cut only in the last. @param r the renderer
 *         @param c the canvas @param s the scene */
static void draw_title(dkr_render_t *r, gfx_canvas_t *c,
                       const dial_scene_t *s)
{
    static const gfx_font_t *const fonts[] = {
        &gfx_font_12x24, &gfx_font_10x20, &gfx_font_8x16, &gfx_font_6x12,
    };
    if (!s->has_title || s->title[0] == '\0') {
        return;
    }
    char t[DK_TITLE_MAX + 1];
    const gfx_font_t *f = fonts[0];
    for (size_t k = 0; k < sizeof fonts / sizeof fonts[0]; ++k) {
        f = fonts[k];
        dk_text_copy(t, sizeof t, s->title);
        int cells = gfx_text_cells(t);
        const bool last = k + 1u == sizeof fonts / sizeof fonts[0];
        while (cells > 0 && !dkr_box_inside(
                   gfx_rect_make(MIDX - (cells * f->width + DKR_TAG_PAD) / 2,
                                 TAG_Y - DKR_TAG_H / 2, cells * f->width
                                 + DKR_TAG_PAD, DKR_TAG_H), r->text_in - 1)) {
            if (!last) {
                cells = 0;
                break;
            }
            t[gfx_text_prefix(s->title, --cells)] = '\0';
        }
        if (cells > 0) {
            break;
        }
    }
    if (strcmp(t, s->title) != 0) {
        ++r->shortened;
    }
    const int w = gfx_text_width(f, t, 1) + DKR_TAG_PAD;
    gfx_fill_chamfer_rect_ex(c, MIDX - w / 2, TAG_Y - DKR_TAG_H / 2, w,
                             DKR_TAG_H, 0, DKR_TAG_CUT, 0, DKR_TAG_CUT,
                             dkr_col(s->title_dim ? UI_C_PANEL_HI
                                                  : UI_C_ACCENT));
    dkr_put(r, c, f, t, MIDX - gfx_text_width(f, t, 1) / 2,
            TAG_Y + 1 - dkr_metric(f)->mid,
            dkr_col(s->title_dim ? UI_C_TEXT_DIM : UI_C_TEXT_ON_LIGHT), -1);
}

void dkr_icons(dkr_render_t *r, gfx_canvas_t *c, const dial_scene_t *s,
               const gfx_font_t *f, int left, int right, int y)
{
    if (s->pill != DIAL_PILL_NONE) {
        const bool armed = s->pill == DIAL_PILL_ARMED;
        const int w = right - left + 1;
        gfx_fill_round_rect(c, left, y - DKR_PILL_H / 2, w, DKR_PILL_H,
                            DKR_PILL_H / 2,
                            dkr_col(armed ? UI_C_DANGER : UI_C_PANEL_HI));
        if (!armed) {
            gfx_draw_round_rect(c, left, y - DKR_PILL_H / 2, w, DKR_PILL_H,
                                DKR_PILL_H / 2, dkr_col(UI_C_EDGE));
        }
        const int tw = gfx_text_width(f, s->pill_text, 1);
        dkr_put(r, c, f, s->pill_text, left + (w - tw) / 2,
                y - dkr_metric(f)->mid,
                dkr_col(armed ? UI_C_TEXT_ON_LIGHT : UI_C_TEXT), -1);
    }
    const uint8_t icon = s->icons_dim ? UI_C_TEXT_FAINT : UI_C_TEXT_DIM;
    /* Four bars, 3px wide, 5, 8, 11 and 14px tall, left of the pill. */
    const int bx = left - DKR_ICON_GAP - DKR_BARS_W;
    for (int i = 0; i < 4; ++i) {
        const int h = 5 + 3 * i;
        gfx_fill_rect(c, bx + 5 * i, y + 7 - h + 1, 3, h,
                      dkr_col(i < s->bars ? s->bars_color : UI_C_PANEL_HI));
    }
    /* The battery right of the pill: a 22 x 11 body and a 2 x 5 nub, its
     * fill by the reading, a dash for an unknown one; or USB. */
    const int x = right + 1 + DKR_ICON_GAP;
    const int by = y - 5;
    if (s->usb) {
        dkr_put(r, c, &gfx_font_8x16, "USB", x,
                y - dkr_metric(&gfx_font_8x16)->mid, dkr_col(icon), -1);
        return;
    }
    gfx_draw_round_rect(c, x, by, DKR_BATT_W - 2, DKR_BATT_H, 3,
                        dkr_col(icon));
    gfx_fill_rect(c, x + DKR_BATT_W - 2, by + 3, 2, 5, dkr_col(icon));
    if (!s->batt_known) {
        gfx_fill_rect(c, x + 7, by + 5, 8, 1, dkr_col(icon));
    } else if (s->batt_pct > 0u) {
        const uint8_t fc = s->icons_dim ? UI_C_TEXT_FAINT
                           : s->batt_pct > 30u ? UI_C_OK
                           : s->batt_pct > 15u ? UI_C_WARN : UI_C_DANGER;
        const int fw = (16 * s->batt_pct + 50) / 100;
        gfx_fill_rect(c, x + 3, by + 3, fw < 1 ? 1 : fw, 5, dkr_col(fc));
    }
}

/** @brief The pill, the link bars and the battery, centered on the row
 *         under the tag.  @param r the renderer @param c the canvas
 *         @param s the scene */
static void draw_pill_row(dkr_render_t *r, gfx_canvas_t *c,
                          const dial_scene_t *s)
{
    static const gfx_font_t *const fonts[] = {
        &gfx_font_10x20, &gfx_font_8x16,
    };
    const gfx_font_t *f = fonts[0];
    int left = MIDX;
    int right = MIDX - 1;
    for (size_t k = 0; k < sizeof fonts / sizeof fonts[0]; ++k) {
        f = fonts[k];
        const int w = s->pill != DIAL_PILL_NONE
                          ? gfx_text_width(f, s->pill_text, 1) + DKR_PILL_PAD
                          : 2 * DKR_PILL_PAD;
        left = MIDX - w / 2;
        right = left + w - 1;
        if (dkr_box_inside(gfx_rect_make(left - DKR_ICON_GAP - DKR_BARS_W,
                                         BARS_BOTTOM - 13, DKR_BARS_W, 14),
                           r->text_in - 1)
            && dkr_box_inside(gfx_rect_make(right + 1 + DKR_ICON_GAP, BATT_Y,
                                            DKR_BATT_W, DKR_BATT_H),
                              r->text_in - 1)) {
            break;
        }
    }
    dkr_icons(r, c, s, f, left, right, PILL_Y);
}

void dkr_cell(dkr_render_t *r, gfx_canvas_t *c, const dial_scene_t *s,
              int i)
{
    static const gfx_font_t *const values[] = {
        &gfx_font_16x28, &gfx_font_12x24, &gfx_font_10x20, &gfx_font_8x16,
        &gfx_font_6x12,
    };
    const dial_cell_t *e = &s->cell[i];
    if (!e->used) {
        return;
    }
    const gfx_rect_t at = dkr_cell_at(r->turn, i);
    const int cx = at.x + CELL_W / 2;
    const int cy = at.y + 23;
    const gfx_color_t fg = s->dim ? dk518_color(e->color, DIM_MIX)
                                  : dkr_col(e->color);
    const gfx_font_t *lf = gfx_text_width(&gfx_font_8x16, e->label, 1)
                                   <= CELL_W - 2 ? &gfx_font_8x16
                                                 : &gfx_font_6x12;
    char label[sizeof e->label];
    dk_text_copy(label, sizeof label, e->label);
    for (int cells = gfx_text_cells(label);
         cells > 0 && gfx_text_width(lf, label, 1) > CELL_W - 2; --cells) {
        label[gfx_text_prefix(e->label, cells - 1)] = '\0';
    }
    if (strcmp(label, e->label) != 0) {
        ++r->shortened;
    }
    dkr_put(r, c, lf, label, cx - gfx_text_width(lf, label, 1) / 2, cy - 23,
            dkr_col(UI_C_TEXT_FAINT), i);
    const gfx_font_t *uf = &gfx_font_8x16;
    const gfx_font_t *vf = values[0];
    int total = 0;
    for (size_t k = 0; k < sizeof values / sizeof values[0]; ++k) {
        vf = values[k];
        uf = vf == &gfx_font_6x12 ? &gfx_font_6x12 : &gfx_font_8x16;
        const int wu = gfx_text_width(uf, e->unit, 1);
        total = gfx_text_width(vf, e->value, 1) + (wu > 0 ? 2 + wu : 0);
        if (total <= CELL_W - 2) {
            break;
        }
    }
    if (total > CELL_W - 2) {
        ++r->shortened;
        return;
    }
    const int vx = cx - total / 2;
    dkr_put(r, c, vf, e->value, vx, cy + 18 - dkr_metric(vf)->base, fg, i);
    dkr_put(r, c, uf, e->unit, vx + gfx_text_width(vf, e->value, 1) + 2,
            cy + 18 - dkr_metric(uf)->base, fg, i);
}

/** @brief A scene row of the M5's 240 x 240 face taken about the body's
 *         middle at 3/2.  @param y the M5 row @return the row here */
static int row(int y)
{
    return MIDY + (y - 120) * 3 / 2;
}

void dkr_number(dkr_render_t *r, gfx_canvas_t *c, const dkr_area_t *a,
                const dial_block_t *b, int y)
{
    static const gfx_font_t *const nums[] = {
        &gfx_font_num_32x44, &gfx_font_num_24x30, &gfx_font_16x28,
        &gfx_font_12x24, &gfx_font_10x20, &gfx_font_8x16,
    };
    static const gfx_font_t *const units[] = {
        &gfx_font_16x28, &gfx_font_12x24, &gfx_font_12x24,
        &gfx_font_10x20, &gfx_font_8x16, &gfx_font_8x16,
    };
    for (size_t k = 0; k < sizeof nums / sizeof nums[0]; ++k) {
        const gfx_font_t *nf = nums[k];
        const gfx_font_t *uf = units[k];
        if (!dkr_holds(nf, b->text)) {
            continue;
        }
        const int wn = gfx_text_width(nf, b->text, 1);
        const int wu = gfx_text_width(uf, b->unit, 1);
        const int total = wn + (wu > 0 ? 6 + wu : 0);
        const int nx = a->align == DKR_AL_LEFT    ? a->x
                       : a->align == DKR_AL_RIGHT ? a->x - total
                                                  : a->x - total / 2;
        const int ny = y - dkr_metric(nf)->mid;
        const int uy = ny + dkr_metric(nf)->base - dkr_metric(uf)->base;
        if (nx >= a->left && nx + total <= a->right
            && dkr_inside(a->w, a->h, gfx_rect_make(nx, ny, wn, nf->height),
                          r->text_in)
            && dkr_inside(a->w, a->h,
                          gfx_rect_make(nx + wn + 6, uy, wu,
                                        wu > 0 ? uf->height : 0),
                          r->text_in)) {
            dkr_put(r, c, nf, b->text, nx, ny, dkr_col(b->color), -1);
            dkr_put(r, c, uf, b->unit, nx + wn + 6, uy,
                    dkr_col(UI_C_TEXT_DIM), -1);
            return;
        }
    }
    ++r->shortened;
}

void dkr_block(dkr_render_t *r, gfx_canvas_t *c, const dkr_area_t *a,
               const dial_block_t *b, int y, int top, int room)
{
    dkr_laid_t laid;
    if (b->text[0] == '\0') {
        return;
    }
    if (b->kind == DIAL_B_NUMBER) {
        dkr_number(r, c, a, b, y);
        return;
    }
    const int most = b->lines < 1 ? 1 : b->lines > 3 ? 3 : b->lines;
    if (!dkr_lay(a, &laid, b->text, y, top, most, room, r->text_in)) {
        ++r->shortened;
    }
    for (int i = 0; i < laid.n; ++i) {
        dkr_put(r, c, laid.line[i].font, laid.line[i].text, laid.line[i].x,
                laid.line[i].y, dkr_col(b->color), -1);
    }
    if (b->kind != DIAL_B_FOCUS || laid.n == 0) {
        return;
    }
    const gfx_color_t ac = dkr_col(UI_C_ACCENT);
    const int tw = gfx_text_width(laid.line[0].font, laid.line[0].text, 1);
    const int mid = laid.line[0].x + tw / 2;
    int half = tw / 2 + 12;
    while (half > 12
           && (mid - half < a->left || mid + half > a->right
               || !dkr_inside(a->w, a->h,
                              gfx_rect_make(mid - half, y - 22, 2 * half, 45),
                              r->text_in - 1))) {
        --half;
    }
    const int x0 = mid - half;
    const int x1 = mid + half - 1;
    const int y0 = y - 22;
    const int y1 = y + 22;
    gfx_fill_rect(c, x0, y0, 10, 2, ac);
    gfx_fill_rect(c, x0, y0, 2, 10, ac);
    gfx_fill_rect(c, x1 - 9, y0, 10, 2, ac);
    gfx_fill_rect(c, x1 - 1, y0, 2, 10, ac);
    gfx_fill_rect(c, x0, y1 - 1, 10, 2, ac);
    gfx_fill_rect(c, x0, y1 - 9, 2, 10, ac);
    gfx_fill_rect(c, x1 - 9, y1 - 1, 10, 2, ac);
    gfx_fill_rect(c, x1 - 1, y1 - 9, 2, 10, ac);
}

/**
 * @brief A list's rim tick @p i of @p n: a stroke across the ring band,
 *        2px wide in GRID, the focused one 3px in the accent, antialiased
 *        by the distance to its spine.
 * @param c     the canvas
 * @param i     the tick
 * @param n     the ticks
 * @param focus the accent's tick
 */
static void tick(gfx_canvas_t *c, int i, int n, bool focus)
{
    gfx_rrect_t p;
    gfx_rrect_make(&p, TICK_IN, TICK_IN, (float)c->width - TICK_IN,
                   (float)c->height - TICK_IN, (float)DKR_OUTLINE_R - TICK_IN);
    const float t = TICK_FROM + TICK_SWEEP * ((float)i + 0.5f) / (float)n;
    float mx = 0.0f;
    float my = 0.0f;
    float ax = 0.0f;
    float ay = 0.0f;
    float bx = 0.0f;
    float by = 0.0f;
    gfx_rrect_point(&p, t, &mx, &my);
    gfx_rrect_point(&p, t - 0.002f, &ax, &ay);
    gfx_rrect_point(&p, t + 0.002f, &bx, &by);
    /* The outward normal of a clockwise path: the tangent turned left. */
    float nx = by - ay;
    float ny = -(bx - ax);
    const float nl = sqrtf(nx * nx + ny * ny);
    nx /= nl;
    ny /= nl;
    const float x0 = mx - nx * TICK_HALF;
    const float y0 = my - ny * TICK_HALF;
    const float ux = 2.0f * nx * TICK_HALF;
    const float uy = 2.0f * ny * TICK_HALF;
    const float half = focus ? 1.5f : 1.0f;
    const gfx_color_t fg = dkr_col(focus ? UI_C_ACCENT : UI_C_GRID);
    const float len2 = ux * ux + uy * uy;
    for (int y = (int)floorf(fminf(y0, y0 + uy) - 2.0f);
         y <= (int)ceilf(fmaxf(y0, y0 + uy) + 2.0f); ++y) {
        for (int x = (int)floorf(fminf(x0, x0 + ux) - 2.0f);
             x <= (int)ceilf(fmaxf(x0, x0 + ux) + 2.0f); ++x) {
            if (x < 0 || y < 0 || x >= c->width || y >= c->height) {
                continue;
            }
            const float px = (float)x + 0.5f - x0;
            const float py = (float)y + 0.5f - y0;
            float k = (px * ux + py * uy) / len2;
            k = k < 0.0f ? 0.0f : k > 1.0f ? 1.0f : k;
            const float dx = px - k * ux;
            const float dy = py - k * uy;
            const float cov = half + 0.5f - sqrtf(dx * dx + dy * dy);
            if (cov > 0.0f) {
                gfx_color_t *q = &c->pixels[(size_t)y * (size_t)c->stride
                                            + (size_t)x];
                *q = gfx_lerp(*q, fg, (uint8_t)lroundf(fminf(cov, 1.0f)
                                                       * 255.0f));
            }
        }
    }
}

/** @brief A face's rim decoration along the outline.  @param c the canvas
 *  @param deco DIAL_DECO_* */
static void decoration(gfx_canvas_t *c, uint8_t deco)
{
    gfx_rrect_t p;
    if (deco == DIAL_DECO_DASHED) {
        const float in = 6.0f;
        gfx_rrect_make(&p, in, in, (float)c->width - in,
                       (float)c->height - in, (float)DKR_OUTLINE_R - in);
        gfx_rrect_dashes(c, &p, 9.0f, 24, 8.0f / 15.0f, dkr_col(UI_C_DANGER));
    } else if (deco == DIAL_DECO_BIND || deco == DIAL_DECO_WAIT) {
        ring_path(c->width, c->height, 0, &p);
        gfx_rrect_stroke(c, &p, DKR_RING_W, 0.0f, 1.0f,
                         dkr_col(deco == DIAL_DECO_BIND ? UI_C_EDGE
                                                        : UI_C_GRID));
        if (deco == DIAL_DECO_BIND) {
            ring_path(c->width, c->height, 4, &p);
            gfx_rrect_stroke(c, &p, DKR_RING_W, 0.0f, 1.0f,
                             dkr_col(UI_C_GRID));
        }
    }
}

void dkr_rim(gfx_canvas_t *c, const dial_scene_t *s, bool skip0)
{
    decoration(c, s->deco);
    for (int i = 0; i < DIAL_RINGS; ++i) {
        const dial_ring_t *g = &s->ring[i];
        if (!g->used) {
            continue;
        }
        gfx_rrect_t p;
        ring_path(c->width, c->height, i, &p);
        gfx_rrect_stroke(c, &p, DKR_RING_W, 0.0f, 1.0f,
                         dk518_color(g->color, TRACK_MIX));
        if (g->end > 0u && !(skip0 && i == 0)) {
            const float f = (float)g->end / (float)GFX_RING_TURN;
            const gfx_color_t fg = s->dim ? dk518_color(g->color, DIM_MIX)
                                          : dkr_col(g->color);
            if (g->ccw) {
                gfx_rrect_stroke(c, &p, DKR_RING_W, 1.0f - f, 1.0f, fg);
            } else {
                gfx_rrect_stroke(c, &p, DKR_RING_W, 0.0f, f, fg);
            }
        }
    }
    for (int i = 0; i < s->ticks; ++i) {
        tick(c, i, s->ticks, i == s->tick_cur);
    }
}

int dkr_text_inset(const dial_scene_t *s)
{
    int in = 6;
    for (int i = 0; i < DIAL_RINGS; ++i) {
        const int e = dkr_ring_inset(i) + DKR_RING_W + 2;
        if (s->ring[i].used && e > in) {
            in = e;
        }
    }
    const int tick_in = (int)(TICK_IN + TICK_HALF + 2.5f);
    if (s->ticks > 0u && tick_in > in) {
        in = tick_in;
    }
    const int deco = s->deco == DIAL_DECO_DASHED ? 13
                     : s->deco == DIAL_DECO_BIND ? dkr_ring_inset(4)
                                                   + DKR_RING_W + 2
                     : s->deco == DIAL_DECO_WAIT ? dkr_ring_inset(0)
                                                   + DKR_RING_W + 2 : 0;
    return deco > in ? deco : in;
}

/**
 * @brief The rows free above and below a body block's middle for more
 *        lines.  A neighbour that keeps its height (a hint, a numeral, a
 *        focus) leaves the gap to its own half height (10, 24 and 23
 *        rows); a text block that may wrap as well gets half the gap.  The
 *        pill's row bounds it above, the text area's bottom below.  A
 *        focus block itself has no limit: its brackets frame one line.
 * @param s the scene
 * @param i the block
 * @return rows, 0 or more; -1 for a focus or a numeral
 */
static int room_of(const dial_scene_t *s, int i)
{
    if (s->block[i].kind != DIAL_B_TEXT) {
        return -1;
    }
    const int y = row(s->block[i].y);
    int up = y - (PILL_Y + DKR_PILL_H / 2 + 2);
    int down = DKR_H - 24 - y;
    for (int k = 0; k < DIAL_BLOCKS + 2; ++k) {
        const bool hint = k >= DIAL_BLOCKS;
        const dial_block_t *o = hint ? &s->hint[k - DIAL_BLOCKS]
                                     : &s->block[k];
        if (k == i || o->text[0] == '\0') {
            continue;
        }
        const int oy = hint ? k_hint_y[k - DIAL_BLOCKS] : row(o->y);
        const int gap = oy > y ? oy - y : y - oy;
        const int free = hint ? gap - 10
                         : o->kind == DIAL_B_NUMBER ? gap - 24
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

/** @brief The whole face in portrait. @param r the renderer @param c the
 *  canvas @param s the scene */
static void draw_full(dkr_render_t *r, gfx_canvas_t *c,
                      const dial_scene_t *s)
{
    gfx_clear(c, dkr_col(UI_C_BG));
    dkr_rim(c, s, false);
    draw_title(r, c, s);
    draw_pill_row(r, c, s);
    if (s->face == DIAL_FACE_READING) {
        for (int i = 0; i < DIAL_CELLS; ++i) {
            dkr_cell(r, c, s, i);
        }
    } else {
        for (int i = 0; i < DIAL_BLOCKS; ++i) {
            const dial_block_t *b = &s->block[i];
            dkr_block(r, c, &k_portrait, b, row(b->y),
                      b->font >= DIAL_FONT_BIG ? 5 : b->font + 1,
                      room_of(s, i));
        }
    }
    /* The hints in 10x20, then 8x16, then 6x12, at their own rows. */
    for (int i = 0; i < 2; ++i) {
        dkr_block(r, c, &k_portrait, &s->hint[i], k_hint_y[i], 2, -1);
    }
}

bool dkr_render_init(dkr_render_t *r)
{
    if (r == NULL) {
        return false;
    }
    memset(r, 0, sizeof *r);
    r->text_in = DKR_TEXT_IN;
    r->turn = DKR_TURN_NONE;
    return true;
}

bool dkr_render_turn(dkr_render_t *r, uint8_t turn)
{
    if (r == NULL || turn >= DKR_TURN_N) {
        return false;
    }
    r->turn = turn;
    r->valid = false;
    return true;
}

dkr_draw_t dkr_render_scene(dkr_render_t *r, gfx_canvas_t *c,
                            const dial_scene_t *s)
{
    int w = 0;
    int h = 0;
    if (r == NULL || c == NULL || s == NULL) {
        return DKR_NONE;
    }
    dkr_frame_size(r->turn, &w, &h);
    if (c->width != w || c->height != h) {
        return DKR_NONE;
    }
    if (r->valid && dk518_scene_same(s, &r->shown)) {
        return DKR_SAME;
    }
    r->text_in = dkr_text_inset(s);
    if (r->turn == DKR_TURN_NONE) {
        draw_full(r, c, s);
    } else {
        dkr_land_full(r, c, s);
    }
    r->shown = *s;
    r->valid = true;
    return DKR_DRAWN;
}
