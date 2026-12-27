/**
 * @file
 * @brief Drawing a page (nui.h) in the panel's look: the tag's chamfer and
 *        chevron, the buttons' rounded faces and hairline, the rows
 *        with the value in the accent, the choice rows, the tiles, the
 *        keys, the reading cards with their colour tick.  The shapes,
 *        radii and colour roles are shared/ui's (ui_shapes.c), drawn at
 *        the node's sizes.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nui.h"

#include <stdio.h>
#include <string.h>

#include "ui_theme.h"

/** @brief A key's corner radius, px (UI_R_CTL). */
#define R_CTL 8
/** @brief The tag's cut corner and a card's, px (UI_CHAMFER). @{ */
#define CHAMFER     10
#define CHAMFER_ROW 8 /**< a card's */
/** @} */
/** @brief Text's distance from a face's edge, px. */
#define PAD 8
/** @brief A pressed face's blend toward white (ui_button_font()'s). */
#define PRESS_MIX 110u

/** @brief Texts drawn wider than their box since nui_clipped() last ran. */
static unsigned s_clipped;

unsigned nui_clipped(void)
{
    const unsigned n = s_clipped;
    s_clipped = 0u;
    return n;
}

void nui_copy(char *dst, size_t n, const char *src)
{
    if (dst == NULL || n == 0u) {
        return;
    }
    const char *s = src != NULL ? src : "";
    size_t k = strlen(s);
    if (k >= n) {
        ++s_clipped;   /* a text cut short is a text cut */
        k = n - 1u;
        /* Cut before a character's continuation bytes, not inside it. */
        while (k > 0u && ((unsigned char)s[k] & 0xC0u) == 0x80u) {
            --k;
        }
    }
    memcpy(dst, s, k);
    dst[k] = '\0';
}

/**
 * @brief gfx_text_in(), counting a text wider or taller than its box.
 * @param c     the canvas
 * @param box   the box
 * @param s     the text
 * @param font  the font
 * @param fg    the colour
 * @param scale the scale
 * @param align gfx_align_t
 */
static void put(gfx_canvas_t *c, gfx_rect_t box, const char *s,
                const gfx_font_t *font, gfx_color_t fg, int scale,
                gfx_align_t align)
{
    if (s != NULL && s[0] != '\0'
        && (gfx_text_width(font, s, scale) > box.w
            || gfx_text_height(font, scale) > box.h)) {
        ++s_clipped;
    }
    gfx_text_in(c, box, s, font, fg, scale, align);
}

/** @brief A palette colour.  @param id ui_color_id_t
 *  @return the colour, RGB565 */
static gfx_color_t col(uint8_t id)
{
    return nui_color(id);
}

gfx_color_t nui_ink(gfx_color_t face)
{
    uint8_t r;
    uint8_t g;
    uint8_t b;
    gfx_unpack(face, &r, &g, &b);
    /* 107 of 255: the red of STOP reads better with the dark ink, the blue
     * grey of an edge with the light one. */
    return (299u * r + 587u * g + 114u * b) / 1000u >= 107u
               ? col(UI_C_TEXT_ON_FILL) : col(UI_C_TEXT);
}

void nui_card(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t fill,
              gfx_color_t edge)
{
    gfx_fill_chamfer_rect_ex(c, r.x, r.y, r.w, r.h, CHAMFER_ROW, 0,
                             CHAMFER_ROW, 0, fill);
    gfx_draw_chamfer_rect_ex(c, r.x, r.y, r.w, r.h, CHAMFER_ROW, 0,
                             CHAMFER_ROW, 0, edge);
}

void nui_key(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t fill,
             gfx_color_t edge)
{
    gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, R_CTL, fill);
    if (edge != fill) {
        gfx_draw_round_rect(c, r.x, r.y, r.w, r.h, R_CTL, edge);
    }
}

void nui_tag(gfx_canvas_t *c, gfx_rect_t r, const char *s,
             const gfx_font_t *f, int cut)
{
    gfx_fill_chamfer_rect_ex(c, r.x, r.y, r.w, r.h, 0, cut, 0, cut,
                             col(UI_C_ACCENT));
    gfx_text_in(c, r, s, f, col(UI_C_TEXT_ON_FILL), 1, GFX_ALIGN_CENTER);
}

