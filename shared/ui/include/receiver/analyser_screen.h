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
 * @brief Drops the screen's cached chrome in every framebuffer: the next frame
 *        of each repaints the whole screen.
 */
void analyser_invalidate(void);

/**
 * @brief The RECEIVER screen.
 * @return The screen.
 */
const ui_screen_t *analyser_screen(void);

/**
 * @brief A decoded frame, with the decoder's own counters and the bytes it
 *        came from -- the raw view is not a separate capture, it is this
 *        same frame.
 * @param frame   The frame; NULL does nothing.
 * @param dec     The decoder after it; NULL does nothing.
 * @param raw     Its bytes, or NULL to keep the last.
 * @param raw_len Their count; at most SBUS_FRAME_BYTES are kept.
 * @param now_ms  Its arrival, ms.
 */
void analyser_screen_push(const sbus_frame_t *frame,
                          const sbus_decoder_t *dec,
                          const uint8_t *raw, unsigned raw_len,
                          uint32_t now_ms);

/**
 * @brief No frame has arrived for long enough that the link is presumed
 *        dead.  The first call after a frame puts one gap sample into every
 *        lane and ends the rate's window.
 * @param now_ms The time, ms.
 */
void analyser_screen_silent(uint32_t now_ms);

/**
 * @brief Takes what the control task's receiver link reports (rx_link.h):
 *        the state of the line, each new frame, the counters.  Call it from
 *        the render loop with the snapshot's copy.
 *
 * @param feed What rx_link_feed() filled; NULL is ignored.
 */
void analyser_screen_feed(const rx_link_feed_t *feed);

/**
 * @brief The frame rate RATE shows: the frames of a window of at least
 *        1000ms divided by the window's length, rounded to 1Hz.  The window
 *        starts at the first frame and at the first frame after a silence.
 * @param hz Takes the rate, Hz; 0 while none is known; may be NULL.
 * @return false until a window has closed since the last silence: RATE
 *         shows `---`.
 */
bool analyser_screen_rate(unsigned *hz);

/**
 * @brief The decoder counters the screen shows: its frames, resynchronised
 *        bytes and bad tails.
 * @param out Takes the counters; NULL does nothing.
 */
void analyser_screen_stats(rxbus_stats_t *out);

/** @brief The line counters RAW DATA shows, as the IOmcu reports them. */
typedef struct {
    uint32_t bytes;    /**< bytes received since the OPEN                  */
    uint32_t bursts;   /**< bursts started since the OPEN, to 65535        */
    uint32_t parity;   /**< bytes with a parity error, to 65535            */
    uint32_t framing;  /**< bytes with a low stop bit, to 65535            */
    uint32_t lost;     /**< losses on the line, to 65535                   */
    uint32_t dropped;  /**< records the IOmcu's queue did not hold, to 65535 */
} analyser_line_t;

/**
 * @brief The line counters RAW DATA shows; LINE ERR is the sum of
 *        parity, framing, lost and dropped.  All 0 after a bus change.
 * @param out Takes the counters; NULL does nothing.
 */
void analyser_screen_line(analyser_line_t *out);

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

/**
 * @brief The blocks of RAW DATA.  The widths are those of the widest text
 *        each line can read in the language shown, every count at its
 *        largest.
 * @param bus     The bus shown.
 * @param raw_len The frame's bytes; more than RXBUS_RAW_MAX count as that.
 *                On PPM (rxbus_raw_widths()) 5 + 2 * n for n slots; a frame
 *                of fewer than 5 bytes is drawn as none.
 * @param have    Whether a frame is held.
 * @param n_out   The mapped pass-through outputs, 0 to 16.
 * @param out     Takes the blocks; NULL does nothing.
 */
void analyser_screen_raw_layout(rxbus_id_t bus, unsigned raw_len, bool have,
                                unsigned n_out, analyser_raw_layout_t *out);

/**
 * @brief Whether a frame is held and how many bytes of it the raw view has.
 * @param raw_len Takes the byte count; may be NULL.
 * @return true after a frame was taken, until the bus changes.
 */
bool analyser_screen_have(unsigned *raw_len);

/**
 * @brief The lines a state's line takes on the state card, in the 12 x 24
 *        face broken after a space; the card shows three.
 * @param why The line, as the screen shows it.
 * @return The lines, 0 for NULL or an empty line.
 */
int analyser_screen_why_lines(const char *why);
