/**
 * @file nui_frame.c
 * @brief The boards' frames, their safe shapes, the fonts and the page's
 *        items (nui.h).
 *
 * The safe shape is tested on pixel centres in doubled coordinates, so
 * every sum is an integer: a pixel (x, y) is inside the circle of the
 * round glass when (2x + 1 - w)^2 + (2y + 1 - h)^2 <= (2 radius)^2.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nui.h"

#include <string.h>

#include "ui_theme.h"

/**
 * @brief The frames.  The round 1.85: 360px over 47.0mm (7.66px/mm), the
 * smallest target 56px (7.3mm), the safe circle 6px (0.8mm) inside the
 * glass's edge.  The C6-1.47: 172px over 17.75mm (9.69px/mm), the smallest
 * target 70px (7.2mm), the outline's corner radius 56px, the safe outline
 * 3px inside it.  The panel's smallest target is 48px at 6.67px/mm, 7.2mm
 * (UI_TAP_MIN).
 */
static const nui_frame_t k_frames[NUI_GEO_N] = {
    [NUI_GEO_ROUND] = {
        .geo = NUI_GEO_ROUND, .w = 360, .h = 360, .px_per_mm10 = 77,
        .tap = 56, .drag = 10, .radius = 174, .inset = 0, .corner = 0,
        .tag_y = 22, .tag_w = 145, .tag_h = 56, .back_strip = true,
        .state_y = 80, .body_y = 100,
        .body_y2 = 274, .pitch = 59, .strip_y = 278, .gap = 5,
        .font = NUI_FONT_10,
    },
    [NUI_GEO_PORT] = {
        .geo = NUI_GEO_PORT, .w = 172, .h = 320, .px_per_mm10 = 97,
        .tap = 70, .drag = 12, .radius = 53, .inset = 3, .corner = 56,
        .tag_y = 10, .tag_w = 0, .tag_h = 20, .back_strip = true,
        .state_y = 32, .body_y = 52, .body_y2 = 222, .pitch = 74,
        .strip_y = 226, .gap = 4,
        .font = NUI_FONT_8,
    },
    [NUI_GEO_LAND] = {
        .geo = NUI_GEO_LAND, .w = 320, .h = 172, .px_per_mm10 = 97,
        .tap = 70, .drag = 12, .radius = 53, .inset = 3, .corner = 56,
        .tag_y = 6, .tag_w = 0, .tag_h = 18, .back_strip = true,
        .state_y = 6, .body_y = 26, .body_y2 = 95, .pitch = 74,
        .strip_y = 99, .gap = 4,
        .font = NUI_FONT_8,
    },
};

void nui_turn_point(uint8_t turn, int w, int h, int px, int py, int *x,
                    int *y)
{
    int tx = px;
    int ty = py;
    if (turn == NUI_TURN_LEFT) {
        tx = py;
        ty = w - 1 - px;
    } else if (turn == NUI_TURN_RIGHT) {
        tx = h - 1 - py;
        ty = px;
    } else if (turn == NUI_TURN_BOTTOM) {
        tx = w - 1 - px;
        ty = h - 1 - py;
    }
    if (x != NULL) {
        *x = tx;
    }
    if (y != NULL) {
        *y = ty;
    }
}

const nui_frame_t *nui_frame(uint8_t geo)
{
    return &k_frames[geo < NUI_GEO_N ? geo : NUI_GEO_ROUND];
}

/**
 * @brief The integer square root, rounded down.
 * @param v the value
 * @return floor(sqrt(v))
 */