void nui_bolt(gfx_canvas_t *c, int x, int y, gfx_color_t ink)
{
    gfx_fill_trapezoid(c, y - 5, 6, x, x + 3, x - 3, x, ink);
    gfx_fill_rect(c, x - 3, y, 7, 1, ink);
    gfx_fill_trapezoid(c, y + 1, 5, x, x + 3, x - 2, x - 1, ink);
}

/**
 * @brief A text in the largest font up to @p max that fits the box.
 * @param c     the canvas
 * @param box   the box
 * @param s     the text
 * @param max   nui_font_t
 * @param ink   the colour
 * @param align gfx_align_t
 */
static void text_in(gfx_canvas_t *c, gfx_rect_t box, const char *s,
                    uint8_t max, gfx_color_t ink, gfx_align_t align)
{
    if (s == NULL || s[0] == '\0' || box.w <= 0 || box.h <= 0) {
        return;
    }
    const uint8_t f = nui_fit(s, box.w, box.h, max);
    put(c, box, s, nui_font(f), ink, 1, align);
}

/**
 * @brief A label in one line, or in two broken at the last space that
 *        lets both fit, centered in the box.
 * @param c    the canvas
 * @param box  the box
 * @param s    the label
 * @param max  nui_font_t
 * @param ink  the colour
 * @param wrap two lines allowed
 */
static void label_in(gfx_canvas_t *c, gfx_rect_t box, const char *s,
                     uint8_t max, gfx_color_t ink, bool wrap)
{
    if (s == NULL || s[0] == '\0') {
        return;
    }
    const uint8_t f1 = nui_fit(s, box.w, box.h, max);
    const bool fits = gfx_text_width(nui_font(f1), s, 1) <= box.w;
    if (!wrap || (fits && f1 >= NUI_FONT_8) || box.h < 2 * 12 + 4) {
        text_in(c, box, s, max, ink, GFX_ALIGN_CENTER);
        return;
    }
    /* The break that leaves the longer line shortest: at a space, or
     * after a hyphen. */
    size_t at = 0u;
    size_t best = 0u;
    const size_t n = strlen(s);
    for (size_t i = 1u; i + 1u < n; ++i) {
        if (s[i] != ' ' && s[i] != '-') {
            continue;
        }
        const size_t la = s[i] == '-' ? i + 1u : i;
        const size_t lb = n - i - 1u;
        const size_t m = la > lb ? la : lb;
        if (at == 0u || m < best) {
            at = i;
            best = m;
        }
    }
    if (at == 0u) {
        text_in(c, box, s, max, ink, GFX_ALIGN_CENTER);
        return;
    }
    char a[NUI_TXT];
    size_t k = s[at] == '-' ? at + 1u : at;
    k = k < sizeof a ? k : sizeof a - 1u;
    memcpy(a, s, k);
    a[k] = '\0';
    const char *b = s + at + 1;
    const int lh = box.h / 2;
    uint8_t f = nui_fit(gfx_text_cells(a) > gfx_text_cells(b) ? a : b,
                        box.w, lh, max > NUI_FONT_10 ? NUI_FONT_10 : max);
    const int th = gfx_text_height(nui_font(f), 1);
    const int y0 = box.y + (box.h - 2 * th - 2) / 2;
    put(c, gfx_rect_make(box.x, y0, box.w, th), a, nui_font(f), ink,
                1, GFX_ALIGN_CENTER);
    put(c, gfx_rect_make(box.x, y0 + th + 2, box.w, th), b,
                nui_font(f), ink, 1, GFX_ALIGN_CENTER);
}

/**
 * @brief The panel's left chevron, a filled arrowhead.
 * @param c    the canvas
 * @param x    its left point's column
 * @param cy   its middle row
 * @param size its height, px
 * @param ink  the colour
 */
static void chevron_left(gfx_canvas_t *c, int x, int cy, int size,
                         gfx_color_t ink)
{
    const int half = size / 2;
    for (int i = 0; i <= half; ++i) {
        gfx_vline(c, x + i, cy - i, 2 * i + 1, ink);
    }
}

/**
 * @brief The right chevron of a row that opens something, ">".
 * @param c   the canvas
 * @param x   its left column
 * @param cy  its middle row
 * @param ink the colour
 */
static void chevron_right(gfx_canvas_t *c, int x, int cy, gfx_color_t ink)
{
    for (int i = 0; i < 6; ++i) {
        gfx_fill_rect(c, x + i, cy - 6 + i, 2, 2, ink);
        gfx_fill_rect(c, x + i, cy + 5 - i, 2, 2, ink);
    }
}

