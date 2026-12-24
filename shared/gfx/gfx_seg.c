/**
 * @file
 * @brief Seven-segment numerals, drawn rather than stored.
 *
 * A bitmap face cannot show the segments that are off, and a segment display
 * has all seven in the glass whether they are lit or not; the faint ghost of
 * an 8 behind every digit is what makes it read as an instrument.  The digits
 * are rasterised from their segment masks, so one routine serves every size
 * the bench asks for instead of a table per size.
 *
 * SPDX-License-Identifier: MIT
 */

#include "gfx.h"

#include <math.h>

/* a=1 b=2 c=4 d=8 e=16 f=32 g=64, in the conventional order:
 *
 *      aaaa
 *     f    b
 *      gggg
 *     e    c
 *      dddd
 */
#define SEG_A 0x01u     /**< the top bar */
#define SEG_B 0x02u     /**< the upper right bar */
#define SEG_C 0x04u     /**< the lower right bar */
#define SEG_D 0x08u     /**< the bottom bar */
#define SEG_E 0x10u     /**< the lower left bar */
#define SEG_F 0x20u     /**< the upper left bar */
#define SEG_G 0x40u     /**< the middle bar */
#define SEG_ALL 0x7Fu   /**< all seven: an 8 */

/**
 * @brief The bars @p ch lights: a digit or '-'; 0 for anything else.
 * @param ch the character
 * @return the bars, SEG_A to SEG_G
 */
static uint8_t mask_for(char ch)
{
    switch (ch) {
    case '0': return SEG_A|SEG_B|SEG_C|SEG_D|SEG_E|SEG_F;
    case '1': return SEG_B|SEG_C;
    case '2': return SEG_A|SEG_B|SEG_G|SEG_E|SEG_D;
    case '3': return SEG_A|SEG_B|SEG_G|SEG_C|SEG_D;
    case '4': return SEG_F|SEG_G|SEG_B|SEG_C;
    case '5': return SEG_A|SEG_F|SEG_G|SEG_C|SEG_D;
    case '6': return SEG_A|SEG_F|SEG_G|SEG_E|SEG_C|SEG_D;
    case '7': return SEG_A|SEG_B|SEG_C;
    case '8': return SEG_ALL;
    case '9': return SEG_A|SEG_B|SEG_C|SEG_D|SEG_F|SEG_G;
    case '-': return SEG_G;
    default:  return 0u;
    }
}

/**
 * @brief One antialiased scanline from @p x0 to @p x1 on row @p y.
 *
 * The interior goes through gfx_hline unchanged (whole pixels, nothing to
 * blend) and only the two ends, where a fractional edge lands, read the
 * destination back.  A segment costs one hline plus two blends per row.
 *
 * @param c the canvas
 * @param x0 the left edge, px
 * @param x1 the right edge, px; not right of x0 draws nothing
 * @param y the row
 * @param col the color
 */
static void span_aa(gfx_canvas_t *c, float x0, float x1, int y,
                    gfx_color_t col)
{
    if (x1 - x0 <= 0.0f) {
        return;
    }
    const int il = (int)ceilf(x0);    /* first wholly covered pixel      */
    const int ir = (int)floorf(x1);   /* one past the last wholly covered */

    if ((float)il > x0 && il - 1 >= 0) {
        const float cov = (float)il - x0;
        gfx_pixel(c, il - 1, y,
                  gfx_lerp(gfx_pixel_get(c, il - 1, y), col,
                           (uint8_t)(cov * 255.0f)));
    }
    if (ir > il) {
        gfx_hline(c, il, y, ir - il, col);
    }
    if (x1 > (float)ir) {
        const float cov = x1 - (float)ir;
        gfx_pixel(c, ir, y,
                  gfx_lerp(gfx_pixel_get(c, ir, y), col,
                           (uint8_t)(cov * 255.0f)));
    }
}

