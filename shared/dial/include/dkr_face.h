/**
 * @file
 * @brief The round GUI's scenes drawn on a 172 x 320 display with rounded
 *        corners, in portrait or turned to 320 x 172 landscape: the
 *        Waveshare ESP32-C6-Touch-LCD-1.47's node faces.
 *
 * What a face shows is the round node's scene (dial_face.h's scene-only
 * builders, node_rface.c, node_aface.c); this renderer says where it
 * stands on the rectangle.  The visual language is the round face's: the
 * title tag, the pill with the link bars and the battery, the body blocks,
 * the numerals, the two press hints, six rings, a list's rim ticks and the
 * rim decorations.  Every ring follows the display's outline, a rounded
 * rectangle (gfx_rrect.h), where the round face's follows a circle: ring
 * 0 outermost, each from 12 o'clock clockwise to its share of the path's
 * length (anticlockwise for a ring marked ccw), over a full-path track of
 * its colour mixed 22% onto the background.  An angle ring's half turn is
 * half the path: 0° at the top center, ARC SCALE at the bottom center.
 *
 * The outline's corner radius is the panel's: R5.75mm on the 17.75mm of
 * its 172 active columns, 55.7px, taken as DKR_OUTLINE_R.  The rings share
 * the outline's corner centers.  Every string's cells lie inside the
 * rounded rectangle 2px inside the innermost ring the face uses (its ticks
 * and decoration counted), DKR_TEXT_IN at most with all six rings; every
 * shape lies 1px further out.  A face with few rings gains the width: the
 * ANGLE face's text area is 160px wide, a reading face's with six rings
 * 132px.  Where a body block has free rows about it, its text may wrap
 * onto more lines than the scene gives it, up to 3.
 *
 * Landscape (dkr_render_turn(), DKR_TURN_LEFT or DKR_TURN_RIGHT: the
 * display turned 90° with USB-C at the left or the right) draws the same
 * scene on a 320 x 172 frame (dkr_land.c): the title tag at the left and
 * the pill with its icons at the right of one top row; the body centered
 * on the left 212 columns and the two hints in a column at the right; the
 * reading faces' cells in two rows of three.  The ANGLE face
 * (DIAL_FACE_ANGLE) takes its own columns: DEFLECTION and the numeral at
 * the left, the hinge's lines in the right column, TRAILING EDGE with its
 * travel at the bottom left and the second hint at the bottom right, and
 * its ring 0 as a bar along the top edge from a mark at the middle.  Both
 * landscape turns draw the same frame; the display's controller turns it
 * (nc_lcd.h) and the touch's points turn with it (dkr_turn_point()).
 *
 * A change of the scene draws the whole face again; an unchanged scene
 * draws nothing.  Pure C: no clock, no I/O, no heap.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "dial_face.h"
#include "gfx.h"
#include "gfx_rrect.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The display's frame in portrait, pixels; landscape swaps
 *         them. @{ */
#define DKR_W 172
#define DKR_H 320 /**< height */
/** @} */
/** @brief How the frame reads on the display. @{ */
#define DKR_TURN_NONE  0u /**< portrait, USB-C at the top: 172 x 320 */
#define DKR_TURN_LEFT  1u /**< landscape, USB-C at the left: 320 x 172 */
#define DKR_TURN_RIGHT 2u /**< landscape, USB-C at the right: 320 x 172 */
#define DKR_TURN_N     3u /**< the count */
/** @} */
/** @brief The outline's corner radius, pixels. */
#define DKR_OUTLINE_R 56
/** @brief The rings: ring 0's outer edge inside the outline, the pitch
 *         inward and the width, pixels. @{ */
#define DKR_RING_IN0   1
#define DKR_RING_PITCH 3 /**< from one ring to the next inward */
#define DKR_RING_W     2 /**< a ring's width */
/** @} */
/** @brief Every string's cells lie at most this far inside the outline,
 *         pixels: a face with all six rings. */
#define DKR_TEXT_IN 20
/** @brief Every shape (the tag, the pill, the icons, the brackets) of a
 *         face with all six rings lies this far inside the outline,
 *         pixels. */
#define DKR_SHAPE_IN 19

/** @brief A string as drawn, for a test: its cells' box. */
typedef struct {
    const char *s;    /**< the text */
    gfx_rect_t  box;  /**< its cells */
    int         cell; /**< the grid cell it belongs to, or -1 */
    int         in;   /**< the text area's inset of its face: the string
                           lies inside dkr_box_inside(box, in) */
} dkr_seen_t;

/** @brief Told of every string drawn. @param ctx the caller's
 *         @param t the string */
