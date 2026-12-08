/**
 * @file
 * @brief The C6-1.47 renderers' shared parts (dkr_draw.c, dkr_land.c): the
 *        fonts' metrics, the text chain, the containment test, a line's
 *        layout in an area, a body block, the rings, the ticks, the rim
 *        decorations and the furniture's icons.  Internal to shared/dial.
 *
 * An area (dkr_area_t) says where the lines of a block stand: centered on
 * a column, or starting at a column, or ending at one, and the columns
 * they may take.  Every line lies inside the frame's rounded outline
 * taken the text inset in (dkr_inside()) and inside its area's columns.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "dkr_face.h"

/** @brief A font's middle of the capitals, first row under the baseline
 *         and line pitch in its cell. */
typedef struct {
    const gfx_font_t *font; /**< the font */
    uint8_t mid;            /**< middle of the capitals */
    uint8_t base;           /**< first row under the baseline */
    uint8_t pitch;          /**< line pitch */
} dkr_metric_t;

/** @brief How a line stands on its area's column. @{ */
#define DKR_AL_CENTER 0u /**< centered on it */
#define DKR_AL_LEFT   1u /**< starting at it */
#define DKR_AL_RIGHT  2u /**< ending at it, the column excluded */
/** @} */

/** @brief Where the lines of a block stand. */
typedef struct {
    int     w;     /**< the frame's width, pixels */
    int     h;     /**< the frame's height, pixels */
    int     x;     /**< the column the lines stand on */
    int     left;  /**< the area's first column */
    int     right; /**< the column after its last */
    uint8_t align; /**< DKR_AL_* */
} dkr_area_t;

/** @brief A line laid out: its text, font and cells' top-left corner. */
typedef struct {
    char              text[DIAL_TXT]; /**< the text */
    const gfx_font_t *font;           /**< the font */
    int               x;              /**< the left edge */
    int               y;              /**< the top row */
} dkr_line_t;

/** @brief A block laid out: up to 3 lines. */
typedef struct {
    dkr_line_t line[3]; /**< the lines */
    int        n;       /**< lines used */
} dkr_laid_t;

/** @brief The text chain, smallest first: 6x12 to 20x36. */
extern const gfx_font_t *const dkr_chain[6];

/**
 * @brief A font's metrics.
 * @param f the font
 * @return its row; the 6x12's for a font the faces do not use
 */
const dkr_metric_t *dkr_metric(const gfx_font_t *f);

/**
 * @brief A theme colour at full strength.
 * @param id ui_color_id_t
 * @return the colour
 */
gfx_color_t dkr_col(uint8_t id);

/**
 * @brief Whether a font holds every code point of a string.
 * @param f the font
 * @param t the text
 * @return true when it does
 */
bool dkr_holds(const gfx_font_t *f, const char *t);

/**
 * @brief Whether a box lies inside a frame's rounded outline taken
 *        @p inset pixels in (radius DKR_OUTLINE_R - inset, the same corner
 *        centers): every corner pixel's center inside it.
 * @param w     the frame's width
 * @param h     the frame's height
 * @param b     the box
 * @param inset pixels inside the outline
 * @return true when it does; true for an empty box
 */
bool dkr_inside(int w, int h, gfx_rect_t b, int inset);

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
void dkr_put(dkr_render_t *r, gfx_canvas_t *c, const gfx_font_t *f,
             const char *s, int x, int y, gfx_color_t fg, int cell);

/**
 * @brief Place a line on its area, its capitals' middle on row @p y.
 * @param a  the area
 * @param l  the line, text and font set; receives x and y
 * @param y  the row
 * @param in the text inset
 * @return true when its cells lie inside the outline and the area
 */
bool dkr_place(const dkr_area_t *a, dkr_line_t *l, int y, int in);

/**
 * @brief Lay a text out: whole if it fits, from font @p top of the chain
 *        down in the fewest of @p most lines; else without its last parts,
 *        two spaces apart, one by one; else, when the part left holds no
 *        digit, cut by characters in the 6x12 face.
 * @param a    the area
 * @param out  the lines; none when nothing fits
 * @param text the text
 * @param y    the middle row
 * @param top  the chain's first font
 * @param most the most lines the scene gives the block
 * @param room the rows free above and below the block's middle: the lines,
 *             1 to 3, and the fonts that stay inside them; below 0 no
 *             limit and @p most lines
 * @param in   the text inset
 * @return true when the lines hold the whole text
 */