/** @brief The tag and the wordmark.  @param c the canvas @param it the
 *  item @param down pressed */
static void draw_tag(gfx_canvas_t *c, const nui_item_t *it, bool down)
{
    const gfx_rect_t r = it->r;
    gfx_color_t fill = col(UI_C_ACCENT);
    if (down) {
        fill = gfx_lerp(fill, GFX_WHITE, 120u);
    }
    /* A low tag of the 1.69 has a smaller cut: two cuts keep an edge. */
    const int cut = r.h >= 3 * CHAMFER ? CHAMFER : r.h / 3;
    gfx_fill_chamfer_rect_ex(c, r.x, r.y, r.w, r.h, 0, cut, 0, cut, fill);
    const gfx_color_t ink = col(UI_C_TEXT_ON_FILL);
    /* A title without BACK keeps 4px off its ends. */
    const int pad = (it->flags & NUI_F_BACK) != 0u ? PAD : 4;
    int x = r.x + pad;
    if ((it->flags & NUI_F_BACK) != 0u) {
        chevron_left(c, x, r.y + r.h / 2, 16, ink);
        x += 14;
    }
    text_in(c, gfx_rect_make(x, r.y, r.x + r.w - pad - x, r.h), it->text,
            it->font, ink, (it->flags & NUI_F_BACK) != 0u ? GFX_ALIGN_LEFT
                                                         : GFX_ALIGN_CENTER);
}

/** @brief A button or a key.  @param c the canvas @param it the item
 *  @param down pressed */
static void draw_button(gfx_canvas_t *c, const nui_item_t *it, bool down)
{
    const gfx_rect_t r = it->r;
    const bool off = (it->flags & NUI_F_OFF) != 0u;
    gfx_color_t body = off ? col(UI_C_PANEL_SUNK) : col(it->fill);
    gfx_color_t ink = off ? col(UI_C_TEXT_FAINT)
                          : nui_ink(body);
    if (down && !off) {
        body = gfx_lerp(body, GFX_WHITE, PRESS_MIX);
    }
    gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, R_CTL, body);
    if (off) {
        gfx_draw_round_rect(c, r.x, r.y, r.w, r.h, R_CTL, col(UI_C_EDGE));
    } else {
        gfx_hline(c, r.x + R_CTL, r.y + 1, r.w - 2 * R_CTL,
                  gfx_lerp(body, GFX_WHITE, 38u));
    }
    if ((it->flags & NUI_F_ON) != 0u) {
        gfx_draw_round_rect(c, r.x - 3, r.y - 3, r.w + 6, r.h + 6, R_CTL + 3,
                            col(UI_C_ACCENT));
        gfx_draw_round_rect(c, r.x - 2, r.y - 2, r.w + 4, r.h + 4, R_CTL + 2,
                            col(UI_C_ACCENT));
    }
    if (it->ink != UI_C_TEXT && !off) {
        ink = col(it->ink);
    }
    label_in(c, gfx_rect_make(r.x + 2, r.y + 2, r.w - 4, r.h - 4), it->text,
             it->font, ink, (it->flags & NUI_F_NOWRAP) == 0u);
}

/** @brief A list row: a round key where a tap opens something, else a cut
 *  card.  @param c the canvas @param it the item @param down pressed */