typedef void (*dkr_seen_fn)(void *ctx, const dkr_seen_t *t);

/** @brief The renderer. */
typedef struct {
    dial_scene_t shown;     /**< what the canvas holds */
    bool         valid;     /**< shown is on the canvas */
    uint32_t     shortened; /**< lines drawn cut short of their text, or
                                 not drawn, since init */
    int          text_in;   /**< the text area's inset of the face last
                                 drawn (DKR_TEXT_IN at most) */
    dkr_seen_fn  seen;      /**< told of each string, or NULL */
    void        *seen_ctx;  /**< seen's argument */
    uint8_t      turn;      /**< DKR_TURN_*: the frame it draws */
} dkr_render_t;

/** @brief What dkr_render_scene() did. */
typedef enum {
    DKR_NONE = 0, /**< a bad argument: nothing drawn */
    DKR_SAME,     /**< the canvas holds the face already */
    DKR_DRAWN,    /**< the face was drawn in full */
} dkr_draw_t;

/**
 * @brief Clear a renderer, in portrait; its first dkr_render_scene() draws
 *        in full.
 * @param r the renderer
 * @return true unless r is NULL
 */
bool dkr_render_init(dkr_render_t *r);

/**
 * @brief Turn the renderer's frame; the next dkr_render_scene() draws in
 *        full.
 * @param r    the renderer
 * @param turn DKR_TURN_*
 * @return false for a NULL renderer or another @p turn: nothing changes
 */
bool dkr_render_turn(dkr_render_t *r, uint8_t turn);

/**
 * @brief The frame's size for a turn.
 * @param turn DKR_TURN_*; another reads as DKR_TURN_NONE
 * @param w    receives the width, pixels
 * @param h    receives the height, pixels
 */
void dkr_frame_size(uint8_t turn, int *w, int *h);

/**
 * @brief A point of the portrait frame (the touch controller's, mapped by
 *        axs5106_map()) as the turned frame's: USB-C at the left takes the
 *        portrait's row y as the column and its column x as the row from
 *        the bottom; USB-C at the right the other way.
 * @param turn DKR_TURN_*; another leaves the point
 * @param px   the portrait column, 0 to DKR_W - 1
 * @param py   the portrait row, 0 to DKR_H - 1
 * @param x    receives the turned frame's column
 * @param y    receives its row
 */
void dkr_turn_point(uint8_t turn, int px, int py, int *x, int *y);

/**
 * @brief Make the canvas show a scene, drawn in full when it differs from
 *        the scene the canvas holds.
 * @param r the renderer
 * @param c the canvas, the turn's frame (dkr_frame_size())
 * @param s the scene
 * @return what was done
 */
dkr_draw_t dkr_render_scene(dkr_render_t *r, gfx_canvas_t *c,
                            const dial_scene_t *s);

/**
 * @brief Whether a box lies inside a turn's outline taken @p inset pixels
 *        in, as dkr_box_inside() on the portrait frame.
 * @param turn  DKR_TURN_*
 * @param b     the box
 * @param inset pixels inside the outline
 * @return true when it does; true for an empty box
 */
bool dkr_box_in(uint8_t turn, gfx_rect_t b, int inset);

/**
 * @brief Where reading cell @p i lies on a turn's frame: row by row, left
 *        to right; two columns of three rows in portrait, three columns
 *        of two rows in landscape.
 * @param turn DKR_TURN_*
 * @param i    0 to DIAL_CELLS - 1
 * @return the cell; empty for another @p i
 */
gfx_rect_t dkr_cell_at(uint8_t turn, int i);

/**
 * @brief Whether a box lies inside the outline's rounded rectangle taken
 *        @p inset pixels in (radius DKR_OUTLINE_R - inset, the same corner
 *        centers): every corner pixel's center inside it.
 * @param b     the box
 * @param inset pixels inside the outline
 * @return true when it does; true for an empty box
 */
bool dkr_box_inside(gfx_rect_t b, int inset);

/**
 * @brief Where reading cell @p i lies: row by row, left to right.
 * @param i 0 to DIAL_CELLS - 1
 * @return the cell; empty for another @p i
 */
gfx_rect_t dkr_cell_rect(int i);

/**
 * @brief A ring's outer edge inside the outline.
 * @param i 0 (the outermost) to DIAL_RINGS - 1
 * @return pixels
 */
int dkr_ring_inset(int i);

/**
 * @brief A ring's center line.
 * @param i 0 (the outermost) to DIAL_RINGS - 1
 * @param p receives the path
 */
void dkr_ring_path(int i, gfx_rrect_t *p);

#ifdef __cplusplus
}
#endif
