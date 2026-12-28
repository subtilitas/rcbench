/**
 * @file
 * @brief What the two Dial renderers share; see dial_lay.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "dial_lay.h"

#include <math.h>
#include <string.h>

#include "dk518_face.h"
#include "ui_theme.h"

/** @brief The constant pi. */
#define PI 3.14159265358979323846
/** @brief A list's rim ticks: the first one's side of the sweep and the
 *         sweep, degrees clockwise from 3 o'clock. @{ */
#define TICK_FROM  135.0
#define TICK_SWEEP 270.0 /**< the sweep */
/** @} */

const dial_glass_t dial_glass_240 = {
    .size = DIAL_FACE_SIZE,
    .r_text = DIAL_R_TEXT,
    .r_shape = DIAL_R_SHAPE,
    .by_ink = true,
    .tag_y = 42,
    .tag_h = 20,
    .tag_pad = 12,
    .tag_cut = 6,
    .tag_font = { &gfx_font_8x16, &gfx_font_6x12, NULL },
    .col = { 76, 164 },
    .row = { 100, 133, 166 },
    .cell_w = DIAL_CELL_W,
    .cell_h = DIAL_CELL_H,
    .cell_up = 21,
    .ring_r0 = DIAL_RING_R0,
    .ring_pitch = DIAL_RING_PITCH,
    .tick_r0 = 106,
    .tick_r1 = 116,
    .dash_r0 = 110,
    .dash_r1 = 116,
    .unit_gap = 6,
    .unit_font = { &gfx_font_12x24, &gfx_font_10x20, &gfx_font_10x20,
                   &gfx_font_8x16, &gfx_font_8x16, &gfx_font_8x16 },
    .mark_gap = 12,
    .mark_up = 20,
    .mark_arm = 8,
    .mark_w = 2,
    .mark_min = 10,
};

const dial_glass_t dial_glass_360 = {
    .size = DK518_SIZE,
    .r_text = DK518_R_TEXT,
    .r_shape = DK518_R_SHAPE,
    .by_ink = false,
    .tag_y = 63,
    .tag_h = 30,
    .tag_pad = 18,
    .tag_cut = 9,
    .tag_font = { &gfx_font_12x24, &gfx_font_10x20, &gfx_font_8x16 },
    .col = { 114, 246 },
    .row = { 150, 198, 246 },
    .cell_w = DK518_CELL_W,
    .cell_h = DK518_CELL_H,
    .cell_up = 34,
    .ring_r0 = DK518_RING_R0,
    .ring_pitch = DK518_RING_PITCH,
    .tick_r0 = 159,
    .tick_r1 = 174,
    .dash_r0 = 165,
    .dash_r1 = 174,
    .unit_gap = 9,
    .unit_font = { &gfx_font_16x28, &gfx_font_12x24, &gfx_font_12x24,
                   &gfx_font_10x20, &gfx_font_8x16, &gfx_font_8x16 },
    .mark_gap = 18,
    .mark_up = 30,
    .mark_arm = 12,
    .mark_w = 3,
    .mark_min = 15,
};

/** @brief The text faces by DIAL_FONT_*. */
static const gfx_font_t *const k_text[DIAL_FONT_BIG + 1u] = {
    &gfx_font_8x16, &gfx_font_10x20, &gfx_font_12x24, &gfx_font_16x28,
    &gfx_font_20x36,
};
/** @brief The numeral faces, largest first. */
static const gfx_font_t *const k_num[DIAL_NUM_FONTS] = {
    &gfx_font_num_32x44, &gfx_font_num_24x30, &gfx_font_16x28,
    &gfx_font_12x24, &gfx_font_10x20, &gfx_font_8x16,
};