static void draw_row(gfx_canvas_t *c, const nui_item_t *it, bool down)
{
    const gfx_rect_t r = it->r;
    const bool off = (it->flags & NUI_F_OFF) != 0u;
    const gfx_color_t face = down && !off ? col(UI_C_PANEL_HI)
                                          : col(UI_C_PANEL);
    const gfx_color_t edge = down && !off ? col(UI_C_ACCENT) : col(UI_C_EDGE);
    if (it->act != 0u) {
        nui_key(c, r, face, edge);
    } else {
        nui_card(c, r, face, edge);
    }
    const bool more = it->act != 0u && !off;
    const int right = r.x + r.w - PAD - (more ? 12 : 0);
    if (more) {
        chevron_right(c, right + 4, r.y + r.h / 2,
                      col(it->ink != UI_C_TEXT ? it->ink : UI_C_ACCENT));
    }
    const gfx_color_t lab = off ? col(UI_C_TEXT_FAINT) : col(UI_C_TEXT);
    const gfx_color_t val = off ? col(UI_C_TEXT_FAINT)
                                : col(it->ink != UI_C_TEXT ? it->ink
                                                           : UI_C_ACCENT);
    const int w = right - (r.x + PAD);
    /* One line when both fit in 8x16 or larger, else the name over the
     * value. */
    for (uint8_t f = it->font; f >= NUI_FONT_8; --f) {
        const gfx_font_t *g = nui_font(f);
        const int lw = gfx_text_width(g, it->text, 1);
        const int vw = it->val[0] != '\0' ? gfx_text_width(g, it->val, 1)
                                            + 2 * PAD : 0;
        if (lw + vw <= w && gfx_text_height(g, 1) <= r.h) {
            put(c, gfx_rect_make(r.x + PAD, r.y, w - vw, r.h),
                        it->text, g, lab, 1, GFX_ALIGN_LEFT);
            put(c, gfx_rect_make(right - (vw - PAD), r.y,
                                         vw - PAD, r.h),
                        it->val, g, val, 1, GFX_ALIGN_RIGHT);
            return;
        }
        if (f == NUI_FONT_8) {
            break;
        }
    }
    /* A name too wide for one line in a row of 56px or more takes two
     * lines over the value. */
    const bool two = r.h >= 56
                     && gfx_text_width(nui_font(NUI_FONT_6), it->text, 1) > w;
    const int lh = two ? r.h * 2 / 3 : r.h / 2;
    if (two) {
        label_in(c, gfx_rect_make(r.x + PAD, r.y + 2, w, lh - 2), it->text,
                 NUI_FONT_8, lab, true);
    } else {
        text_in(c, gfx_rect_make(r.x + PAD, r.y + 2, w, lh - 2), it->text,
                NUI_FONT_8, lab, GFX_ALIGN_LEFT);
    }
    text_in(c, gfx_rect_make(r.x + PAD, r.y + lh, w, r.h - lh - 2), it->val,
            NUI_FONT_8, val, GFX_ALIGN_RIGHT);
}

/** @brief A choice of a popup list.  @param c the canvas @param it the
 *  item @param down pressed */
static void draw_opt(gfx_canvas_t *c, const nui_item_t *it, bool down)
{
    const gfx_rect_t r = it->r;
    const bool on = (it->flags & NUI_F_ON) != 0u;
    const gfx_color_t body = down && !on
        ? gfx_lerp(col(UI_C_PANEL_HI), GFX_WHITE, PRESS_MIX)
        : col(UI_C_PANEL_HI);
    /* The choice in force: its word and its edge in the accent. */
    nui_key(c, r, body, on ? col(UI_C_ACCENT) : body);
    if (!on) {
        gfx_hline(c, r.x + R_CTL, r.y + 1, r.w - 2 * R_CTL,
                  gfx_lerp(body, GFX_WHITE, 38u));
    }
    text_in(c, gfx_rect_make(r.x + PAD, r.y, r.w - 2 * PAD, r.h), it->text,
            it->font, col(on ? UI_C_ACCENT : UI_C_TEXT), GFX_ALIGN_CENTER);
}

/** @brief A hub tile.  @param c the canvas @param it the item @param down
 *  pressed */
static void draw_tile(gfx_canvas_t *c, const nui_item_t *it, bool down)
{
    const gfx_rect_t r = it->r;
    nui_key(c, r, down ? col(UI_C_PANEL_HI) : col(UI_C_PANEL),
            down ? col(UI_C_ACCENT) : col(UI_C_EDGE));
    const int nh = gfx_text_height(nui_font(it->font), 1);
    const int sub = it->sub[0] != '\0';
    const int total = nh + (sub ? 4 + 2 * 12 + 4 : 0);
    const int y0 = r.y + (r.h - total) / 2;
    text_in(c, gfx_rect_make(r.x + 4, y0, r.w - 8, nh), it->text, it->font,
            col(UI_C_TEXT), GFX_ALIGN_CENTER);
    if (sub) {
        label_in(c, gfx_rect_make(r.x + 4, y0 + nh + 4, r.w - 8, 28),
                 it->sub, NUI_FONT_6, col(it->ink != UI_C_TEXT
                                          ? it->ink : UI_C_TEXT_DIM), true);
    }
}

