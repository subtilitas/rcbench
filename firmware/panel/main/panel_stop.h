/**
 * @file panel_stop.h
 * @brief panel_stop.c: the reset of a latched STOP (stop_latch.h).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#include "stop_latch.h"

/**
 * @brief The reset of a latched STOP (stop_latch.h); see panel_stop.c.
 *
 * Control task only.
 */
extern stop_latch_t s_stop_latch;

/**
 * @brief The number of the alert ALERT_STOP_HELD that an ARM or an ON refused
 *        while the STOP stands last posted, 0 for none: taken back when the
 *        reset completes (stop_reset_service()).
 *
 * Control task only.
 */
extern uint32_t s_stop_alert;

/**
 * @brief The reset's hold completed (stop_hold_take_reset()).
 *
 * Set by the render loop, taken by the control task; atomic.
 */
extern atomic_bool s_stop_reset_request;

/**
 * @brief When the render loop took the completed hold, now_ms(); stored before
 *        s_stop_reset_request.
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_uint s_stop_reset_ms;

/**
 * @brief Contact breaks counted (stop_touch_watch()); the render loop ends the
 *        reset's hold at each.
 *
 * Written by the control task, read by the render loop and the control task;
 * atomic.
 */
extern atomic_uint s_touch_breaks;

/** @brief The reset's machine at the start: unlatched (stop_latch_init()).
 *         Control task. */
void stop_reset_init(void);

/** @brief One transition of the reset's machine (stop_latch_run()), once a
 *         pass after the stops are served.  Control task.
 *  @param link_up whether the link to the IOmcu answers */
void stop_reset_service(bool link_up);

/** @brief An operator's STOP, applied now: arming_stop_pressed(), with its
 *         time kept for the reset.  Control task only. */
void stop_pressed_here(void);

/** @brief Counts a contact break when the touch controller has gone
 *         unanswered for STOP_LATCH_FRESH_MS (100ms).  Control task, at the
 *         rate touch is judged. */
void stop_touch_watch(void);