bool dkr_lay(const dkr_area_t *a, dkr_laid_t *out, const char *text, int y,
             int top, int most, int room, int in);

/**
 * @brief A body block or a hint at row @p y on its area: a numeral with its
 *        unit, or lines from the chain's font @p top down, with a focus's
 *        corner brackets 12px clear of the text, 22 rows above and below.
 * @param r    the renderer
 * @param c    the canvas
 * @param a    the area
 * @param b    the block
 * @param y    its middle row
 * @param top  the chain's first font
 * @param room the rows free about its middle; below 0 no limit
 */
void dkr_block(dkr_render_t *r, gfx_canvas_t *c, const dkr_area_t *a,
               const dial_block_t *b, int y, int top, int room);

/**
 * @brief A numeral with its unit 6px behind it on its baseline, dimmed, in
 *        the largest face both fit in on the area; none drawn when none
 *        fits.
 * @param r the renderer
 * @param c the canvas
 * @param a the area
 * @param b the block
 * @param y its middle row
 */
void dkr_number(dkr_render_t *r, gfx_canvas_t *c, const dkr_area_t *a,
                const dial_block_t *b, int y);

/**
 * @brief The rim decoration, the rings and the list's ticks along the
 *        canvas's outline.
 * @param c     the canvas: the frame's size
 * @param s     the scene
 * @param skip0 ring 0's arc is the caller's: only its track is drawn
 */
void dkr_rim(gfx_canvas_t *c, const dial_scene_t *s, bool skip0);

/**
 * @brief The text area's inset for a scene: clear of the innermost ring it
 *        uses, of its ticks and of its decoration, by 2px.
 * @param s the scene
 * @return pixels inside the outline, 6 to DKR_TEXT_IN
 */
int dkr_text_inset(const dial_scene_t *s);

/**
 * @brief The pill at columns @p left to @p right, its middle on row @p y,
 *        its text in @p f; the link bars 6px left of it, bottom row y + 7;
 *        the battery 6px right of it, top row y - 5, or USB.
 * @param r     the renderer
 * @param c     the canvas
 * @param s     the scene
 * @param f     the pill's font
 * @param left  the pill's first column
 * @param right its last column
 * @param y     its middle row
 */
void dkr_icons(dkr_render_t *r, gfx_canvas_t *c, const dial_scene_t *s,
               const gfx_font_t *f, int left, int right, int y);

/**
 * @brief A cell of the grid at its place on the renderer's frame
 *        (dkr_cell_at()): the label faint in 8x16 (6x12 when too wide) at
 *        the cell's top; the value in 16x28 with its unit in 8x16 directly
 *        behind it on one baseline 18 rows below the row's middle, in the
 *        type's colour, at half strength while SAFE.  A value too wide for
 *        the cell is drawn in 12x24, then in 10x20, then in 8x16, then
 *        with its unit in 6x12.
 * @param r the renderer
 * @param c the canvas
 * @param s the scene
 * @param i the cell
 */
void dkr_cell(dkr_render_t *r, gfx_canvas_t *c, const dial_scene_t *s,
              int i);

/** @brief The furniture's sizes, pixels. @{ */
#define DKR_PILL_H   22 /**< the pill's height */
#define DKR_PILL_PAD 14 /**< its width beyond the text */
#define DKR_ICON_GAP 6  /**< from the pill to an icon */
#define DKR_BARS_W   18 /**< the link bars' width */
#define DKR_BATT_W   24 /**< the battery's width with the nub */
#define DKR_BATT_H   11 /**< its height */
#define DKR_TAG_H    26 /**< the title tag's height */
#define DKR_TAG_PAD  14 /**< its width beyond the text */
#define DKR_TAG_CUT  7  /**< its top-right and bottom-left cut */
/** @} */

/**
 * @brief The whole face on the 320 x 172 landscape frame (dkr_land.c).
 * @param r the renderer; r->text_in is set
 * @param c the canvas, 320 x 172
 * @param s the scene
 */
void dkr_land_full(dkr_render_t *r, gfx_canvas_t *c, const dial_scene_t *s);
