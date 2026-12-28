/**
 * @file
 * @brief The test seam of ui_help.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_help.h"

/**
 * @brief The dock of a page on @p side, in panel coordinates: 480 x 488px
 *        from y 64, 8px in from the panel's edge.
 * @param side The side.
 * @return The rect.
 */
gfx_rect_t ui_help_dock_rect(ui_help_side_t side);

/**
 * @brief The PREV, NEXT or CLOSE button of a dock on @p side, in panel
 *        coordinates.  PREV and NEXT are in the band, whatever @p side:
 *        124 x 48px each, 8px apart, from x 8 to 264 at y 6, where the
 *        home tag is, which does nothing while the guide is open.  The
 *        band's chips start at x 270 at the least, so the two cover none.
 *        CLOSE is 140 x 48px, centered at the dock's bottom, from y 496.
 * @param side The dock's side.
 * @param hit  UI_HELP_HIT_PREV, _NEXT or _CLOSE.
 * @return The rect; empty for another @p hit.
 */
gfx_rect_t ui_help_button_rect(ui_help_side_t side, ui_help_hit_t hit);

/**
 * @brief The badge of item @p i of @p p, in panel coordinates: 28 x 28px,
 *        at the first of the item's UI_HELP_SPOTS places that lies in the
 *        live half, comes no nearer than 2px to the badge of an item
 *        before it, covers no other item's control from outside its own,
 *        and covers no string the screen drew there since
 *        ui_help_watch_begin() last started on this page.
 *
 * The places, 4px from the control: inside its top-left corner, inside
 * its top-right corner, left of it and right of it centered, inside its
 * bottom-left and bottom-right corners, in its middle, centered on its
 * left edge, above and under its left end, and centered on its top-left
 * corner.  A control less than 56px tall or wide tries left of it first,
 * then inside the top corners, right of it and on its left edge; an item
 * marked UI_HELP_AT_RIGHT tries inside the top-right corner first, then
 * right of it.  A control in the band has its badge under the band: below
 * its left end, its right end, its middle, then left and right of it.
 * A place on the control's edge or corner counts as outside it.  With
 * every place covering a string, the first place left by the other rules;
 * with none left, the first place in the live half, else inside the
 * control's top-left corner.
 * @param p The page.
 * @param i The item.
 * @return The badge's rect.
 */
gfx_rect_t ui_help_badge_rect(const ui_help_page_t *p, int i);

/**
 * @brief The bytes of the dock's row that starts @p s, at most @p cells:
 *        broken at the last space in it that splits none of the names the
 *        guide holds together (SD CARD, PD MINI, MOTOR & ESC, ESC STICK,
 *        LIMIT RUN, RUDDER AUTO, RUDER AUTO, PANEL UPDATE), else at its last
 *        space, else inside a word.
 * @param s     The text left.
 * @param cells The row's cells.
 * @return The row's bytes.
 */
size_t ui_help_row_len(const char *s, int cells);

/**
 * @brief The rows item @p i takes in the dock: its label, two spaces and
 *        its text, broken at spaces.
 * @param p The page.
 * @param i The item.
 * @return The rows, at most UI_HELP_ROWS on every page that passes
 *         test_help_pages.
 */
int ui_help_item_rows(const ui_help_page_t *p, int i);

/**
 * @brief Where the dock's text of @p p ends, in panel y: the header, the
 *        ARMED note when @p note, and every item.  The web line and the
 *        buttons are under it.
 * @param p    The page.
 * @param note The ARMED note shows.
 * @return The y of the last row's bottom.
 */
int ui_help_text_bottom(const ui_help_page_t *p, bool note);

/**
 * @brief The y the dock's items end by at the latest, in panel
 *        coordinates: above the web line.
 * @return The y.
 */
int ui_help_text_limit(void);