/** @brief A sunk field.  @param c the canvas @param it the item */
static void draw_field(gfx_canvas_t *c, const nui_item_t *it)
{
    const gfx_rect_t r = it->r;
    nui_card(c, r, col(UI_C_PANEL_SUNK), col(UI_C_EDGE));
    int top = r.y;
    if (it->sub[0] != '\0') {
        text_in(c, gfx_rect_make(r.x + PAD, r.y + 2, r.w - 2 * PAD, 12),
                it->sub, NUI_FONT_6, col(UI_C_TEXT_DIM),
                (it->flags & NUI_F_RIGHT) != 0u ? GFX_ALIGN_RIGHT
                                                : GFX_ALIGN_LEFT);
        top = r.y + 12;
    }
    text_in(c, gfx_rect_make(r.x + PAD, top, r.w - 2 * PAD, r.y + r.h - top),
            it->text, it->font, col(it->ink),
            (it->flags & NUI_F_LEFT) != 0u ? GFX_ALIGN_LEFT
                                           : GFX_ALIGN_RIGHT);
}

/**
 * @brief A bar in a rectangle.
 * @param c    the canvas
 * @param r    the track
 * @param v    permille; from the middle with mid, -1000 to 1000
 * @param mid  from the middle
 * @param ink  the fill's colour
 */
static void bar(gfx_canvas_t *c, gfx_rect_t r, int v, bool mid,
                gfx_color_t ink)
{
    gfx_fill_rect(c, r.x, r.y, r.w, r.h, col(UI_C_PANEL_SUNK));
    v = v < -1000 ? -1000 : v > 1000 ? 1000 : v;
    if (mid) {
        const int cx = r.x + r.w / 2;
        const int len = (r.w / 2) * (v < 0 ? -v : v) / 1000;
        gfx_fill_rect(c, v < 0 ? cx - len : cx, r.y, len, r.h, ink);
        gfx_vline(c, cx, r.y - 2, r.h + 4, col(UI_C_TEXT_DIM));
    } else if (v > 0) {
        gfx_fill_rect(c, r.x, r.y, r.w * v / 1000, r.h, ink);
    }
}

/** @brief A reading card.  @param c the canvas @param it the item */
static void draw_hero(gfx_canvas_t *c, const nui_item_t *it)
{
    const gfx_rect_t r = it->r;
    nui_card(c, r, col(UI_C_PANEL), col(UI_C_EDGE));
    const gfx_color_t ink = col(it->ink);
    const int bar_h = it->v2 != 0 ? 8 : 0;
    gfx_fill_rect(c, r.x + PAD, r.y + 8, 3, 12, ink);
    /* A card whose label or line does not fit its left two fifths stacks:
     * the label and the line on the top row, the number under them across
     * the card. */
    const int lw0 = r.w * 2 / 5;
    /* NUI_F_LEFT asks for it: the label left and the line right on one
     * row, the number under them. */
    const bool over = (it->flags & NUI_F_LEFT) != 0u;
    const bool stack = over
        || gfx_text_width(nui_font(NUI_FONT_8), it->text, 1) > lw0 - PAD - 7
        || gfx_text_width(nui_font(NUI_FONT_6), it->sub, 1) > lw0 - PAD;
    const int lw = stack ? r.w : lw0;
    const int top = stack ? (it->sub[0] != '\0' && !over ? 32 : 18) : 0;
    if (stack) {
        text_in(c, gfx_rect_make(r.x + PAD + 7, r.y + 4, r.w - 2 * PAD - 7,
                                 14),
                it->text, NUI_FONT_8, col(UI_C_TEXT), GFX_ALIGN_LEFT);
        text_in(c, gfx_rect_make(r.x + (over ? r.w / 2 : PAD),
                                 r.y + (over ? 5 : 18),
                                 over ? r.w / 2 - PAD : r.w - 2 * PAD, 12),
                it->sub, NUI_FONT_6, col(UI_C_TEXT_DIM),
                over ? GFX_ALIGN_RIGHT : GFX_ALIGN_LEFT);
    } else {
        text_in(c, gfx_rect_make(r.x + PAD + 7, r.y + 6, lw - PAD - 7, 16),
                it->text, NUI_FONT_8, col(UI_C_TEXT), GFX_ALIGN_LEFT);
        text_in(c, gfx_rect_make(r.x + PAD, r.y + r.h - bar_h - 15,
                                 lw - PAD, 12),
                it->sub, NUI_FONT_6, col(UI_C_TEXT_DIM), GFX_ALIGN_LEFT);
    }
    /* The number right, its unit after it at the number's foot. */
    const gfx_font_t *uf = nui_font(it->sfont);
    const int uw = it->unit[0] != '\0' ? gfx_text_width(uf, it->unit, 1) + 3
                                       : 0;
    const int nx = stack ? r.x + PAD : r.x + lw;
    const int nw = r.x + r.w - PAD - uw - nx;
    const int nh = r.h - bar_h - 4 - top;
    const uint8_t nf = nui_fit(it->val, nw, nh, it->font);
    const gfx_font_t *g = nui_font(nf);
    const int th = gfx_text_height(g, 1);
    const int ny = r.y + top + 2 + (nh - th) / 2;
    put(c, gfx_rect_make(nx, ny, nw, th), it->val, g, ink, 1,
                GFX_ALIGN_RIGHT);
    if (uw > 0) {
        const int uh = gfx_text_height(uf, 1);
        put(c, gfx_rect_make(r.x + r.w - PAD - uw + 3,
                                     ny + th - uh - 1, uw - 3, uh),
                    it->unit, uf, ink, 1, GFX_ALIGN_LEFT);
    }
    if (bar_h > 0) {
        bar(c, gfx_rect_make(r.x + PAD, r.y + r.h - 8, r.w - 2 * PAD, 3),
            it->v, (it->flags & NUI_F_MID) != 0u, ink);
    }
}