/**
 * @brief The lean @p y_from_foot px above the foot, as a fraction of a
 *         pixel rather than a whole one -- an integer slant is a staircase
 *         down the side of every digit, which is exactly the artefact the
 *         tapers below are being smoothed to avoid.
 * @param st the style
 * @param y_from_foot px above the foot
 * @return px to the right; 0 for a style without a digit height
 */
static float slant_at(const gfx_seg_style_t *st, float y_from_foot)
{
    return (st->digit_h > 0)
               ? (float)st->slant * y_from_foot / (float)st->digit_h : 0.0f;
}

/**
 * @brief A horizontal bar from @p x, @p w long, @p t thick, from row @p y.
 *
 * Both bar shapes are hexagons: square ends would butt into each other at the
 * corners and read as a rectangle with a notch.  The taper is half the
 * thickness at each end, so two bars meeting at a corner leave a clean
 * diagonal gap.
 *
 * The tapers are 45 degrees and cross the pixel grid diagonally, so their
 * edges are carried in floating point and blended per row; integer steps
 * staircase.
 *
 * @param c the canvas
 * @param x the bar's left tip, px, before the slant
 * @param y its top row
 * @param w its length, px
 * @param t its thickness, px
 * @param st the style, for the slant
 * @param foot the row the slant is measured from
 * @param col the color
 */
static void bar_h(gfx_canvas_t *c, float x, int y, float w, int t,
                  const gfx_seg_style_t *st, int foot, gfx_color_t col)
{
    const float half = (float)t / 2.0f;
    for (int i = 0; i < t; ++i) {
        const int   yy = y + i;
        const float dy = fabsf(((float)i + 0.5f) - half);
        const float sx = slant_at(st, (float)(foot - yy));
        span_aa(c, x + dy + sx, x + w - dy + sx, yy, col);
    }
}

/**
 * @brief A vertical bar at @p x, @p h tall, @p t thick, from row @p y;
 *         the same hexagon as bar_h() stood on its end.
 * @param c the canvas
 * @param x the bar's left edge, px, before the slant
 * @param y its top row
 * @param h its height, px
 * @param t its thickness, px
 * @param st the style, for the slant
 * @param foot the row the slant is measured from
 * @param col the color
 */
static void bar_v(gfx_canvas_t *c, float x, int y, int h, int t,
                  const gfx_seg_style_t *st, int foot, gfx_color_t col)
{
    const float half = (float)t / 2.0f;
    for (int j = 0; j < h; ++j) {
        const int   yy = y + j;
        const float d  = fminf((float)j + 0.5f, (float)h - ((float)j + 0.5f));
        const float ins = (half > d) ? half - d : 0.0f;
        const float sx = slant_at(st, (float)(foot - yy));
        span_aa(c, x + ins + sx, x + (float)t - ins + sx, yy, col);
    }
}

/**
 * @brief Whether a digit's cell at (@p x, @p y) reaches the clip of @p c:
 *        the cell, its slant either way and the pixel a blended edge
 *        spills into.  A cell wholly outside draws nothing, so its bars are
 *        not walked.
 * @param c the canvas
 * @param x the cell's left edge, px
 * @param y its top, px
 * @param st the style
 * @return true when some of the cell is inside the clip
 */
static bool digit_meets_clip(const gfx_canvas_t *c, int x, int y,
                             const gfx_seg_style_t *st)
{
    const int lean = (st->slant < 0) ? -st->slant : st->slant;
    const gfx_rect_t k = c->clip;
    return x - lean - 1 < k.x + k.w && x + st->digit_w + lean + 1 > k.x
           && y < k.y + k.h && y + st->digit_h > k.y;
}

/**
 * @brief The bars @p segs of a digit's cell at (@p x, @p y) in @p col;
 *         nothing when the cell lies outside the clip.
 * @param c the canvas
 * @param x the cell's left edge, px
 * @param y its top, px
 * @param st the style
 * @param segs SEG_ bits
 * @param col the color
 */
