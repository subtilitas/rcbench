/**
 * @file
 * @brief The ramp of a run's moves (servo_ramp.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_ramp.h"

#include <stddef.h>
#include <stdlib.h>

/* us in SERVO_RAMP_MS and 0.001us in a ms are one number: no remainder. */
_Static_assert(SERVO_RAMP_MS == 1000u, "a rate in us is 0.001us a ms");

/**
 * @brief How far the target lies from the pulse last sent.
 * @param r The ramp, its pulse known.
 * @return the way left, 0.001us, signed.
 */
static int32_t left_mus(const servo_ramp_t *r)
{
    return (int32_t)r->to_us * 1000 - r->pos_mus;
}

void servo_ramp_rate(servo_ramp_t *r, uint16_t min_us, uint16_t center_us,
                     uint16_t max_us)
{
    if (r == NULL) {
        return;
    }
    const int below = (int)center_us - (int)min_us;
    const int above = (int)max_us - (int)center_us;
    const int half = below > above ? below : above;
    r->rate_us = half > 0 && half < (int)SERVO_RAMP_US
                     ? (uint16_t)half : (uint16_t)SERVO_RAMP_US;
}

void servo_ramp_at(servo_ramp_t *r, uint16_t us, uint32_t now_ms)
{
    if (r == NULL) {
        return;
    }
    r->known   = true;
    r->due     = false;
    r->moving  = false;
    r->first   = false;
    r->to_us   = us;
    r->pos_mus = (int32_t)us * 1000;
    r->last_ms = now_ms - SERVO_RAMP_TICK_MS;
}

void servo_ramp_to(servo_ramp_t *r, uint16_t us, uint32_t now_ms)
{
    if (r == NULL) {
        return;
    }
    if (!r->due && now_ms - r->last_ms > SERVO_RAMP_TICK_MS) {
        /* At rest: the first pulse of the move is one step, at once.  The
         * time at rest is no time the ramp makes up for. */
        r->last_ms = now_ms - SERVO_RAMP_TICK_MS;
    }
    r->to_us  = us;
    r->first  = r->first || !r->due;
    r->due    = true;
    r->moving = r->known
                && abs(left_mus(r)) > (int32_t)SERVO_RAMP_STEP_US * 1000;
}

void servo_ramp_drop(servo_ramp_t *r)
{
    if (r != NULL) {
        r->known  = false;
        r->due    = false;
        r->moving = false;
        r->first  = false;
    }
}

bool servo_ramp_step(servo_ramp_t *r, uint32_t now_ms, uint16_t *us,
                     bool *arrived)
{
    if (arrived != NULL) {
        *arrived = false;
    }
    if (r == NULL || !r->due) {
        return false;
    }
    if (r->known) {
        uint32_t dt = now_ms - r->last_ms;
        if (dt < SERVO_RAMP_TICK_MS) {
            return false;
        }
        dt = dt > SERVO_RAMP_LATE_MS ? SERVO_RAMP_LATE_MS : dt;
        const uint32_t rate = r->rate_us != 0u ? r->rate_us : SERVO_RAMP_US;
        int32_t most = (int32_t)(rate * dt);
        if (r->first && most < (int32_t)SERVO_RAMP_STEP_US * 1000) {
            most = (int32_t)SERVO_RAMP_STEP_US * 1000;
        }
        const int32_t d = left_mus(r);
        r->pos_mus += d > most ? most : d < -most ? -most : d;
    } else {
        r->known   = true;
        r->pos_mus = (int32_t)r->to_us * 1000;
    }
    r->first   = false;
    r->last_ms = now_ms;
    if (left_mus(r) == 0) {
        r->due = false;
        if (arrived != NULL) {
            *arrived = r->moving;
        }
        r->moving = false;
    }
    if (us != NULL) {
        *us = (uint16_t)(r->pos_mus / 1000);
    }
    return true;
}

bool servo_ramp_moving(const servo_ramp_t *r)
{
    return r != NULL && r->moving;
}
