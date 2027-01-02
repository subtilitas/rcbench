/**
 * @file
 * @brief What the caller tells a limit run beside the meter's windows: the
 *        supply's readings and the angle source's answers, and the ends they
 *        bring (servo_limrun.h, "Protections").
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_limrun_int.h"

/**
 * @brief End the run on a supply that is lost, tripped or off.
 * @param r      Run state.
 * @param s      The reading.
 * @param now_ms Time, ms.
 * @return whether it ended
 */
static bool supply_gone(servo_limrun_t *r, const servo_test_reading_t *s,
                        uint32_t now_ms)
{
    if (!s->online) {
        servo_limrun_abort(r, SERVO_TEST_AB_SUPPLY_LOST, now_ms);
    } else if (r->sup_out && s->trip != 0u) {
        servo_limrun_abort(r, SERVO_TEST_AB_TRIPPED, now_ms);
    } else if (r->sup_out && !s->output) {
        servo_limrun_abort(r, SERVO_TEST_AB_SUPPLY_OFF, now_ms);
    }
    return !servo_limrun_running(r);
}

void servo_limrun_supply(servo_limrun_t *r, const servo_test_reading_t *s,
                         uint32_t now_ms)
{
    if (!servo_limrun_running(r) || s == NULL) {
        return;
    }
    if (r->phase == SERVO_LIMRUN_PH_ASK_SERVO) {
        /* The session is idle and switches nothing: a supply lost, tripped
         * or off since is an error.  A reading from before the ask may be
         * of the session's own off and on. */
        if (r->sup_watch && r->sup_online
            && (int32_t)(s->taken_ms - r->phase_ms) > 0) {
            (void)supply_gone(r, s, now_ms);
        }
        return;
    }
    if (limrun_ask_supply(r, s, now_ms)) {
        return;
    }
    if (servo_limrun_programming(r)) {
        /* The programmer's session, CONNECT to LEAVE: the supply is its
         * (servo_limrun.h).  Before and after it, in SAFE and on the way
         * back to ARMED, the supply is the run's again. */
        return;
    }
    if (!r->sup_watch) {
        /* The supply is watched from its first reading on: answering or
         * not, its set points, and its output on or off.  An output off
         * stays off: a rail fed from elsewhere gets no second supply
         * switched on beside it. */
        r->sup_watch  = true;
        r->sup_online = s->online;
        r->sup_out    = s->online && s->output;
        r->sup_v      = s->set_v;
        r->sup_i      = s->set_i;
        return;
    }
    if (!r->sup_online) {
        if (s->online) {
            /* A supply that did not answer at the start answers now, its
             * output on or off: a later CONNECT would hand it the rail
             * beside the feed the run started on. */
            limrun_abort_why(r, SERVO_LIMRUN_WHY_SUPPLY_CHANGED, now_ms);
        }
        return;
    }
    if (supply_gone(r, s, now_ms)) {
        return;
    }
    if (s->output != r->sup_out
               || s->set_v > r->sup_v + 0.005f || s->set_v < r->sup_v - 0.005f
               || s->set_i > r->sup_i + 0.0005f
               || s->set_i < r->sup_i - 0.0005f) {
        /* Switched on from off, or its set points moved. */
        limrun_abort_why(r, SERVO_LIMRUN_WHY_SUPPLY_CHANGED, now_ms);
    }
}

void servo_limrun_supply_refused(servo_limrun_t *r, bool output_on,
                                 uint32_t now_ms)
{
    if (!servo_limrun_running(r)) {
        return;
    }
    if (r->sup_online && !output_on) {
        /* The supply the run started with, its output gone off: as a
         * reading outside a session reports it. */
        servo_limrun_abort(r, SERVO_TEST_AB_SUPPLY_OFF, now_ms);
    } else {
        limrun_abort_why(r, SERVO_LIMRUN_WHY_SUPPLY_CHANGED, now_ms);
    }
}

void servo_limrun_encoder(servo_limrun_t *r, const servo_test_enc_t *e)
{
    if (!servo_limrun_running(r) || e == NULL || !r->cfg.enc_on
        || r->phase == SERVO_LIMRUN_PH_ASK_END) {
        return;                     /* nothing is measured at an ask */
    }
    /* On the way back nothing is measured any more: the gap is counted and
     * ends nothing. */
    const bool returning = r->phase == SERVO_LIMRUN_PH_RETURN;
    if (!e->valid && !e->no_magnet) {
        if (servo_gap_lost(&r->enc_gap, e->taken_ms) == SERVO_GAP_TOO_SOON
            && !returning) {
            servo_limrun_abort(r, limrun_src_abort(r, true), e->taken_ms);
        }
    } else if (servo_gap_back(&r->enc_gap, e->taken_ms)
                   == SERVO_GAP_TOO_LONG
               && !returning) {
        servo_limrun_abort(r, limrun_src_abort(r, false), e->taken_ms);
    }
}
