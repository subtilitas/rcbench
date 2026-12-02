/**
 * @file node_strip.h
 * @brief The display node's LED strip: 28 WS2812B on IO44 (rpn's J403),
 *        G, R, B order, 800kHz.  This file is the strip's only way out:
 *        every frame goes through node_strip_show()'s body, which caps it.
 *
 * That body (node_strip.c's show(), which the update and `strip white`
 * use too) copies the frame, runs ls_limit() (the 0.80A cap on the final
 * bytes, then its check) and ls_check() again on the copy, and hands only
 * that copy to the hardware (node_strip_hw.h).  A frame the
 * check refuses goes out all off.  No other function in the firmware calls
 * the hardware's send (test/tools/test_strip_seam.py holds that).
 *
 * The update (node_strip_tick(), every NL_TICK_MS, 40ms: 25 updates a
 * second, decision D3):
 * - POWER, TEMPERATURE: a frame from ls_build() through node_strip_show();
 *   TEMPERATURE without a sensor reading is all off.
 * - OFF: one all-off frame (none when the last frame sent was all off),
 *   then the hardware stops: the RMT (Remote Control Transceiver) channel
 *   is deleted and IO44 is an input with its pull-down.  The channel stops
 *   only after an all-off frame went out: a failed one, the start's
 *   included, is tried again every tick (40ms) while LIGHT stays OFF,
 *   without a limit; each try counts in the figures' fails.
 * - `strip white` (node_strip_white()): full white for NS_WHITE_MS in any
 *   mode, through the same capped path, for the board check of the strip's
 *   draw.
 *
 * Before the node sleeps, switches off or restarts, node_strip_quiesce()
 * sends an all-off frame, waits for it, and lets IO44 go.
 *
 * node_strip_begin() sets the hardware up and sends one all-off frame at
 * start, in every mode: a reset of the ESP32-S3 leaves the strip lit with
 * its last frame as long as its 5V stays.
 *
 * The strip is no output of the bench: it stays as set while a panel is
 * linked and ARMED, and takes no part in STOP (decision D15).
 *
 * Pure C over node_strip_hw.h, under the host suite (test_node_strip,
 * with a recording fake of the hardware); node_strip_rmt.c is the
 * hardware.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ledstrip.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief `strip white`'s length, ms. */
#define NS_WHITE_MS 10000u
/** @brief All-off frames node_strip_quiesce() tries before it lets go. */
#define NS_DOWN_TRIES 3u

/** @brief What the console's `strip` prints. */
typedef struct {
    ls_mode_t mode;    /**< the mode of the last update */
    int       share;   /**< its share, 0 to 255; -1 dark */
    uint32_t  est_ua;  /**< the last frame sent: its estimate, µA */
    ls_cap_t  cap;     /**< the last frame sent: what the cap did */
    uint32_t  shows;   /**< frames sent since the start */
    uint32_t  fails;   /**< frames the hardware did not take */
    bool      white;   /**< `strip white` runs */
    bool      hw_on;   /**< the RMT channel holds IO44 */
    bool      down;    /**< node_strip_quiesce() ran: nothing more goes out */
} node_strip_stats_t;

/**
 * @brief The start: the figures cleared, the hardware set up, one all-off
 *        frame.
 * @return true when the frame went out.
 */
bool node_strip_begin(void);

/**
 * @brief Send one frame, capped: the only way bytes reach the strip.
 * @param grb The frame, 3 bytes a LED, G, R, B; NULL sends all off.
 * @param n   LEDs in @p grb, 0 to LS_N; LEDs past @p n are off.  More
 *            than LS_N sends all off.
 * @return true when the hardware took the frame.
 */
bool node_strip_show(const uint8_t *grb, size_t n);

/**
 * @brief One update of the strip.
 * @param light  NST_LIGHT_* in force.
 * @param in     The inputs (nl_input()); NULL counts as no input.
 * @param now_ms The clock, ms.
 */
void node_strip_tick(uint8_t light, const ls_input_t *in, uint32_t now_ms);

/**
 * @brief Full white for NS_WHITE_MS from @p now_ms, capped like any frame.
 * @param now_ms The clock, ms.
 */
void node_strip_white(uint32_t now_ms);

/**
 * @brief Dark and quiet before the node sleeps, switches off or restarts:
 *        an all-off frame and the wait until it went out, up to
 *        NS_DOWN_TRIES times; then the channel stops and IO44 is an input
 *        with its pull-down.  From then on no update, `strip white` or
 *        node_strip_show() sends anything until node_strip_begin().  A
 *        strip that is dark and already let go gets no frame.
 * @return true when an all-off frame went out (or none was needed); false
 *         when every try failed: the strip may keep its last frame while
 *         its 5V stays.  The channel stops either way.
 */
bool node_strip_quiesce(void);

/**
 * @brief The figures the console's `strip` prints.
 * @param st Receives them; NULL does nothing.
 */
void node_strip_stats(node_strip_stats_t *st);

#ifdef __cplusplus
}
#endif
