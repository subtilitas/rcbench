/**
 * @file
 * @brief The test seam of analyser_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "analyser_screen.h"

/**
 * @brief Drops the screen's cached chrome in every framebuffer: the next frame
 *        of each repaints the whole screen.
 */
void analyser_invalidate(void);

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

/**
 * @brief The line counters RAW DATA shows; LINE ERR is the sum of
 *        parity, framing, lost and dropped.  All 0 after a bus change.
 * @param out Takes the counters; NULL does nothing.
 */
void analyser_screen_line(analyser_line_t *out);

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