/** @brief The link's dot and word.  @param c the canvas @param it the
 *  item */
static void draw_state(gfx_canvas_t *c, const nui_item_t *it)
{
    const gfx_rect_t r = it->r;
    gfx_fill_circle_aa(c, r.x + 5, r.y + r.h / 2, 4, col(it->ink));
    text_in(c, gfx_rect_make(r.x + 13, r.y, r.w - 13, r.h), it->text,
            it->font, col(UI_C_TEXT), GFX_ALIGN_LEFT);
}

/** @brief The battery.  @param c the canvas @param it the item */
static void draw_batt(gfx_canvas_t *c, const nui_item_t *it)
{
    const gfx_rect_t r = it->r;
    if (it->text[0] != '\0') {
        text_in(c, r, it->text, it->font, col(it->ink), GFX_ALIGN_CENTER);
        return;
    }
    const int bw = 22;
    const int bh = 11;
    const int x = r.x;
    const int y = r.y + (r.h - bh) / 2;
    gfx_draw_rect(c, x, y, bw, bh, col(UI_C_TEXT_DIM));
    gfx_fill_rect(c, x + bw, y + 3, 2, bh - 6, col(UI_C_TEXT_DIM));
    const int pct = it->v < 0 ? 0 : it->v > 100 ? 100 : it->v;
    gfx_fill_rect(c, x + 2, y + 2, (bw - 4) * pct / 100, bh - 4,
                  col(it->ink));
    char b[8];
    snprintf(b, sizeof b, "%d%%", pct);
    text_in(c, gfx_rect_make(x + bw + 5, r.y, r.w - bw - 5, r.h), b,
            NUI_FONT_6, col(it->ink == UI_C_OK ? UI_C_TEXT_DIM : it->ink),
            GFX_ALIGN_LEFT);
}

/** @brief The link bars.  @param c the canvas @param it the item */
static void draw_bars(gfx_canvas_t *c, const nui_item_t *it)
{
    const gfx_rect_t r = it->r;
    for (int i = 0; i < 4; ++i) {
        const int h = 4 + 3 * i;
        gfx_fill_rect(c, r.x + 5 * i, r.y + r.h - h, 3, h,
                      i < it->v ? col(it->ink) : col(UI_C_EDGE));
    }
}

/** @brief A scroll bar.  @param c the canvas @param it the item */
static void draw_scroll(gfx_canvas_t *c, const nui_item_t *it)
{
    const gfx_rect_t r = it->r;
    gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, r.w / 2, col(UI_C_PANEL_SUNK));
    if (it->v3 <= 0) {
        return;
    }
    const int y0 = r.y + r.h * it->v / it->v3;
    int h = r.h * it->v2 / it->v3;
    h = h < r.w * 2 ? r.w * 2 : h;
    gfx_fill_round_rect(c, r.x, y0 + h > r.y + r.h ? r.y + r.h - h : y0, r.w,
                        h, r.w / 2, col(UI_C_ACCENT));
}

/** @brief Step dots.  @param c the canvas @param it the item */
static void draw_steps(gfx_canvas_t *c, const nui_item_t *it)
{
    const gfx_rect_t r = it->r;
    const int n = it->v2 > 0 ? it->v2 : 1;
    const int pitch = r.w / n;
    for (int i = 0; i < n; ++i) {
        const int cx = r.x + pitch * i + pitch / 2;
        const int cy = r.y + r.h / 2;
        const uint8_t id = i < it->v ? UI_C_OK
                           : i == it->v ? UI_C_ACCENT : UI_C_EDGE;
        gfx_fill_circle_aa(c, cx, cy, i == it->v ? 6 : 4, col(id));
    }
}

