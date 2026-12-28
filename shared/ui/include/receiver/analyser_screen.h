/**
 * @file
 * @brief The RECEIVER screen: what a receiver is actually sending.  The
 *        code keeps the name analyser; the screen's title and tile are
 *        RECEIVER.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "rx_link.h"
#include "sbus.h"
#include "ui_screen.h"

/** @brief The left card's panes, in the tabs' order. */
typedef enum {
    ANALYSER_PANE_CHANNELS = 0, /**< the sixteen lanes */
    ANALYSER_PANE_RAW,          /**< the last frame's bytes */
    ANALYSER_PANE_MAP,          /**< the outputs and the channel of each */
    ANALYSER_PANE_COUNT,        /**< how many */
} analyser_pane_t;

/**
 * @brief The RECEIVER screen.
 * @return The screen.
 */
const ui_screen_t *analyser_screen(void);

/**
 * @brief Takes what the control task's receiver link reports (rx_link.h):
 *        the state of the line, each new frame, the counters.  Call it from
 *        the render loop with the snapshot's copy.
 *
 * @param feed What rx_link_feed() filled; NULL is ignored.
 */
void analyser_screen_feed(const rx_link_feed_t *feed);

/** @brief The line counters RAW DATA shows, as the IOmcu reports them. */
typedef struct {
    uint32_t bytes;    /**< bytes received since the OPEN                  */
    uint32_t bursts;   /**< bursts started since the OPEN, to 65535        */
    uint32_t parity;   /**< bytes with a parity error, to 65535            */
    uint32_t framing;  /**< bytes with a low stop bit, to 65535            */
    uint32_t lost;     /**< losses on the line, to 65535                   */
    uint32_t dropped;  /**< records the IOmcu's queue did not hold, to 65535 */
} analyser_line_t;

/** @brief Where RAW DATA draws each block, body px: the rectangles do not
 *         overlap and lie inside the card.  A block that is not drawn is
 *         0 x 0. */
typedef struct {
    gfx_rect_t card;     /**< the left card inside its border             */
    gfx_rect_t label;    /**< LAST FRAME                                   */
    gfx_rect_t grid;     /**< the bytes, on PPM the sync, the mark and the
                              slots' widths, or "No data decoded yet."     */
    gfx_rect_t list;     /**< the pass-through's outputs                   */
    gfx_rect_t lines[4]; /**< the byte count (on PPM the channel count and
                              the frame's length), the decoder's counters,
                              and two lines of line counters               */
    gfx_rect_t box;      /**< the supply box, which clears its area
                              whether the board has it or not             */
} analyser_raw_layout_t;

