/**
 * @file
 * @brief The servo's rail while a run drives the servo: see servo_rail.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_rail.h"

#include <stdlib.h>

#include "servo_limrun.h"

void servo_rail_settle(servo_rail_t *r, uint32_t now_ms, uint32_t ms)
{
    r->settling = true;
    r->until_ms = now_ms + ms;
}

servo_rail_is_t servo_rail_window(servo_rail_t *r, const servo_test_win_t *w)
{
    if (!w->voltage) {
        return SERVO_RAIL_NO_READING;
    }
    if (r->settling) {
        if ((int32_t)(w->taken_ms - r->until_ms) < 0) {
            return SERVO_RAIL_OK;
        }
        r->settling = false;
    }
    if (w->mean_mv < SERVO_LIMRUN_RAIL_MIN_MV) {
        return SERVO_RAIL_CHANGED;
    }
    if (!r->have) {
        r->have = true;
        r->mv   = w->mean_mv;
        return SERVO_RAIL_OK;
    }
    return abs((int)w->mean_mv - (int)r->mv) > SERVO_LIMRUN_RAIL_DV_MV
               ? SERVO_RAIL_CHANGED : SERVO_RAIL_OK;
}
