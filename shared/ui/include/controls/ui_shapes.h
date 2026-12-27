/**
 * @file
 * @brief The shapes of the panel's screens: a cut corner says something, a
 *        round corner takes a finger.
 *
 * A card with readings, a title, a plot or a picture is ui_card(), a figure's
 * box ui_well(): the top left and the bottom right corner cut.  A key, a tile,
 * a field with a list and a row that opens are ui_key_face(): round.  Words
 * and values are the caller's.  No screen draws a corner of its own:
 * tools/check_shapes.py fails on one that does, except for the pictures it
 * lists.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef UI_SHAPES_H
#define UI_SHAPES_H

#include <stdbool.h>

#include "gfx.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief A card that is read: two cut corners of UI_CHAMFER, a hairline edge,
 *        a light line under the top edge and a dark one over the bottom.
 * @param c    the canvas
 * @param r    the card
 * @param fill its surface
 */
void ui_card(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t fill);

/**
 * @brief The inside of a card on its glass, painted anew: all but the hairline
 *        and the two cut corners, which stay as drawn.
 * @param c    the canvas
 * @param r    the card
 * @param fill its surface
 */
void ui_card_clear(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t fill);

/**
 * @brief A card's cut outline: the step in work, a question's weight.
 * @param c   the canvas
 * @param r   the card
 * @param col the outline's colour
 * @param px  its width, px
 */
void ui_card_frame(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t col, int px);

/**
 * @brief A page that lies over a card or a screen: a keypad, a question, a
 *        list.  A card's shape over whatever was there, its outline in the
 *        page's colour.
 * @param c    the canvas
 * @param r    the page
 * @param edge its outline's colour
 * @param px   its outline's width, px
 */
void ui_page(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t edge, int px);

/**
 * @brief A card's two cut corners again, over a content that was painted on
 *        the whole rectangle: the page's ground outside, the hairline on the
 *        cut.
 * @param c the canvas
 * @param r the card
 */
void ui_card_corners(gfx_canvas_t *c, gfx_rect_t r);

/**
 * @brief The box of one figure, or of a line that takes no press, inside a
 *        card: two cut corners of UI_CHAMFER_SM, no edge.
 * @param c    the canvas
 * @param r    the box
 * @param fill its surface
 */
void ui_well(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t fill);

/**
 * @brief ui_well() with a hairline edge.
 * @param c    the canvas
 * @param r    the box
 * @param fill its surface
 * @param edge the hairline's colour
 */
void ui_well_edge(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t fill,
                  gfx_color_t edge);

/**
 * @brief The body of what takes a finger and draws its words itself: a tile, a
 *        field, a row.  Round corners of UI_R_CTL and a hairline edge.
 * @param c    the canvas
 * @param r    the body
 * @param fill its surface
 * @param edge the hairline's colour: UI_C_EDGE, UI_C_ACCENT when chosen
 */
void ui_key_face(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t fill,
                 gfx_color_t edge);

/**
 * @brief A key's round outline, 2px.
 * @param c   the canvas
 * @param r   the key
 * @param col the outline's colour
 */
void ui_key_frame(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t col);

/**
 * @brief A row of a list or a table that takes no press: @p ground without a
 *        box, and a hairline at its foot.
 * @param c      the canvas
 * @param r      the row
 * @param ground what it lies on: the card's or the page's colour
 */
void ui_row_flat(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t ground);

/** @brief The left edge of a ui_key_mark() from its key's, px. */
#define UI_KEY_MARK_X 3
/** @brief A ui_key_mark()'s width, px. */
#define UI_KEY_MARK_W 4

/**
 * @brief The bar at a round row's left that says "chosen", or names the row's
 *        colour: UI_KEY_MARK_W wide, clear of the two corners.
 * @param r the row
 * @return the bar's box
 */
gfx_rect_t ui_key_mark(gfx_rect_t r);

/**
 * @brief The shade behind a row of a list while it is chosen or pressed: round
 *        corners of UI_R_CHIP, no edge.
 * @param c    the canvas
 * @param r    the row
 * @param fill the shade
 */
void ui_key_shade(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t fill);

/**
 * @brief The box of a tick in a pin's cell: a hairline square with round
 *        corners, and its mark.
 * @param c    the canvas
 * @param r    the box
 * @param edge the hairline's colour
 * @param mark the mark's colour, or NULL for an empty box
 */
void ui_tick_box(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t edge,
                 const gfx_color_t *mark);

/**
 * @brief Where a part of a choice takes its press: half the gap to its
 *        neighbours more on every side, so two parts meet in the middle.
 * @param r   the part as drawn
 * @param gap the gap between two parts, px, even
 * @return the press area; @p r itself for an empty one
 */
gfx_rect_t ui_seg_hit(gfx_rect_t r, int gap);

/**
 * @brief The trough behind a choice of a few, drawn before its parts: 3px
 *        round them, sunken.
 * @param c       the canvas
 * @param first   the first part
 * @param last    the last part, right of it or under it
 * @param enabled false outlines it, as a key that takes no press
 */
void ui_seg_trough(gfx_canvas_t *c, gfx_rect_t first, gfx_rect_t last,
                   bool enabled);

/**
 * @brief One part of a choice of a few: the chosen one raised with its word in
 *        @p on_ink, the others words in the trough.  A full cyan key stays
 *        the main act of its page.
 * @param c       the canvas
 * @param r       the part
 * @param label   its word, centered, or NULL for one the caller draws
 * @param on      it is the chosen one
 * @param on_ink  the chosen word's colour
 * @param pressed a finger is on it
 * @param enabled it takes a press
 * @param f       the word's face
 */
void ui_seg(gfx_canvas_t *c, gfx_rect_t r, const char *label, bool on,
            gfx_color_t on_ink, bool pressed, bool enabled,
            const gfx_font_t *f);

/**
 * @brief A list's scroll bar: a sunken track and its thumb, both round.
 * @param c     the canvas
 * @param track the track
 * @param thumb the thumb
 * @param col   the thumb's colour: UI_C_ACCENT while there is something to
 *              scroll to
 */
void ui_scroll_bar(gfx_canvas_t *c, gfx_rect_t track, gfx_rect_t thumb,
                   gfx_color_t col);

#ifdef __cplusplus
}
#endif

#endif /* UI_SHAPES_H */
