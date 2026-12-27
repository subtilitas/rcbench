/**
 * @file
 * @brief FINE CENTER in LIMIT RUN's shell: servo_fine.h's states as the
 *        run's phases, its asks as the run's.
 *
 * The shell keeps what every run needs (servo_limrun.h, "Protections"): the
 * highest current, the meter's silence, the rail, the supply, STOP and what
 * else the caller ends a run for.  Every end asks SAFE and the supply off at
 * once, a session under way included: nothing of it is waited for, so no
 * LEAVE switches the supply on again.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_limrun_int.h"

#include <string.h>

/** @brief The run's phase as the state of servo_fine.h has it.
 *  @param r Run state.  @param now_ms Time, ms. */
static void follow(servo_limrun_t *r, uint32_t now_ms)
{
    static const uint8_t k_phase[] = {
        [SERVO_FINE_ARM]     = SERVO_LIMRUN_PH_ARM,
        [SERVO_FINE_CENTER]  = SERVO_LIMRUN_PH_CENTER,
        [SERVO_FINE_HOLD]    = SERVO_LIMRUN_PH_HOLD,
        [SERVO_FINE_SAFE]    = SERVO_LIMRUN_PH_SAFE,
        [SERVO_FINE_CONNECT] = SERVO_LIMRUN_PH_CONNECT,
        [SERVO_FINE_WRITE]   = SERVO_LIMRUN_PH_WRITE,
        [SERVO_FINE_LEAVE]   = SERVO_LIMRUN_PH_LEAVE,
        [SERVO_FINE_CHECK]   = SERVO_LIMRUN_PH_HOLD,
    };
    const servo_limrun_phase_t ph = (servo_limrun_phase_t)k_phase[r->fine.state];
    bool armed = false;
    if (ph != r->phase) {
        r->phase      = ph;
        r->phase_ms   = now_ms;
        r->safe_asked = ph == SERVO_LIMRUN_PH_SAFE;
        if (ph == SERVO_LIMRUN_PH_CENTER) {
            /* An ARM puts the pulse at PULSE CENTER. */
            servo_ramp_at(&r->ramp, r->cfg.center_us, now_ms);
            armed = true;
        }
    }
    const uint16_t us = servo_fine_pulse(&r->fine);
    if (servo_fine_driven(&r->fine) && ph != SERVO_LIMRUN_PH_ARM
        && (armed || us != r->cmd_us)) {
        /* After an ARM the position goes out whatever was sent before it:
         * the ARM ended the one the panel's link says again. */
        limrun_go(r, us, now_ms);
    }
}

/** @brief What servo_fine.h ended by, as the run's end.
 *  @param r Run state, its fine run over.  @param now_ms Time, ms. */
static void over(servo_limrun_t *r, uint32_t now_ms)
{
    switch ((servo_fine_end_t)r->fine.end) {
    case SERVO_FINE_END_STRAIGHT:
        limrun_found(r, now_ms);
        break;
    case SERVO_FINE_END_IDLE:
        servo_limrun_abort(r, SERVO_TEST_AB_NO_ANSWER, now_ms);
        break;
    case SERVO_FINE_END_PULSE:
        servo_limrun_abort(r, SERVO_TEST_AB_LINK, now_ms);
        break;
    case SERVO_FINE_END_PUSH:
        limrun_abort_why(r, SERVO_LIMRUN_WHY_STALL, now_ms);
        break;
    case SERVO_FINE_END_BENCH:
        limrun_abort_why(r, SERVO_LIMRUN_WHY_BENCH, now_ms);
        break;
    case SERVO_FINE_END_REST:
        limrun_abort_why(r, SERVO_LIMRUN_WHY_NOT_AT_REST, now_ms);
        break;
    case SERVO_FINE_END_CONNECT:
        limrun_abort_why(r, SERVO_LIMRUN_WHY_NOT_KST, now_ms);
        break;
    case SERVO_FINE_END_RANGE:
        limrun_abort_why(r, SERVO_LIMRUN_WHY_NEW_CENTER, now_ms);
        break;
    case SERVO_FINE_END_WRITE:
        limrun_abort_why(r, SERVO_LIMRUN_WHY_WRITE, now_ms);
        break;
    default:
        limrun_abort_why(r, SERVO_LIMRUN_WHY_PROG, now_ms);
        break;
    }
}

/** @brief After anything that moved servo_fine.h on: its asks, its phase or
 *         its end.  @param r Run state.  @param now_ms Time, ms. */
static void after(servo_limrun_t *r, uint32_t now_ms)
{
    if (!servo_fine_running(&r->fine)) {
        over(r, now_ms);
        return;
    }
    const servo_fine_do_t d = r->fine.pend;
    memset(&r->fine.pend, 0, sizeof(r->fine.pend));
    r->pend.arm     = r->pend.arm || d.arm;
    r->pend.disarm  = r->pend.disarm || d.safe;
    r->pend.connect = r->pend.connect || d.connect;
    r->pend.leave   = r->pend.leave || d.leave;
    if (d.write) {
        r->pend.center     = true;
        r->pend.center_dus = d.dus;
    }
    follow(r, now_ms);
}

