/**
 * @file
 * @brief What the two Dial renderers share: a text's font, lines and place
 *        on a round display, the reading cells' and the rings' places, and
 *        the rim ticks and dashes.  Private to shared/dial.
 *
 * dial_draw.c draws at the M5Stack Dial's 240 x 240, dk518_draw.c at the
 * Guition JC3636K518C's 360 x 360.  What differs by the glass is a row of
 * figures, dial_glass_240 and dial_glass_360 in dial_lay.c; every function
 * here takes the glass it lays out for.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "dial_face.h"
#include "gfx.h"

/** @brief The most fonts of a glass's title tag. */
#define DIAL_TAG_FONTS 3
/** @brief The sizes a numeral is tried in, largest first. */
#define DIAL_NUM_FONTS 6

/** @brief A glass: its size and the figures that differ with it, pixels. */
typedef struct {
    int16_t size;     /**< the display's width and height */
    int16_t r_text;   /**< every string lies inside this radius */
    int16_t r_shape;  /**< shapes lie inside this radius */
    bool    by_ink;   /**< a string fits by its ink; false: by its cells */
    int16_t tag_y;    /**< the title tag's middle row */
    int16_t tag_h;    /**< its height */
    int16_t tag_pad;  /**< its width beyond the text */
    int16_t tag_cut;  /**< its top-right and bottom-left corner cut */
    const gfx_font_t *tag_font[DIAL_TAG_FONTS]; /**< its fonts, tried in
                                                     order; NULL for none */
    int16_t col[2];   /**< the grid's column middles */
    int16_t row[3];   /**< the grid's row middles */
    int16_t cell_w;   /**< a cell's width */
    int16_t cell_h;   /**< its height */
    int16_t cell_up;  /**< from its top to its row's middle */
    int16_t ring_r0;  /**< the outermost ring's radius */
    int16_t ring_pitch; /**< from one ring to the next inward */
    int16_t tick_r0;  /**< a list's rim ticks: inner radius */
    int16_t tick_r1;  /**< their outer radius */
    int16_t dash_r0;  /**< LINK LOST's dashes: inner radius */
    int16_t dash_r1;  /**< their outer radius */
    int16_t unit_gap; /**< from a numeral to its unit */
    const gfx_font_t *unit_font[DIAL_NUM_FONTS]; /**< the unit's font beside
                                                      each numeral size */
    int16_t mark_gap; /**< a focus's brackets: from the text */
    int16_t mark_up;  /**< rows above and below the middle */
    int16_t mark_arm; /**< an arm's length */
    int16_t mark_w;   /**< an arm's width */
    int16_t mark_min; /**< the least half width */
} dial_glass_t;

/** @brief The M5Stack Dial's 240 x 240. */
extern const dial_glass_t dial_glass_240;
/** @brief The Guition JC3636K518C's 360 x 360. */
extern const dial_glass_t dial_glass_360;

/** @brief A font's metrics in its cell: the row a line's middle sits on
 *         (between cap top and baseline), the baseline and the line pitch.
 */
typedef struct {
    const gfx_font_t *font; /**< the font */
    uint8_t mid;            /**< middle of the capitals */
    uint8_t base;           /**< first row under the baseline */
    uint8_t pitch;          /**< line pitch */
} dial_metric_t;

/** @brief One line placed: its font, text, left edge and top row. */
typedef struct {
    const gfx_font_t *font; /**< the font */
    char text[DIAL_TXT];    /**< the line */
    int  x;                 /**< its cells' left edge */
    int  y;                 /**< their top row */
} dial_line_t;

/** @brief A block laid out: up to 3 lines. */
typedef struct {
    dial_line_t line[3]; /**< the lines */
    int         n;       /**< lines used */
} dial_laid_t;

/**
 * @brief A font's metrics.
 * @param f the font
 * @return its row; the 8x16's for a font no face draws with
 */
const dial_metric_t *dial_metric(const gfx_font_t *f);

/**
 * @brief A palette colour mixed onto the background.
 * @param id ui_color_id_t
 * @param k  its weight, 0 (the background) to 255 (itself); above 255 is 255
 * @return the mix
 */
gfx_color_t dial_mix(uint8_t id, unsigned k);