/** @brief Every font a face draws with. */
static const dial_metric_t k_metric[] = {
    { &gfx_font_8x16, 8, 13, 14 },
    { &gfx_font_10x20, 9, 15, 18 },
    { &gfx_font_12x24, 11, 19, 22 },
    { &gfx_font_16x28, 15, 25, 26 },
    { &gfx_font_20x36, 17, 29, 30 },
    { &gfx_font_num_24x30, 15, 29, 32 },
    { &gfx_font_num_32x44, 21, 41, 44 },
    { &gfx_font_6x12, 6, 10, 12 },
};

const dial_metric_t *dial_metric(const gfx_font_t *f)
{
    for (size_t i = 0; i < sizeof k_metric / sizeof k_metric[0]; ++i) {
        if (k_metric[i].font == f) {
            return &k_metric[i];
        }
    }
    return &k_metric[0];
}

gfx_color_t dial_mix(uint8_t id, unsigned k)
{
    const uint32_t a = ui_theme_rgb24(UI_THEME_DARK, (ui_color_id_t)id);
    const uint32_t b = ui_theme_rgb24(UI_THEME_DARK, UI_C_BG);
    unsigned ch[3];
    if (k > 255u) {
        k = 255u;
    }
    for (int i = 0; i < 3; ++i) {
        const unsigned sh = (unsigned)(16 - 8 * i);
        const unsigned fa = (a >> sh) & 0xFFu;
        const unsigned fb = (b >> sh) & 0xFFu;
        ch[i] = (fb * (255u - k) + fa * k + 127u) / 255u;
    }
    return GFX_RGB(ch[0], ch[1], ch[2]);
}

/* ---------------------------------------------------------------- text */

/** @brief A glyph's coverage rows, as gfx_text() finds them.
 *  @param f the font @param cp the code point
 *  @return the rows, or NULL when the font holds neither it nor '?' */
static const uint8_t *glyph(const gfx_font_t *f, uint32_t cp)
{
    int idx = -1;
    for (int pass = 0; pass < 2 && idx < 0; ++pass) {
        const uint32_t want = pass == 0 ? cp : (uint32_t)'?';
        if (want >= f->first && want <= f->last) {
            idx = (int)(want - f->first);
        }
        for (unsigned k = 0; idx < 0 && k < f->extra_count; ++k) {
            if (f->extra[k] == want) {
                idx = (int)((unsigned)(f->last - f->first) + 1u + k);
            }
        }
    }
    if (idx < 0) {
        return NULL;
    }
    return f->glyphs + (size_t)idx * f->height * f->bytes_per_row;
}

/** @brief Whether a font holds every code point of a string.
 *  @param f the font @param s the text
 *  @return true when a font holds every code point of a string */