/** @brief Whether the run is a FINE CENTER under way.
 *  @param r Run state.
 *  @return true when the run is a FINE CENTER under way */
static bool fine_runs(const servo_limrun_t *r)
{
    return servo_limrun_running(r) && r->cfg.fine;
}

void limrun_fine_start(servo_limrun_t *r, uint32_t now_ms)
{
    const servo_fine_in_t armed = { .armed = true };
    (void)servo_fine_start(&r->fine, r->cfg.center_us,
                           (servo_fine_sign_t)r->cfg.fine_sign, now_ms);
    /* The start's steps armed the bench: nothing to ask. */
    servo_fine_tick(&r->fine, &armed, now_ms);
    memset(&r->fine.pend, 0, sizeof(r->fine.pend));
    limrun_go(r, r->cfg.center_us, now_ms);
    r->phase    = SERVO_LIMRUN_PH_CENTER;
    r->phase_ms = now_ms;
}

void limrun_fine_step(servo_limrun_t *r, uint32_t now_ms,
                      const servo_limrun_in_t *in)
{
    const servo_fine_state_t st = (servo_fine_state_t)r->fine.state;
    const servo_fine_in_t f = {
        /* On the way to SAFE only a bench that reads SAFE is. */
        .armed = st == SERVO_FINE_SAFE ? !in->safe : in->live,
        .ack_age_ms = in->ack_age_ms,
    };
    if (!f.armed && (st == SERVO_FINE_CENTER || st == SERVO_FINE_HOLD
                     || st == SERVO_FINE_CHECK)) {
        servo_limrun_abort(r, SERVO_TEST_AB_DISARMED, now_ms);
        return;
    }
    servo_fine_tick(&r->fine, &f, now_ms);
    after(r, now_ms);
}

void limrun_fine_window(servo_limrun_t *r, const servo_test_win_t *w)
{
    servo_fine_window(&r->fine, w);
    after(r, w->taken_ms);
}

void limrun_fine_left(servo_limrun_t *r, uint32_t now_ms)
{
    servo_fine_left(&r->fine, true, now_ms);
    after(r, now_ms);
}

void limrun_fine_over(servo_limrun_t *r)
{
    servo_fine_stop(&r->fine, SERVO_FINE_END_ERROR);
    memset(&r->fine.pend, 0, sizeof(r->fine.pend));
}

/* ----------------------------------------------------------- the caller's */

const servo_fine_t *servo_limrun_fine(const servo_limrun_t *r)
{
    return r != NULL && r->cfg.fine ? &r->fine : NULL;
}

bool servo_limrun_fine_do(servo_limrun_t *r, servo_fine_ask_t ask,
                          uint32_t now_ms)
{
    bool did = false;
    if (!fine_runs(r)) {
        return false;
    }
    switch (ask) {
    case SERVO_FINE_ASK_DOWN:
    case SERVO_FINE_ASK_UP:
        did = servo_fine_key(&r->fine, ask == SERVO_FINE_ASK_UP, now_ms);
        break;
    case SERVO_FINE_ASK_ZERO:     did = servo_fine_zero(&r->fine, now_ms); break;
    case SERVO_FINE_ASK_WRITE:    did = servo_fine_write(&r->fine, now_ms); break;
    case SERVO_FINE_ASK_ADJUST:   did = servo_fine_adjust(&r->fine, now_ms); break;
    case SERVO_FINE_ASK_BACK:     did = servo_fine_back(&r->fine, now_ms); break;
    case SERVO_FINE_ASK_STRAIGHT: did = servo_fine_straight(&r->fine); break;
    default:
        servo_fine_touch(&r->fine, now_ms);
        return true;
    }
    after(r, now_ms);
    return did;
}

void servo_limrun_fine_read(servo_limrun_t *r, const uint16_t pulse_dus[3],
                            uint32_t now_ms)
{
    servo_fine_read_t now;
    if (!fine_runs(r)) {
        return;
    }
    if (pulse_dus != NULL) {
        now.neutral_dus = pulse_dus[SERVO_LIMRUN_P_NEUTRAL];
        now.lower_dus   = pulse_dus[SERVO_LIMRUN_P_LOWER];
        now.upper_dus   = pulse_dus[SERVO_LIMRUN_P_UPPER];
    }
    const servo_fine_read_t *is = pulse_dus != NULL ? &now : NULL;
    if (r->fine.state == (uint8_t)SERVO_FINE_CONNECT) {
        servo_fine_connected(&r->fine, is, now_ms);
    } else {
        servo_fine_written(&r->fine, is, now_ms);
    }
    after(r, now_ms);
}

void servo_limrun_fine_refused(servo_limrun_t *r)
{
    if (fine_runs(r)) {
        servo_fine_refused(&r->fine);
    }
}