/**
 * @brief Whether a box lies inside a circle about the display's middle:
 *        every corner pixel's center within @p r.
 * @param g the glass
 * @param b the box
 * @param r the radius, pixels
 * @return true when it does; true for an empty box
 */
bool dial_lay_inside(const dial_glass_t *g, gfx_rect_t b, int r);

/**
 * @brief Place a line centered on the middle column with its capitals'
 *        middle on a row.
 * @param g the glass
 * @param l the line, its font and text set
 * @param y the middle row
 * @return true when it lies inside the glass's text radius
 */
bool dial_lay_line(const dial_glass_t *g, dial_line_t *l, int y);

/**
 * @brief Lay a text out about a row: its text whole if it fits, in the
 *        largest font from @p top down, then the fewest lines; else without
 *        its last parts, two spaces apart, one by one; else, when the one
 *        part left holds no digit, cut by characters in the 8x16 face.  A
 *        number is never shown in part: a part with a digit that does not
 *        fit is dropped whole.
 * @param g     the glass
 * @param out   the lines; none when nothing fits
 * @param text  the text
 * @param y     the middle row
 * @param top   the first font, DIAL_FONT_FINE to DIAL_FONT_BIG; above it is
 *              DIAL_FONT_BIG
 * @param lines the most lines, 1 to 3; another value is the nearer end
 * @return true when the lines hold the whole text
 */
bool dial_lay_text(const dial_glass_t *g, dial_laid_t *out, const char *text,
                   int y, int top, int lines);

/**
 * @brief Lay a numeral out with its unit behind it on its baseline, in the
 *        largest numeral face in which both fit.
 * @param g the glass
 * @param b the block: its text and unit
 * @param y the middle row
 * @param n the numeral
 * @param u the unit
 * @return true when they fit; false leaves nothing to draw
 */
bool dial_lay_number(const dial_glass_t *g, const dial_block_t *b, int y,
                     dial_line_t *n, dial_line_t *u);

/**
 * @brief Lay the title out in its tag: in the first of the tag's fonts that
 *        holds it whole inside the shapes' radius, cut only in the last.
 * @param g     the glass
 * @param title the title, not ""
 * @param l     the line
 * @param tag   the tag's box
 * @return true when the line is the whole title
 */
bool dial_lay_title(const dial_glass_t *g, const char *title, dial_line_t *l,
                    gfx_rect_t *tag);

/**
 * @brief Where reading cell @p i lies: row by row, left to right.
 * @param g the glass
 * @param i 0 to DIAL_CELLS - 1
 * @return the cell; empty for another @p i
 */
gfx_rect_t dial_lay_cell(const dial_glass_t *g, int i);

/**
 * @brief A ring's middle radius.
 * @param g the glass
 * @param i 0 (the outermost) to DIAL_RINGS - 1
 * @return pixels
 */
int dial_lay_ring(const dial_glass_t *g, int i);

/**
 * @brief Draw a focus's corner brackets in the accent about a line, inside
 *        the shapes' radius.
 * @param g the glass
 * @param c the canvas
 * @param l the line
 * @param y the block's middle row
 */
void dial_lay_marks(const dial_glass_t *g, gfx_canvas_t *c,
                    const dial_line_t *l, int y);

/**
 * @brief Paint one rim tick of a list onto the background: a line 2px wide
 *        in GRID (3px in the accent for the focus), antialiased by the
 *        distance to its spine.  Only its own pixels are written, so a
 *        repaint of a tick equals its first paint and leaves its neighbours
 *        alone.
 * @param g     the glass
 * @param c     the canvas
 * @param i     the tick
 * @param n     the ticks
 * @param focus the accent's tick
 * @param erase paint the accent's wider footprint in the background
 */
void dial_lay_tick(const dial_glass_t *g, gfx_canvas_t *c, int i, int n,
                   bool focus, bool erase);

/**
 * @brief LINK LOST's rim: 24 DANGER dashes of 8° every 15°, each pixel
 *        antialiased by its distance to the dash's edges, across and along.
 * @param g the glass
 * @param c the canvas
 */
void dial_lay_dashes(const dial_glass_t *g, gfx_canvas_t *c);