static void digit(gfx_canvas_t *c, int x, int y, const gfx_seg_style_t *st,
                  uint8_t segs, gfx_color_t col)
{
    if (!digit_meets_clip(c, x, y, st)) {
        return;
    }
    const int w = st->digit_w, h = st->digit_h, t = st->thickness;
    const int mid = (h - t) / 2;          /* the middle bar's top edge   */
    /*
     * The verticals overlap the horizontals by one row at each end.  Butted
     * exactly, the tapers leave a notch at every corner; overlapped, the two
     * hexagons meet and the corner closes.
     */
    const int vh  = mid - t + 2;
    const int   by = y + h;               /* the slant is measured from the foot */
    /* The bar between the two verticals, which is what a horizontal spans. */
    const float hw = (float)(w - 2 * t);
    const float fx = (float)x;

    if (segs & SEG_A) { bar_h(c, fx + (float)t, y, hw, t, st, by, col); }
    if (segs & SEG_G) { bar_h(c, fx + (float)t, y + mid, hw, t, st, by, col); }
    if (segs & SEG_D) { bar_h(c, fx + (float)t, y + h - t, hw, t, st, by, col); }
    if (segs & SEG_F) { bar_v(c, fx, y + t - 1, vh, t, st, by, col); }
    if (segs & SEG_B) { bar_v(c, fx + (float)(w - t), y + t - 1, vh, t, st, by, col); }
    if (segs & SEG_E) { bar_v(c, fx, y + mid + t - 1, vh, t, st, by, col); }
    if (segs & SEG_C) { bar_v(c, fx + (float)(w - t), y + mid + t - 1, vh, t, st, by, col); }
}

/**
 * @brief The cell of a dot or a colon, px.  They are not segments, so
 *         they get their own cells and their own narrower advance -- a full
 *         digit cell of whitespace around a decimal point is what makes
 *         rendered numbers look spaced by accident.
 * @param st the style
 * @return px: one and a half times the thickness
 */
static int punct_w(const gfx_seg_style_t *st)
{
    return st->thickness + st->thickness / 2;
}

int gfx_seg_width(const char *s, const gfx_seg_style_t *st)
{
    if (s == NULL || st == NULL) {
        return 0;
    }
    int w = 0;
    for (const char *p = s; *p != '\0'; ++p) {
        w += ((*p == '.' || *p == ':') ? punct_w(st) : st->digit_w) + st->gap;
    }
    return (w > 0) ? w - st->gap : 0;
}

int gfx_seg_text(gfx_canvas_t *c, int x, int y, const char *s,
                 const gfx_seg_style_t *st, gfx_color_t on, gfx_color_t off)
{
    if (c == NULL || s == NULL || st == NULL
        || st->digit_w <= 0 || st->digit_h <= 0 || st->thickness <= 0) {
        return 0;
    }
    const int start = x;
    const int t = st->thickness;

    for (const char *p = s; *p != '\0'; ++p) {
        if (*p == '.' || *p == ':') {
            gfx_fill_rect(c, x, y + st->digit_h - t, t, t, on);
            if (*p == ':') {
                const int cy = y + (st->digit_h - t) / 3;
                gfx_fill_rect(c, x + (int)(slant_at(st, (float)(y + st->digit_h - cy)) + 0.5f),
                              cy, t, t, on);
            }
            x += punct_w(st) + st->gap;
            continue;
        }
        const uint8_t segs = mask_for(*p);
        if (segs != 0u) {
            /* Every segment first at the unlit level, then the lit ones over
             * them, so a lit segment never has to know what it covers.
             *
             * A character that lights nothing gets no ghost either: a leading
             * '+' would render as a ghosted 8 that reads as a stray digit,
             * and the cell holds the sign's place so the number does not
             * shift when it turns negative. */
            if (st->ghost) {
                digit(c, x, y, st, SEG_ALL, off);
            }
            digit(c, x, y, st, segs, on);
        }
        x += st->digit_w + st->gap;
    }
    return x - start - st->gap;
}
