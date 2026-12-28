/**
 * @file
 * @brief The label's 1-bit canvas (label_bitmap.h): the roll's size in dots,
 *        the mapping of reading coordinates to the printer's head lines
 *        and dots (label_geom_t), filled rectangles and text in the
 *        panel's faces.
 *
 * SPDX-License-Identifier: MIT
 */

#include "label_bitmap.h"
#include "label_bitmap_test.h"

#include <string.h>

/** @brief Coverage from which an 8-bit glyph pixel is black. */
#define LABEL_INK 128u

const label_geom_t label_geom_t50m = {
    .head_dots = LABEL_HEAD_DOTS, .line_bytes = LABEL_COL_BYTES,
    .msb = false, .black0 = false, .reverse = false,
    .feed = LABEL_EDGE_TOP, .dot0 = LABEL_EDGE_RIGHT,
    .center = true, .align = 0u,
    .mlead = LABEL_MARGIN, .mtrail = LABEL_MARGIN,
    .w_min = LABEL_W_MIN_MM, .w_max = LABEL_W_MAX_MM,
    .h_min = LABEL_H_MIN_MM, .h_max = LABEL_H_MAX_MM,
};

/**
 * @brief The geometry a bitmap or a caller names.
 * @param g  the geometry, NULL the T50M Pro's
 * @return @p g, or the T50M's for NULL
 */
static const label_geom_t *geom_of(const label_geom_t *g)
{
    return g != NULL ? g : &label_geom_t50m;
}

/**
 * @brief Whether head lines run along the top or the bottom edge: the
 *        label's width as read lies across the head.
 * @param g  the geometry
 * @return true for a feed of top or bottom
 */
static bool feed_vertical(const label_geom_t *g)
{
    return g->feed == LABEL_EDGE_TOP || g->feed == LABEL_EDGE_BOTTOM;
}

label_err_t label_roll_check_geom(const label_geom_t *g,
                                  const label_roll_t *roll, uint16_t *w,
                                  uint16_t *cols, uint16_t *lines)
{
    g = geom_of(g);
    if (roll == NULL || roll->w_mm == 0u || roll->h_mm == 0u) {
        return LABEL_NO_LABEL;
    }
    const unsigned across = (unsigned)roll->w_mm * LABEL_DOTS_MM;
    const unsigned at = g->center ? 0u : g->align;
    if (roll->w_mm > g->w_max || roll->h_mm > g->h_max
        || at + across > g->head_dots) {
        return LABEL_TOO_LARGE;
    }
    const unsigned margins = (unsigned)g->mlead + g->mtrail;
    const unsigned along = (unsigned)roll->h_mm * LABEL_DOTS_MM;
    if (roll->w_mm < g->w_min || roll->h_mm < g->h_min
        || across < LABEL_W_MIN_DOTS || roll->h_mm < LABEL_H_MIN_MM
        || along <= margins) {
        return LABEL_TOO_SMALL;
    }
    const uint16_t n = (uint16_t)(along - margins);
    const bool v = feed_vertical(g);
    if (w != NULL) {
        *w = v ? (uint16_t)across : n;
    }
    if (cols != NULL) {
        *cols = v ? n : (uint16_t)across;
    }
    if (lines != NULL) {
        *lines = n;
    }
    return LABEL_OK;
}

label_err_t label_roll_check(const label_roll_t *roll, uint16_t *w,
                             uint16_t *cols)
{
    return label_roll_check_geom(NULL, roll, w, cols, NULL);
}

size_t label_bmp_bytes_geom(const label_geom_t *g, const label_roll_t *roll)
{
    uint16_t lines = 0u;
    if (label_roll_check_geom(g, roll, NULL, NULL, &lines) != LABEL_OK) {
        return 0u;
    }
    return (size_t)lines * geom_of(g)->line_bytes;
}