/** @brief The safe outline stroked.  @param c the canvas @param it the
 *  item @param f the frame */
static void draw_rim(gfx_canvas_t *c, const nui_item_t *it,
                     const nui_frame_t *f)
{
    const int t = it->v > 0 ? it->v : 4;
    if (f->corner == 0) {
        gfx_fill_circle_aa(c, f->w / 2, f->h / 2, f->radius, col(it->ink));
        gfx_fill_circle_aa(c, f->w / 2, f->h / 2, f->radius - t,
                           col(UI_C_BG));
        return;
    }
    const int in = f->inset;
    gfx_fill_round_rect(c, in, in, f->w - 2 * in, f->h - 2 * in, f->radius,
                        col(it->ink));
    gfx_fill_round_rect(c, in + t, in + t, f->w - 2 * (in + t),
                        f->h - 2 * (in + t), f->radius - t, col(UI_C_BG));
}

void nui_draw(const nui_page_t *p, gfx_canvas_t *c, uint16_t down)
{
    if (p == NULL || c == NULL) {
        return;
    }
    const nui_frame_t *f = nui_frame(p->geo);
    gfx_clear(c, col(UI_C_BG));
    for (unsigned i = 0u; i < p->n; ++i) {
        const nui_item_t *it = &p->it[i];
        const bool dn = down != 0u && it->act == down;
        switch (it->kind) {
        case NUI_K_TEXT:
            if ((it->flags & (NUI_F_LEFT | NUI_F_RIGHT)) == 0u) {
                /* A centered text wraps onto two lines where its box
                 * holds them. */
                label_in(c, it->r, it->text, it->font, col(it->ink), true);
                break;
            }
            text_in(c, it->r, it->text, it->font, col(it->ink),
                    (it->flags & NUI_F_LEFT) != 0u ? GFX_ALIGN_LEFT
                                                   : GFX_ALIGN_RIGHT);
            break;
        case NUI_K_TAG:
        case NUI_K_MARK:
            draw_tag(c, it, dn);
            break;
        case NUI_K_BTN:
        case NUI_K_KEY:
            draw_button(c, it, dn);
            break;
        case NUI_K_ROW:
            draw_row(c, it, dn);
            break;
        case NUI_K_OPT:
            draw_opt(c, it, dn);
            break;
        case NUI_K_TILE:
            draw_tile(c, it, dn);
            break;
        case NUI_K_FIELD:
            draw_field(c, it);
            break;
        case NUI_K_HERO:
            draw_hero(c, it);
            break;
        case NUI_K_BAR:
            bar(c, it->r, it->v, (it->flags & NUI_F_MID) != 0u,
                col(it->ink));
            break;
        case NUI_K_STATE:
            draw_state(c, it);
            break;
        case NUI_K_BATT:
            draw_batt(c, it);
            break;
        case NUI_K_BARS:
            draw_bars(c, it);
            break;
        case NUI_K_SCROLL:
            draw_scroll(c, it);
            break;
        case NUI_K_STEPS:
            draw_steps(c, it);
            break;
        case NUI_K_RIM:
            draw_rim(c, it, f);
            break;
        default:
            break;
        }
    }
}

/**
 * @brief Whether two items are drawn alike.
 * @param a an item
 * @param b another
 * @return true when every field that draws is equal
 */
static bool same_item(const nui_item_t *a, const nui_item_t *b)
{
    return memcmp(a, b, sizeof *a) == 0;
}

/** @brief The rectangle around two.  @param a one @param b the other
 *  @return the smallest rectangle holding both */
static gfx_rect_t rect_join(gfx_rect_t a, gfx_rect_t b)
{
    const int x0 = a.x < b.x ? a.x : b.x;
    const int y0 = a.y < b.y ? a.y : b.y;
    const int x1 = a.x + a.w > b.x + b.w ? a.x + a.w : b.x + b.w;
    const int y1 = a.y + a.h > b.y + b.h ? a.y + a.h : b.y + b.h;
    return gfx_rect_make(x0, y0, x1 - x0, y1 - y0);
}

/** @brief A rectangle's pixels.  @param r it @return w x h */
static long rect_px(gfx_rect_t r)
{
    return (long)r.w * (long)r.h;
}

