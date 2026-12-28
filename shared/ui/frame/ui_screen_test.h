/**
 * @file
 * @brief The test seam of ui_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_screen.h"

/**
 * @brief The rows the alert band gives @p text.
 *
 * The band draws two rows of the 10 x 20 face (UI_FONT_BAND), 20px apart,
 * each 97 cells (ALERT_TEXT_W in ui_router.c: 976px of the 1024px panel).
 * @param text The alert's text.
 * @return 1 for a text of up to 97 cells, 2 when it breaks at a space onto
 *         a second row, more for a text the band cannot hold.
 */
int ui_router_alert_rows(const char *text);

/**
 * @brief Count of touch events handed to a screen's event() since ui_router_init(),
 * a release the router makes up for a contact that left the body included.
 * An event the router keeps -- the band's, the alert strip's, one of a
 * contact no screen owns -- does not count.
 *
 * @return the count
 */
uint32_t ui_router_dispatched(void);

/**
 * @brief The chip whose help bubble is open, or UI_BAND_CHIP_NONE.
 *
 * A tap on a chip of the band opens its bubble under the band.  The bubble
 * follows the status as it changes and closes when its chip is no longer
 * drawn, when the screen changes, or on the next DOWN anywhere; that DOWN
 * reaches no screen, except that a DOWN on STOP presses STOP as well.
 *
 * @return the chip
 */
ui_band_chip_t ui_router_help(void);

/**
 * @brief Where the open bubble is drawn, in panel coordinates; false when none
 *  is.
 *
 * @param out receives the rectangle
 * @return true when a bubble is open
 */
bool ui_router_help_rect(gfx_rect_t *out);

/**
 * @brief The page the open guide shows, from 0; -1 while it is closed.
 * @return The page.
 */
int ui_router_guide_page(void);

/**
 * @brief The page the open guide shows, into @p out.
 * @param out The page, filled.
 * @return False while the guide is closed.
 */
bool ui_router_guide_now(struct ui_help_page *out);

/**
 * @brief Whether the band shows the "?" chip: the screen on top carries the
 *        band and has guide pages for the bench state.
 * @return true when it shows.
 */
bool ui_router_guide_shown(void);
