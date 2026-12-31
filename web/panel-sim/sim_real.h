/**
 * @file
 * @brief What the browser simulator cannot run: the requests that go to a
 *        part only a real RCbench has, counted so the page can say so beside
 *        the panel ("This needs a real RCbench.").
 *
 * It takes the requests the panel's firmware hands to its tasks and nothing
 * else: MOTOR & ESC's ARM (refused back to the screen, as the panel's bench
 * refuses one), the SERVO NODE's requests and commands, the KST and HITEC
 * programmers' commands, a TEST run's report for the card and the 2s hold
 * of ARM or ARM + START on SWEEP and LIMIT RUN, and Demo mode, which would
 * take the watermark off.  The panel's drawing is not touched.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>

#include "touch_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief A touch event as the router takes it, for the footer's hold.
 * @param evt    the event, in panel pixels
 * @param now_ms the clock, ms
 */
void sim_real_touch(const touch_event_t *evt, uint32_t now_ms);

/** @brief A touch event was lost: the footer's hold is dropped. */
void sim_real_touch_lost(void);

/** @brief Something else was tried that needs a real RCbench. */
void sim_real_tried(void);

/**
 * @brief Once a frame, after the touches: takes the requests the panel's
 *        tasks would take and counts the ones a real RCbench answers.
 * @param now_ms the clock, ms
 * @param route  the screen on top, sim_route_now()'s name
 */
void sim_real_frame(uint32_t now_ms, const char *route);

/**
 * @brief How many times something was tried that needs a real RCbench;
 *        the page shows its line while the count moves.
 * @return the count since sim_init()
 */
uint32_t sim_real_count(void);

#ifdef __cplusplus
}
#endif