/**
 * @brief Add a rectangle to the dirty ones.  It is joined with one whose
 *        joined rectangle holds no more pixels than the two apart, so a
 *        join never sends more; else it stands alone, overlap and all,
 *        each drawn whole.  With all NUI_DIRTY_MAX taken it joins the one
 *        whose join grows least.
 * @param out the rectangles
 * @param n   their count
 * @param r   the new one
 * @return the new count, at most NUI_DIRTY_MAX
 */
static unsigned add_dirty(gfx_rect_t *out, unsigned n, gfx_rect_t r)
{
    unsigned best = 0u;
    long grow = -1;
    for (unsigned i = 0u; i < n; ++i) {
        const gfx_rect_t u = rect_join(out[i], r);
        const long g = rect_px(u) - rect_px(out[i]) - rect_px(r);
        if (g <= 0 || (n >= NUI_DIRTY_MAX && (grow < 0 || g < grow))) {
            best = i;
            grow = g;
            if (g <= 0) {
                break;
            }
        }
    }
    if (grow < 0 && n < NUI_DIRTY_MAX) {
        out[n] = r;
        return n + 1u;
    }
    /* The join may now cover another cheaply: take it out and add the
     * join again. */
    const gfx_rect_t u = rect_join(out[best], r);
    out[best] = out[n - 1u];
    return add_dirty(out, n - 1u, u);
}

unsigned nui_dirty(const nui_page_t *was, uint16_t was_down,
                   const nui_page_t *now, uint16_t now_down,
                   gfx_rect_t out[NUI_DIRTY_MAX])
{
    if (was == NULL || now == NULL || was->geo != now->geo
        || was->n != now->n || was->inset != now->inset) {
        return NUI_DIRTY_FULL;
    }
    const nui_frame_t *f = nui_frame(now->geo);
    unsigned n = 0u;
    for (unsigned i = 0u; i < now->n; ++i) {
        const nui_item_t *a = &was->it[i];
        const nui_item_t *b = &now->it[i];
        if (a->kind != b->kind || memcmp(&a->r, &b->r, sizeof a->r) != 0) {
            return NUI_DIRTY_FULL;   /* an item moved: a new layout */
        }
        const bool pressed = b->act != 0u
                             && (b->act == was_down) != (b->act == now_down);
        if (same_item(a, b) && !pressed) {
            continue;
        }
        if (b->kind == NUI_K_RIM) {
            return NUI_DIRTY_FULL;   /* drawn along the whole outline */
        }
        gfx_rect_t r = gfx_rect_make(b->r.x - NUI_DIRTY_PAD,
                                     b->r.y - NUI_DIRTY_PAD,
                                     b->r.w + 2 * NUI_DIRTY_PAD,
                                     b->r.h + 2 * NUI_DIRTY_PAD);
        if (!gfx_rect_intersect(r, gfx_rect_make(0, 0, f->w, f->h), &r)) {
            continue;
        }
        n = add_dirty(out, n, r);
    }
    return n;
}

unsigned nui_dirty_tick(const nui_page_t *was, uint16_t was_down,
                        const nui_page_t *now, uint16_t now_down,
                        bool press_went, gfx_rect_t out[NUI_DIRTY_MAX],
                        uint8_t *part)
{
    uint8_t dummy = NUI_PART_ALL;
    uint8_t *pt = part != NULL ? part : &dummy;
    *pt = NUI_PART_ALL;
    const unsigned k = nui_dirty(was, was_down, now, now_down, out);
    if (k == 0u || k == NUI_DIRTY_FULL || was_down == now_down) {
        return k;
    }
    gfx_rect_t r[NUI_DIRTY_MAX];
    if (nui_dirty(was, was_down, now, was_down, r) == 0u) {
        return k;   /* the press alone */
    }
    if (press_went) {
        *pt = NUI_PART_CONTENT;
        return nui_dirty(was, was_down, now, was_down, out);
    }
    *pt = NUI_PART_PRESS;
    return nui_dirty(was, was_down, was, now_down, out);
}

void nui_draw_rect(const nui_page_t *p, gfx_canvas_t *c, uint16_t down,
                   gfx_rect_t r)
{
    if (p == NULL || c == NULL) {
        return;
    }
    const gfx_rect_t keep = c->clip;
    if (gfx_clip_intersect(c, r)) {
        nui_draw(p, c, down);
    }
    c->clip = keep;
}
