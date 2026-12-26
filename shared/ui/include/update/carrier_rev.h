/**
 * @file
 * @brief CARRIER, V1 or V2: the choice of the rbmod carrier's version on
 *        SETUP > LAYOUT.
 *
 * The IOmcu keeps the version (link_pages_board.h) and the segment shows what
 * the IOmcu read back.  A tap on the other one asks for it; until the IOmcu
 * has read it back the segment stays and the line beside it says WRITING, and
 * after a refusal it says why.  It takes a tap only at SAFE with every supply
 * off, on an IOmcu of link 4.61 or later; at any other time it is drawn
 * locked and a tap names the reason in the alert band.  With no version read
 * the one the panel kept is drawn dimmed, and the line says so.
 *
 * It switches nothing: the ports are off before and after.  UI task only.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_CARRIER_REV_H
#define RCBENCH_CARRIER_REV_H

#include <stdbool.h>
#include <stdint.h>

#include "board_rev_link.h"
#include "gfx.h"
#include "touch_types.h"
#include "ui_board.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The row's height, px. */
#define CARRIER_REV_H 48

/**
 * @brief Once a frame: how the BOARD page stands and whether the bench is at
 *        rest.
 * @param v    the page (board_rev_link_view())
 * @param live the bench is ARMED or a supply is on, or either is on its way
 */
void carrier_rev_feed(board_rev_view_t v, bool live);

/**
 * @brief Whether the IOmcu has told the version in force.  Not before the
 *        BOARD page is read, and not on an IOmcu older than link 4.61, which
 *        has no such page: which position of J1 a port's pin is on is not
 *        known then.  A loss of the link changes nothing
 *        (board_rev_view_t::told).  Any task may ask.
 * @return true with a version read
 */
bool carrier_rev_known(void);

/**
 * @brief Once a frame after carrier_rev_feed(): the kept port numbers follow
 *        the version read (ui_board_rev_step()).  Where they move and no tap
 *        here asked for that version, one notice in the band names it: the
 *        record of the IOmcu was lost, its image is older, it is another bench,
 *        or a settings file of the other version was loaded.
 * @param changed called for each setting whose value moved, or NULL
 * @return true when a number or the version in force moved
 */
bool carrier_rev_follow(ui_board_changed_fn changed);

/**
 * @brief Who takes the choice.
 * @param ask called with OUTBIND_RBMOD_V1 or OUTBIND_RBMOD_V2, false when it
 *            is not taken; NULL for none
 */
void carrier_rev_set_ask(bool (*ask)(uint8_t rev));

/**
 * @brief Draws the row: CARRIER, the segment V1 | V2 and two lines.
 * @param c the canvas, the body under the band
 * @param x its left edge
 * @param y its top
 */
void carrier_rev_draw(gfx_canvas_t *c, int x, int y);

/**
 * @brief A touch event on the row last drawn.
 * @param evt the event, screen coordinates
 * @return true when it was the row's
 */
bool carrier_rev_event(const touch_event_t *evt);

/** @brief Drops a press under way. */
void carrier_rev_cancel(void);

/**
 * @brief What the row shows, as one number: a caller repaints when it moved.
 * @return the number
 */
unsigned carrier_rev_look(void);

/**
 * @brief The tab of a version as last drawn.
 * @param rev OUTBIND_RBMOD_V1 or OUTBIND_RBMOD_V2
 * @return its rectangle, screen coordinates
 */
gfx_rect_t carrier_rev_rect(uint8_t rev);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_CARRIER_REV_H */