size_t label_bmp_bytes(const label_roll_t *roll)
{
    return label_bmp_bytes_geom(NULL, roll);
}

label_err_t label_bmp_init(label_bmp_t *b, const label_roll_t *roll)
{
    return label_bmp_init_geom(b, NULL, roll);
}

label_err_t label_bmp_init_geom(label_bmp_t *b, const label_geom_t *geom,
                                const label_roll_t *roll)
{
    b->geom = geom;
    const label_geom_t *g = geom_of(geom);
    uint16_t w = 0u;
    uint16_t cols = 0u;
    uint16_t lines = 0u;
    const label_err_t err = label_roll_check_geom(g, roll, &w, &cols, &lines);
    if (err != LABEL_OK) {
        return err;
    }
    const size_t need = (size_t)lines * g->line_bytes;
    if (b->bits == NULL || b->cap < need) {
        return LABEL_MEMORY;
    }
    const unsigned across = (unsigned)roll->w_mm * LABEL_DOTS_MM;
    b->cols  = cols;
    b->w     = w;
    b->lines = lines;
    b->off   = (uint16_t)(g->center ? (g->head_dots - across) / 2u
                                    : g->align);
    memset(b->bits, g->black0 ? 0xFF : 0x00, need);
    return LABEL_OK;
}

/**
 * @brief Steps from an edge of the label to reading (x, y).
 * @param b     the bitmap
 * @param edge  label_edge_t
 * @param x     from the left edge
 * @param y     from the top edge
 * @return dots from that edge
 */
static unsigned from_edge(const label_bmp_t *b, uint8_t edge, int x, int y)
{
    switch (edge) {
    case LABEL_EDGE_TOP:    return (unsigned)y;
    case LABEL_EDGE_BOTTOM: return (unsigned)(b->cols - 1u) - (unsigned)y;
    case LABEL_EDGE_LEFT:   return (unsigned)x;
    default:                return (unsigned)(b->w - 1u) - (unsigned)x;
    }
}

/**
 * @brief The byte and bit of reading (x, y), false outside the label.
 *
 * The head line is the dots from the feed edge, the head dot the label's
 * place on the head plus the dots from the dot0 edge; the dot's byte and
 * bit follow the line's packing.
 *
 * @param b    the bitmap
 * @param x    from the left edge
 * @param y    from the top edge
 * @param at   out: the byte's index
 * @param bit  out: the bit's mask
 * @return whether the dot is on the label
 */
static bool dot_of(const label_bmp_t *b, int x, int y, size_t *at,
                   uint8_t *bit)
{
    if (x < 0 || y < 0 || x >= (int)b->w || y >= (int)b->cols) {
        return false;
    }
    const label_geom_t *g = geom_of(b->geom);
    const unsigned line = from_edge(b, g->feed, x, y);
    const unsigned dot  = (unsigned)b->off + from_edge(b, g->dot0, x, y);
    unsigned byte = dot / 8u;
    if (g->reverse) {
        byte = (unsigned)g->line_bytes - 1u - byte;
    }
    *at  = (size_t)line * g->line_bytes + byte;
    *bit = (uint8_t)(1u << (g->msb ? 7u - dot % 8u : dot % 8u));
    return true;
}

/**
 * @brief Whether a geometry writes black as a 0 bit.
 * @param b  the bitmap
 * @return black0 of its geometry
 */
static bool black_is_0(const label_bmp_t *b)
{
    return geom_of(b->geom)->black0;
}

void label_px(label_bmp_t *b, int x, int y)
{
    size_t  at  = 0u;
    uint8_t bit = 0u;
    if (dot_of(b, x, y, &at, &bit)) {
        if (black_is_0(b)) {
            b->bits[at] &= (uint8_t)~bit;
        } else {
            b->bits[at] |= bit;
        }
    }
}