static int32_t isqrt(int32_t v)
{
    if (v <= 0) {
        return 0;
    }
    int32_t r = 0;
    int32_t bit = 1 << 30;
    while (bit > v) {
        bit >>= 2;
    }
    while (bit != 0) {
        if (v >= r + bit) {
            v -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return r;
}

/**
 * @brief The columns of one row inside the safe shape, doubled.
 * @param f  the frame
 * @param y  the row
 * @param lo receives the smallest doubled centre inside
 * @param hi receives the largest doubled centre inside
 * @return false when the row has none
 */
static bool row_bounds(const nui_frame_t *f, int y, int32_t *lo, int32_t *hi)
{
    const int32_t Y = 2 * y + 1;
    if (f->corner == 0) {
        const int32_t dy = Y - f->h;
        const int32_t r2 = 2 * f->radius;
        if (dy * dy > r2 * r2) {
            return false;
        }
        const int32_t hx = isqrt(r2 * r2 - dy * dy);
        *lo = f->w - hx;
        *hi = f->w + hx;
        return true;
    }
    const int32_t c2 = 2 * f->corner;
    const int32_t r2 = 2 * f->radius;
    if (Y < 2 * f->inset || Y > 2 * (f->h - f->inset)) {
        return false;
    }
    int32_t dy = 0;
    if (Y < c2) {
        dy = c2 - Y;
    } else if (Y > 2 * f->h - c2) {
        dy = Y - (2 * f->h - c2);
    }
    if (dy > r2) {
        return false;
    }
    const int32_t hx = isqrt(r2 * r2 - dy * dy);
    *lo = c2 - hx;
    *hi = 2 * f->w - c2 + hx;
    return true;
}

bool nui_span(const nui_frame_t *f, int y0, int y1, int *x0, int *x1)
{
    int32_t lo0;
    int32_t hi0;
    int32_t lo1;
    int32_t hi1;
    if (f == NULL || y1 <= y0 || !row_bounds(f, y0, &lo0, &hi0)
        || !row_bounds(f, y1 - 1, &lo1, &hi1)) {
        return false;
    }
    const int32_t lo = lo0 > lo1 ? lo0 : lo1;
    const int32_t hi = hi0 < hi1 ? hi0 : hi1;
    /* 2x + 1 >= lo and 2x + 1 <= hi. */
    const int32_t a = lo / 2;   /* ceil((lo - 1) / 2) for lo >= 0 */
    const int32_t b = (hi - 1) / 2;
    if (b < a) {
        return false;
    }
    *x0 = (int)a;
    *x1 = (int)b + 1;
    return true;
}

bool nui_inside(const nui_frame_t *f, gfx_rect_t r)
{
    if (r.w <= 0 || r.h <= 0) {
        return true;
    }
    int x0 = 0;
    int x1 = 0;
    return nui_span(f, r.y, r.y + r.h, &x0, &x1) && r.x >= x0
           && r.x + r.w <= x1;
}

const gfx_font_t *nui_font(uint8_t id)
{
    switch (id) {
    case NUI_FONT_6:   return &gfx_font_6x12;
    case NUI_FONT_10:  return &gfx_font_10x20;
    case NUI_FONT_12:  return &gfx_font_12x24;
    case NUI_FONT_16:  return &gfx_font_16x28;
    case NUI_FONT_20:  return &gfx_font_20x36;
    case NUI_FONT_N24: return &gfx_font_num_24x30;
    case NUI_FONT_N32: return &gfx_font_num_32x44;
    default:           return &gfx_font_8x16;
    }
}

/**
 * @brief Whether the numeral fonts hold every character of a text.
 * @param s the text
 * @return true when they do
 */
static bool numerals(const char *s)
{
    for (; *s != '\0'; ++s) {
        if ((unsigned char)*s < 0x20u || (unsigned char)*s > 0x3Au) {
            return false;
        }
    }
    return true;
}

uint8_t nui_fit(const char *s, int w, int h, uint8_t max)
{
    static const uint8_t k_text_order[] = {
        NUI_FONT_20, NUI_FONT_16, NUI_FONT_12, NUI_FONT_10, NUI_FONT_8,
        NUI_FONT_6,
    };
    const char *t = s != NULL ? s : "";
    if (max == NUI_FONT_N32 || max == NUI_FONT_N24) {
        if (numerals(t)) {
            for (uint8_t f = max; f >= NUI_FONT_N24; --f) {
                const gfx_font_t *g = nui_font(f);
                if (gfx_text_width(g, t, 1) <= w
                    && gfx_text_height(g, 1) <= h) {
                    return f;
                }
            }
        }
        max = max == NUI_FONT_N32 ? NUI_FONT_16 : NUI_FONT_12;
    }
    for (size_t i = 0u; i < sizeof k_text_order; ++i) {
        const uint8_t f = k_text_order[i];
        if (f > max) {
            continue;
        }
        const gfx_font_t *g = nui_font(f);
        if (gfx_text_width(g, t, 1) <= w && gfx_text_height(g, 1) <= h) {
            return f;
        }
    }
    return NUI_FONT_6;
}

void nui_page_init(nui_page_t *p, uint8_t geo)
{
    if (p == NULL) {
        return;
    }
    memset(p, 0, sizeof *p);
    p->geo = geo < NUI_GEO_N ? geo : NUI_GEO_ROUND;
}

nui_item_t *nui_add(nui_page_t *p, uint8_t kind, gfx_rect_t r, uint16_t act)
{
    nui_item_t *it = &p->spare;
    if (p->n < NUI_ITEMS) {
        it = &p->it[p->n++];
    } else {
        p->full = true;
    }
    memset(it, 0, sizeof *it);
    it->r = r;
    it->act = act;
    it->kind = kind;
    it->ink = UI_C_TEXT;
    it->fill = UI_C_PANEL;
    it->font = NUI_FONT_8;
    it->sfont = NUI_FONT_6;
    return it;
}

nui_item_t *nui_line(nui_page_t *p, int y, int h, const char *s, uint8_t font,
                     uint8_t ink)
{
    const nui_frame_t *f = nui_frame(p->geo);
    int x0 = 0;
    int x1 = 0;
    if (!nui_span(f, y, y + h, &x0, &x1)) {
        x0 = x1 = f->w / 2;
    }
    /* A line keeps 4px off the outline. */
    x0 += 4 + p->inset;
    x1 -= 4 + p->inset;
    nui_item_t *it = nui_add(p, NUI_K_TEXT,
                             gfx_rect_make(x0, y, x1 - x0, h), 0u);
    nui_copy(it->text, sizeof it->text, s);
    it->font = font;
    it->ink = ink;
    return it;
}

uint16_t nui_hit(const nui_page_t *p, int x, int y, bool *off)
{
    if (off != NULL) {
        *off = false;
    }
    if (p == NULL) {
        return 0u;
    }
    for (int i = (int)p->n - 1; i >= 0; --i) {
        const nui_item_t *it = &p->it[i];
        if (it->act != 0u && gfx_rect_contains(it->r, x, y)) {
            if (off != NULL) {
                *off = (it->flags & NUI_F_OFF) != 0u;
            }
            return it->act;
        }
    }
    return 0u;
}

const nui_item_t *nui_find(const nui_page_t *p, uint16_t act)
{
    if (p == NULL || act == 0u) {
        return NULL;
    }
    for (int i = (int)p->n - 1; i >= 0; --i) {
        if (p->it[i].act == act) {
            return &p->it[i];
        }
    }
    return NULL;
}

/** @brief One colour of the display node's palette. */
typedef struct {
    uint8_t id;   /**< ui_color_id_t */
    uint8_t r;    /**< red */
    uint8_t g;    /**< green */
    uint8_t b;    /**< blue */
} node_rgb_t;

/**
 * @brief The display node's palette (node_ui.h): the ids the nodes' screens
 *        use, as red, green and blue.  An id without an entry keeps the
 *        panel's dark colour.
 */
static const node_rgb_t k_node_palette[] = {
    { UI_C_BG,            0,   0,   0 },   /* the screen */
    { UI_C_PANEL,        28,  28,  28 },   /* a band, a row, a card */
    { UI_C_PANEL_HI,     48,  48,  48 },   /* a key's face */
    { UI_C_PANEL_SUNK,   16,  16,  16 },   /* a field, a bar's ground, a button off */
    { UI_C_EDGE,         70,  70,  70 },   /* a line */
    { UI_C_EDGE_HI,      40,  90, 140 },   /* the choice in force, the primary button */
    { UI_C_TEXT,        255, 255, 255 },   /* text */
    { UI_C_TEXT_DIM,    140, 140, 140 },   /* second lines, values */
    { UI_C_TEXT_FAINT,  100, 100, 100 },   /* hints, a button off */
    { UI_C_TEXT_ON_LIGHT, 0,   0,   0 },   /* text on a light face */
    { UI_C_ACCENT,      120, 200, 255 },   /* the name, the title */
    { UI_C_OK,          140, 235, 140 },   /* good, watts */
    { UI_C_WARN,        255, 170,   0 },   /* a refusal, the splash's bar */
    { UI_C_DANGER,      255,  90,  70 },   /* a fault, the highest */
    { UI_C_VOLT,        120, 200, 255 },   /* volts */
    { UI_C_CURR,        255, 210,  90 },   /* amperes */
    { UI_C_POWER,       140, 235, 140 },   /* watts */
};

gfx_color_t nui_color(uint8_t id)
{
    for (size_t i = 0u; i < sizeof k_node_palette / sizeof k_node_palette[0]; ++i) {
        if (k_node_palette[i].id == id) {
            return GFX_RGB(k_node_palette[i].r, k_node_palette[i].g,
                           k_node_palette[i].b);
        }
    }
    const uint32_t c = ui_theme_rgb24(UI_THEME_DARK, (ui_color_id_t)id);
    return GFX_RGB((c >> 16) & 0xFFu, (c >> 8) & 0xFFu, c & 0xFFu);
}