static bool holds(const gfx_font_t *f, const char *s)
{
    const char *p = s;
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

bool dial_ink(const gfx_font_t *font, const char *s, int x, int y,
              gfx_rect_t *out)
{
    int x0 = INT32_MAX;
    int y0 = INT32_MAX;
    int x1 = INT32_MIN;
    int y1 = INT32_MIN;
    const char *p = s;
    int cx = x;
    *out = gfx_rect_make(0, 0, 0, 0);
    if (font == NULL || s == NULL) {
        return false;
    }
    for (uint32_t cp = gfx_utf8_next(&p); cp != 0u;
         cp = gfx_utf8_next(&p), cx += font->width) {
        const uint8_t *rows = glyph(font, cp);
        if (rows == NULL) {
            continue;
        }
        for (int r = 0; r < font->height; ++r) {
            const uint8_t *line = rows + (size_t)r * font->bytes_per_row;
            for (int k = 0; k < font->width; ++k) {
                const bool on = font->bpp == 8
                    ? line[k] != 0u
                    : (line[k >> 3] & (0x80u >> (k & 7))) != 0u;
                if (on) {
                    x0 = cx + k < x0 ? cx + k : x0;
                    x1 = cx + k > x1 ? cx + k : x1;
                    y0 = y + r < y0 ? y + r : y0;
                    y1 = y + r > y1 ? y + r : y1;
                }
            }
        }
    }
    if (x1 < x0) {
        return false;
    }
    *out = gfx_rect_make(x0, y0, x1 - x0 + 1, y1 - y0 + 1);
    return true;
}

bool dial_lay_inside(const dial_glass_t *g, gfx_rect_t b, int r)
{
    if (b.w <= 0 || b.h <= 0) {
        return true;
    }
    const int xs[2] = { b.x, b.x + b.w - 1 };
    const int ys[2] = { b.y, b.y + b.h - 1 };
    for (int i = 0; i < 2; ++i) {
        for (int k = 0; k < 2; ++k) {
            /* A pixel's center against the display's middle, in half
             * pixels. */
            const long dx = 2L * xs[i] + 1 - g->size;
            const long dy = 2L * ys[k] + 1 - g->size;
            if (dx * dx + dy * dy > 4L * r * r) {
                return false;
            }
        }
    }
    return true;
}

/**
 * @brief Whether a placed line lies inside the glass's text radius: its
 *        ink, or its cells.
 * @param g the glass
 * @param l the line
 * @return true when it does; true for a line that shows nothing
 */
static bool line_inside(const dial_glass_t *g, const dial_line_t *l)
{
    gfx_rect_t b = gfx_rect_make(l->x, l->y,
                                 gfx_text_width(l->font, l->text, 1),
                                 l->font->height);
    if (g->by_ink) {
        (void)dial_ink(l->font, l->text, l->x, l->y, &b);
    }
    return dial_lay_inside(g, b, g->r_text);
}

bool dial_lay_line(const dial_glass_t *g, dial_line_t *l, int y)
{
    l->x = g->size / 2 - gfx_text_width(l->font, l->text, 1) / 2;
    l->y = y - dial_metric(l->font)->mid;
    return line_inside(g, l);
}

/**
 * @brief Wrap a text onto @p n lines in a font, each at its row of a block
 *        centered on @p y: each line takes the most whole words that fit.
 * @param g    the glass
 * @param out  the lines
 * @param f    the font
 * @param text the text
 * @param y    the block's middle row
 * @param n    the lines, 1 to 3
 * @return true when every word is on a line inside the text radius
 */
static bool wrap(const dial_glass_t *g, dial_laid_t *out, const gfx_font_t *f,
                 const char *text, int y, int n)
{
    const char *p = text;
    const int pitch = dial_metric(f)->pitch;
    out->n = 0;
    for (int i = 0; i < n; ++i) {
        dial_line_t *l = &out->line[i];
        const int ly = y + (2 * i - (n - 1)) * pitch / 2;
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
                if (!dial_lay_line(g, l, ly)) {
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
        (void)dial_lay_line(g, l, ly);
        p += take;
        out->n = i + 1;
    }
    while (*p == ' ') {
        ++p;
    }
    return *p == '\0';
}

/**
 * @brief Lay a whole text out: the largest font from @p top down, then the
 *        fewest lines, in which every line fits.
 * @param g    the glass
 * @param out  the lines
 * @param text the text
 * @param y    the middle row
 * @param top  the first font, DIAL_FONT_*
 * @param most the most lines
 * @return true when it fits
 */
static bool fit(const dial_glass_t *g, dial_laid_t *out, const char *text,
                int y, int top, int most)
{
    for (int f = top; f >= 0; --f) {
        if (!holds(k_text[f], text)) {
            continue;
        }
        for (int n = 1; n <= most; ++n) {
            if (wrap(g, out, k_text[f], text, y, n)) {
                return true;
            }
        }
    }
    return false;
}

bool dial_lay_text(const dial_glass_t *g, dial_laid_t *out, const char *text,
                   int y, int top, int lines)
{
    const int font = top > (int)DIAL_FONT_BIG ? (int)DIAL_FONT_BIG : top;
    const int most = lines < 1 ? 1 : lines > 3 ? 3 : lines;
    char t[DIAL_TXT];
    dk_text_copy(t, sizeof t, text);
    if (fit(g, out, t, y, font, most)) {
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
        if (fit(g, out, t, y, font, most)) {
            return false;
        }
    }
    out->n = 0;
    if (strpbrk(t, "0123456789") != NULL) {
        return false;
    }
    dial_line_t *l = &out->line[0];
    l->font = k_text[0];
    dk_text_copy(l->text, sizeof l->text, t);
    for (int cells = gfx_text_cells(t); cells > 0; --cells) {
        l->text[gfx_text_prefix(t, cells)] = '\0';
        if (dial_lay_line(g, l, y)) {
            out->n = 1;
            return false;
        }
    }
    return false;
}

bool dial_lay_number(const dial_glass_t *g, const dial_block_t *b, int y,
                     dial_line_t *n, dial_line_t *u)
{
    dk_text_copy(n->text, sizeof n->text, b->text);
    dk_text_copy(u->text, sizeof u->text, b->unit);
    for (size_t k = 0; k < DIAL_NUM_FONTS; ++k) {
        n->font = k_num[k];
        u->font = g->unit_font[k];
        if (!holds(n->font, n->text)) {
            continue;
        }
        const int wn = gfx_text_width(n->font, n->text, 1);
        const int wu = gfx_text_width(u->font, u->text, 1);
        n->x = g->size / 2 - (wn + (wu > 0 ? g->unit_gap + wu : 0)) / 2;
        n->y = y - dial_metric(n->font)->mid;
        u->x = n->x + wn + g->unit_gap;
        u->y = n->y + dial_metric(n->font)->base - dial_metric(u->font)->base;
        if (line_inside(g, n) && line_inside(g, u)) {
            return true;
        }
    }
    return false;
}

bool dial_lay_title(const dial_glass_t *g, const char *title, dial_line_t *l,
                    gfx_rect_t *tag)
{
    for (size_t f = 0; f < DIAL_TAG_FONTS && g->tag_font[f] != NULL; ++f) {
        l->font = g->tag_font[f];
        dk_text_copy(l->text, sizeof l->text, title);
        for (int cells = gfx_text_cells(title); cells > 0; --cells) {
            l->text[gfx_text_prefix(title, cells)] = '\0';
            const int w = cells * l->font->width + g->tag_pad;
            *tag = gfx_rect_make(g->size / 2 - w / 2, g->tag_y - g->tag_h / 2,
                                 w, g->tag_h);
            if (dial_lay_inside(g, *tag, g->r_shape)) {
                break;
            }
        }
        if (strcmp(l->text, title) == 0) {
            break;
        }
    }
    (void)dial_lay_line(g, l, g->tag_y + 1);
    return strcmp(l->text, title) == 0;
}

/* ------------------------------------------------------ places, shapes */

gfx_rect_t dial_lay_cell(const dial_glass_t *g, int i)
{
    if (i < 0 || i >= DIAL_CELLS) {
        return gfx_rect_make(0, 0, 0, 0);
    }
    return gfx_rect_make(g->col[i % 2] - g->cell_w / 2,
                         g->row[i / 2] - g->cell_up, g->cell_w, g->cell_h);
}

int dial_lay_ring(const dial_glass_t *g, int i)
{
    return g->ring_r0 - g->ring_pitch * i;
}

void dial_lay_marks(const dial_glass_t *g, gfx_canvas_t *c,
                    const dial_line_t *l, int y)
{
    const gfx_color_t a = dial_mix(UI_C_ACCENT, 255u);
    const int mid = g->size / 2;
    const int arm = g->mark_arm;
    const int w = g->mark_w;
    int half = gfx_text_width(l->font, l->text, 1) / 2 + g->mark_gap;
    while (half > g->mark_min
           && !dial_lay_inside(g, gfx_rect_make(mid - half, y - g->mark_up,
                                                2 * half, 2 * g->mark_up + 1),
                               g->r_shape)) {
        --half;
    }
    const int x0 = mid - half;
    const int x1 = mid + half;
    const int y0 = y - g->mark_up;
    const int y1 = y + g->mark_up + 1;
    gfx_fill_rect(c, x0, y0, arm, w, a);
    gfx_fill_rect(c, x0, y0, w, arm, a);
    gfx_fill_rect(c, x1 - arm, y0, arm, w, a);
    gfx_fill_rect(c, x1 - w, y0, w, arm, a);
    gfx_fill_rect(c, x0, y1 - w, arm, w, a);
    gfx_fill_rect(c, x0, y1 - arm, w, arm, a);
    gfx_fill_rect(c, x1 - arm, y1 - w, arm, w, a);
    gfx_fill_rect(c, x1 - w, y1 - arm, w, arm, a);
}

void dial_lay_tick(const dial_glass_t *g, gfx_canvas_t *c, int i, int n,
                   bool focus, bool erase)
{
    const double a = (TICK_FROM + TICK_SWEEP * ((double)i + 0.5) / (double)n)
                     * PI / 180.0;
    const double mid = g->size * 0.5;
    const double ax = mid + g->tick_r0 * cos(a);
    const double ay = mid + g->tick_r0 * sin(a);
    const double bx = mid + g->tick_r1 * cos(a);
    const double by = mid + g->tick_r1 * sin(a);
    const double half = (focus || erase) ? 1.5 : 1.0;
    const gfx_color_t bg = dial_mix(UI_C_BG, 255u);
    const gfx_color_t fg = erase ? bg
                                 : dial_mix(focus ? UI_C_ACCENT : UI_C_GRID,
                                            255u);
    const int x0 = (int)floor(fmin(ax, bx) - 2.0);
    const int x1 = (int)ceil(fmax(ax, bx) + 2.0);
    const int y0 = (int)floor(fmin(ay, by) - 2.0);
    const int y1 = (int)ceil(fmax(ay, by) + 2.0);
    const double ux = bx - ax;
    const double uy = by - ay;
    const double len2 = ux * ux + uy * uy;
    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            const double px = x + 0.5 - ax;
            const double py = y + 0.5 - ay;
            double t = (px * ux + py * uy) / len2;
            t = t < 0.0 ? 0.0 : t > 1.0 ? 1.0 : t;
            const double cov = half + 0.5 - hypot(px - t * ux, py - t * uy);
            if (cov <= 0.0) {
                continue;
            }
            const long k = lround((cov > 1.0 ? 1.0 : cov) * 255.0);
            if (k > 0) {
                gfx_pixel(c, x, y, gfx_lerp(bg, fg, (uint8_t)k));
            }
        }
    }
}

