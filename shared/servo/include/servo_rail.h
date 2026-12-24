/**
 * @file
 * @brief The servo's rail while a run drives the servo: the one check LIMIT
 *        RUN (servo_limrun.h) and RUDDER AUTO (servo_rudder_auto.h) hold
 *        every INA3221 window to.
 *
 * A window without the rail voltage, one with a mean under
 * SERVO_LIMRUN_RAIL_MIN_MV and one more than SERVO_LIMRUN_RAIL_DV_MV from
 * the run's first window judged end the run: a servo whose rail went off or
 * moved reads as a free one, or as a bound one.  The reference holds for the
 * whole run, across the programmer's sessions, in which the caller asks
 * nothing.
 *
 * A supply that was switched on may still rise: servo_rail_settle() names a
 * time in which the voltage is neither judged nor taken as the reference.  A
 * window without a reading ends the run in it too.
 *
 * Pure C, no clock of its own; its millisecond clock wraps at 2^32.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "servo_test.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What a run holds of its rail.  Zeroed: no window judged, and the
 *         next one is. */
typedef struct {
    bool     have;       /**< mv holds the first window judged */
    uint16_t mv;         /**< its mean voltage, mV */
    bool     settling;   /**< the voltage is not judged before until_ms */
    uint32_t until_ms;   /**< the end of the settle time, ms */
} servo_rail_t;

/** @brief What a window says of the rail. */
typedef enum {
    SERVO_RAIL_OK = 0,      /**< it holds, or it settles */
    SERVO_RAIL_NO_READING,  /**< the window has no rail voltage */
    SERVO_RAIL_CHANGED,     /**< under 3.0V, or out of the 1.0V band */
} servo_rail_is_t;

/**
 * @brief The voltage is not judged for @p ms from @p now_ms on: the supply
 *        was off and on again before.
 * @param r      The run's rail.
 * @param now_ms Time, ms.
 * @param ms     The settle time, ms.
 */
void servo_rail_settle(servo_rail_t *r, uint32_t now_ms, uint32_t ms);

/**
 * @brief Hold one window to the rail; the first one judged that holds 3.0V
 *        becomes the reference.
 * @param r The run's rail.
 * @param w The window, taken while the run drives the servo.
 * @return what it says.
 */
servo_rail_is_t servo_rail_window(servo_rail_t *r, const servo_test_win_t *w);

#ifdef __cplusplus
}
#endif