bool label_px_at(const label_bmp_t *b, int x, int y)
{
    size_t  at  = 0u;
    uint8_t bit = 0u;
    return dot_of(b, x, y, &at, &bit)
           && ((b->bits[at] & bit) != 0u) != black_is_0(b);
}

void label_fill(label_bmp_t *b, int x, int y, int w, int h)
{
    const int x0 = x < 0 ? 0 : x;
    const int y0 = y < 0 ? 0 : y;
    const int x1 = (x + w > (int)b->w) ? (int)b->w : x + w;
    const int y1 = (y + h > (int)b->cols) ? (int)b->cols : y + h;
    for (int yy = y0; yy < y1; yy++) {
        for (int xx = x0; xx < x1; xx++) {
            label_px(b, xx, yy);
        }
    }
}

/**
 * @brief The glyph rows of code point @p cp, '?' where the face has none.
 * @param font  the face
 * @param cp    the code point
 * @return the glyph's first row, or NULL when the face has no '?' either
 *         or no glyph table
 */
static const uint8_t *glyph_of(const gfx_font_t *font, uint32_t cp)
{
    if (font->glyphs == NULL) {
        return NULL;
    }
    for (int pass = 0; pass < 2; pass++) {
        if (cp >= font->first && cp <= font->last) {
            const size_t idx = cp - font->first;
            return font->glyphs + idx * font->height * font->bytes_per_row;
        }
        for (unsigned i = 0u; i < font->extra_count; i++) {
            if (font->extra[i] == cp) {
                const size_t idx = (size_t)(font->last - font->first) + 1u + i;
                return font->glyphs + idx * font->height * font->bytes_per_row;
            }
        }
        cp = (uint32_t)'?';
    }
    return NULL;
}

/**
 * @brief Whether pixel @p col of a glyph row is ink.
 * @param font  the face
 * @param line  the glyph row
 * @param col   the pixel, 0 left
 * @return true for a set bit or a coverage of 128 and above
 */
static bool ink_at(const gfx_font_t *font, const uint8_t *line, int col)
{
    if (font->bpp == 8u) {
        return line[col] >= LABEL_INK;
    }
    return (line[col / 8] & (0x80u >> (col % 8))) != 0u;
}

/**
 * @brief Whether a glyph has a dot of ink.
 * @param font  the face
 * @param rows  the glyph's first row
 * @return true when a pixel is ink
 */
static bool glyph_inked(const gfx_font_t *font, const uint8_t *rows)
{
    for (int r = 0; r < (int)font->height; r++) {
        const uint8_t *line = rows + (size_t)r * font->bytes_per_row;
        for (int c = 0; c < (int)font->width; c++) {
            if (ink_at(font, line, c)) {
                return true;
            }
        }
    }
    return false;
}

bool label_face_draws(const gfx_font_t *font, const char *s)
{
    for (uint32_t cp = gfx_utf8_next(&s); cp != 0u; cp = gfx_utf8_next(&s)) {
        if (cp == (uint32_t)' ') {
            continue;
        }
        const uint8_t *rows = glyph_of(font, cp);
        if (rows == NULL || !glyph_inked(font, rows)) {
            return false;
        }
    }
    return true;
}

int label_text(label_bmp_t *b, int x, int y, const gfx_font_t *font,
               const char *s, int x_end)
{
    int cells = 0;
    int cx = x;
    for (uint32_t cp = gfx_utf8_next(&s); cp != 0u; cp = gfx_utf8_next(&s)) {
        if (cx + (int)font->width > x_end) {
            break;
        }
        const uint8_t *rows = glyph_of(font, cp);
        for (int r = 0; rows != NULL && r < (int)font->height; r++) {
            const uint8_t *line = rows + (size_t)r * font->bytes_per_row;
            for (int c = 0; c < (int)font->width; c++) {
                if (ink_at(font, line, c)) {
                    label_px(b, cx + c, y + r);
                }
            }
        }
        cx += font->width;
        cells++;
    }
    return cells;
}