void dial_lay_dashes(const dial_glass_t *g, gfx_canvas_t *c)
{
    const gfx_color_t bg = dial_mix(UI_C_BG, 255u);
    const gfx_color_t fg = dial_mix(UI_C_DANGER, 255u);
    const double r0 = g->dash_r0;
    const double r1 = g->dash_r1;
    const double mid = g->size * 0.5;
    for (int y = 0; y < g->size; ++y) {
        for (int x = 0; x < g->size; ++x) {
            const double dx = x + 0.5 - mid;
            const double dy = y + 0.5 - mid;
            const double d2 = dx * dx + dy * dy;
            if (d2 < (r0 - 1.0) * (r0 - 1.0) || d2 > (r1 + 1.0) * (r1 + 1.0)) {
                continue;
            }
            const double d = hypot(dx, dy);
            const double across = fmin(fmax(fmin(d - r0, r1 - d) + 0.5, 0.0),
                                       1.0);
            /* Degrees clockwise from 3 o'clock: y runs down. */
            double a = atan2(dy, dx) * 180.0 / PI;
            a = a < 0.0 ? a + 360.0 : a;
            const double in = fmod(a, 15.0);
            const double along = fmin(fmax(fmin(in - 2.0, 10.0 - in) * PI
                                           / 180.0 * d + 0.5, 0.0), 1.0);
            const long k = lround(across * along * 255.0);
            if (k > 0) {
                gfx_pixel(c, x, y, gfx_lerp(bg, fg, (uint8_t)k));
            }
        }
    }
}
