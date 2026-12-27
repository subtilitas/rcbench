/**
 * @file
 * @brief The limit run's steps with the programmer: the servo read, the
 *        comparison's ask, each write and its read-back, LEAVE, and what
 *        each of them ends on.  The run is servo_limrun.c's.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_limrun.h"

#include <stdio.h>
#include <string.h>

#include "servo_limrun_int.h"

void servo_limrun_backup(servo_limrun_t *r, const char *name)
{
    if (r != NULL && r->read_once && name != NULL && name[0] != '\0') {
        snprintf(r->servo.backup, sizeof(r->servo.backup), "%s", name);
    }
}

/**
 * @brief Ask the programmer for LEAVE.
 *
 * @param r      Run state.
 * @param now_ms Time, ms.
 */
static void ask_leave(servo_limrun_t *r, uint32_t now_ms)
{
    r->phase    = SERVO_LIMRUN_PH_LEAVE;
    r->phase_ms = now_ms;
    r->pend.leave = true;
}

/**
 * @brief NEUTRAL between PULSE LOWER and PULSE UPPER.
 *
 * @param p Pulses indexed by SERVO_LIMRUN_P_NEUTRAL, _P_LOWER and _P_UPPER, 0.1
 *        us.
 * @return true when PULSE LOWER < NEUTRAL < PULSE UPPER.
 */
static bool pulses_ordered(const uint16_t *p)
{
    return p[SERVO_LIMRUN_P_LOWER] < p[SERVO_LIMRUN_P_NEUTRAL]
        && p[SERVO_LIMRUN_P_NEUTRAL] < p[SERVO_LIMRUN_P_UPPER];
}

/**
 * @brief The read session's pulses stand: the search's ends, within the bench's
 *        PULSE MIN and PULSE MAX, and the port given back.  The bench stays
 *        SAFE where they are not.
 *
 * @param r      Run state.
 * @param now_ms Time, ms.
 */
static void read_done(servo_limrun_t *r, uint32_t now_ms)
{
    const uint16_t *p = r->pulse_now;
    if (!pulses_ordered(p)) {
        limrun_fail(r, SERVO_LIMRUN_WHY_NEUTRAL, now_ms);
        return;
    }
    if ((uint32_t)p[SERVO_LIMRUN_P_LOWER] < (uint32_t)r->cfg.min_us * 10u
        || (uint32_t)p[SERVO_LIMRUN_P_UPPER] > (uint32_t)r->cfg.max_us * 10u) {
        limrun_fail(r, SERVO_LIMRUN_WHY_RANGE, now_ms);
        return;
    }
    limrun_search_span(r);
    ask_leave(r, now_ms);
}

/**
 * @brief The servo is read and is the one the run is for: the pulse write of
 *        SERVO PULSES, or the read session's end.
 *
 * @param r      Run state.
 * @param now_ms Time, ms.
 */
static void read_on(servo_limrun_t *r, uint32_t now_ms)
{
    if (r->cfg.set_pulses
        && (r->pulse_now[SERVO_LIMRUN_P_LOWER] != SERVO_LIMRUN_STD_LOWER_DUS
            || r->pulse_now[SERVO_LIMRUN_P_UPPER]
                   != SERVO_LIMRUN_STD_UPPER_DUS)) {
        /* SERVO PULSES 1000-2000: the pulse write before anything moves. */
        r->pulse_op = true;
        r->phase    = SERVO_LIMRUN_PH_WRITE;
        r->phase_ms = now_ms;
        r->pend.pulses = true;
        r->pend.pulse_dus[0] = SERVO_LIMRUN_STD_LOWER_DUS;
        r->pend.pulse_dus[1] = SERVO_LIMRUN_STD_UPPER_DUS;
        return;
    }
    read_done(r, now_ms);
}

/**
 * @brief The first CONNECT: the servo as it is, held against the one expected
 *        where the run is to write (servo_ask.h).
 *
 * @param r      Run state.
 * @param sv     Servo as the programmer read it.
 * @param now_ms Time, ms.
 */
static void first_read(servo_limrun_t *r, const servo_limrun_servo_t *sv,
                       uint32_t now_ms)
{
    if (!sv->ok || sv->lo_raw > sv->hi_raw
        || sv->angle[0] < sv->lo_raw || sv->angle[1] < sv->lo_raw) {
        /* No servo, or values the hard rules do not take. */
        limrun_fail(r, limrun_not_servo(r->cfg.family), now_ms);
        return;
    }
    r->read_once = true;
    r->servo     = *sv;
    r->cur[0]    = sv->angle[0];
    r->cur[1]    = sv->angle[1];
    memcpy(r->pulse_now, sv->pulse_dus, sizeof(r->pulse_now));
    if (!pulses_ordered(r->pulse_now)) {
        limrun_fail(r, SERVO_LIMRUN_WHY_NEUTRAL, now_ms);
        return;
    }
    servo_ask_cfg_t c = r->cfg.ask;
    c.compare = c.compare && (r->cfg.program || r->cfg.set_pulses);
    if (servo_ask_servo(&r->ask, &c, r->cfg.servo_id, &sv->ident, now_ms)) {
        r->phase    = SERVO_LIMRUN_PH_ASK_SERVO;
        r->phase_ms = now_ms;
        return;
    }
    read_on(r, now_ms);
}

bool servo_limrun_answer(servo_limrun_t *r, servo_ask_kind_t kind, bool go_on,
                         uint32_t now_ms)
{
    if (!servo_limrun_running(r) || kind == SERVO_ASK_NONE
        || kind == SERVO_ASK_END || r->ask.kind != (uint8_t)kind) {
        return false;
    }
    r->ask.kind = (uint8_t)SERVO_ASK_NONE;
    if (!go_on) {
        servo_limrun_abort(r, SERVO_TEST_AB_DECLINED, now_ms);
    } else if (kind == SERVO_ASK_MOVE) {
        limrun_begin_run(r, now_ms);
    } else {
        read_on(r, now_ms);
    }
    return true;
}

void servo_limrun_connected(servo_limrun_t *r, const servo_limrun_servo_t *sv,
                       uint32_t now_ms)
{
    if (!servo_limrun_running(r) || r->phase != SERVO_LIMRUN_PH_CONNECT
        || sv == NULL) {
        return;
    }
    ++r->sessions;
    r->own_off = false;             /* the session's supply from here */
    if (!r->read_once) {
        first_read(r, sv, now_ms);
        return;
    }
    if (!sv->ok) {
        limrun_abort_why(r, SERVO_LIMRUN_WHY_PROG, now_ms);
        return;
    }
    const char *was = r->servo.ident.unit, *is = sv->ident.unit;
    if ((was[0] != '\0' && is[0] != '\0' && strcmp(was, is) != 0)
        || sv->angle[0] != r->cur[0] || sv->angle[1] != r->cur[1]
        || sv->type != r->servo.type || sv->reversion != r->servo.reversion
        || sv->lo_raw != r->servo.lo_raw || sv->hi_raw != r->servo.hi_raw
        || memcmp(sv->pulse_dus, r->pulse_now, sizeof(r->pulse_now)) != 0) {
        /* Another servo, or one set otherwise: the side each register
         * limits and the values held before the run are not its. */
        limrun_abort_why(r, SERVO_LIMRUN_WHY_OTHER_VALUES, now_ms);
        return;
    }
    uint16_t want[2];
    int8_t search = -1;
    limrun_plan(r, want, &search);
    r->probe_side = search;
    if (limrun_changes(r, want) == 0u) {
        ask_leave(r, now_ms);
        return;
    }
    if (r->writes + limrun_changes(r, want) > SERVO_LIMRUN_WRITES_MAX) {
        limrun_fail(r, SERVO_LIMRUN_WHY_WRITE_CAP, now_ms);
        return;
    }
    r->want[0]  = want[0];
    r->want[1]  = want[1];
    r->pulse_op = false;
    r->phase    = SERVO_LIMRUN_PH_WRITE;
    r->phase_ms = now_ms;
    r->pend.write    = true;
    r->pend.angle[0] = want[0];
    r->pend.angle[1] = want[1];
}

/**
 * @brief Record whether any value differs from the servo own.
 *
 * @param r Run state.
 */
static void mark_programmed(servo_limrun_t *r)
{
    r->programmed = r->cur[0] != r->servo.angle[0]
                    || r->cur[1] != r->servo.angle[1]
                    || memcmp(r->pulse_now, r->servo.pulse_dus,
                              sizeof(r->pulse_now)) != 0;
}

/**
 * @brief A write that failed once sent -- no answer, or one the programmer did
 *        not take: part of it may have landed, so the servo's values count as
 *        changed and RESTORE is offered.  A write refused before it was sent is
 *        servo_limrun_refused()'s.
 *
 * @param r      Run state.
 * @param now_ms Time, ms.
 */
static void sent_failed(servo_limrun_t *r, uint32_t now_ms)
{
    r->in_flight = false;
    r->sent_last = !r->pulse_op;
    r->write_ops += 1u;
    r->programmed = true;
    limrun_abort_why(r, SERVO_LIMRUN_WHY_WRITE, now_ms);
}

void servo_limrun_written(servo_limrun_t *r, bool ok, const uint16_t *angle,
                          uint32_t now_ms)
{
    if (!servo_limrun_running(r) || r->phase != SERVO_LIMRUN_PH_WRITE
        || r->pulse_op) {
        return;
    }
    if (!ok || angle == NULL) {
        sent_failed(r, now_ms);
        return;
    }
    r->in_flight = false;
    const unsigned n = limrun_changes(r, r->want);
    r->writes    += n;
    r->write_ops += 1u;
    r->cur[0] = angle[0];
    r->cur[1] = angle[1];
    mark_programmed(r);
    if (angle[0] != r->want[0] || angle[1] != r->want[1]) {
        limrun_abort_why(r, SERVO_LIMRUN_WHY_OTHER_VALUES, now_ms);
        return;
    }
    /* The values are in: each side's stage moves on. */
    for (uint8_t s = 0; s < 2u; ++s) {
        if (!r->mapped && s != r->map_side) {
            continue;
        }
        if (r->stage[s] == ST_OVERSET) {
            r->stage[s] = ST_OVERSET_SEARCH;
        } else if (r->stage[s] == ST_FINAL) {
            r->stage[s] = ST_DONE;
        }
    }
    ask_leave(r, now_ms);
}

void servo_limrun_pulsed(servo_limrun_t *r, bool ok,
                         const uint16_t *pulse_dus, uint32_t now_ms)
{
    if (!servo_limrun_running(r) || r->phase != SERVO_LIMRUN_PH_WRITE
        || !r->pulse_op) {
        return;
    }
    if (!ok || pulse_dus == NULL) {
        sent_failed(r, now_ms);
        return;
    }
    r->in_flight = false;
    r->writes += (unsigned)(pulse_dus[SERVO_LIMRUN_P_LOWER]
                            != r->pulse_now[SERVO_LIMRUN_P_LOWER])
                 + (unsigned)(pulse_dus[SERVO_LIMRUN_P_UPPER]
                              != r->pulse_now[SERVO_LIMRUN_P_UPPER]);
    r->write_ops += 1u;
    memcpy(r->pulse_now, pulse_dus, sizeof(r->pulse_now));
    mark_programmed(r);
    r->pulse_op = false;
    if (pulse_dus[SERVO_LIMRUN_P_LOWER] != SERVO_LIMRUN_STD_LOWER_DUS
        || pulse_dus[SERVO_LIMRUN_P_UPPER] != SERVO_LIMRUN_STD_UPPER_DUS) {
        limrun_abort_why(r, SERVO_LIMRUN_WHY_OTHER_VALUES, now_ms);
        return;
    }
    r->pulses_landed = true;
    read_done(r, now_ms);
}

void servo_limrun_left(servo_limrun_t *r, bool ok, uint32_t now_ms)
{
    if (!servo_limrun_running(r) || r->phase != SERVO_LIMRUN_PH_LEAVE) {
        return;
    }
    if (!ok) {
        limrun_abort_why(r, SERVO_LIMRUN_WHY_PROG, now_ms);
        return;
    }
    if (r->cfg.fine) {
        limrun_fine_left(r, now_ms);
        return;
    }
    if (r->ask.again) {
        /* No servo answered as the family before: the next one. */
        r->ask.again    = false;
        r->cfg.family   = r->cfg.ask.more[r->ask.more_at++];
        r->phase        = SERVO_LIMRUN_PH_CONNECT;
        r->phase_ms     = now_ms;
        r->pend.connect = true;
        return;
    }
    r->phase    = SERVO_LIMRUN_PH_ARM;
    r->phase_ms = now_ms;
    r->pend.arm = true;
}

void servo_limrun_refused(servo_limrun_t *r, uint32_t now_ms)
{
    if (!servo_limrun_running(r)) {
        return;
    }
    r->in_flight = false;           /* refused before it was sent */
    if (r->phase == SERVO_LIMRUN_PH_WRITE) {
        limrun_abort_why(r, SERVO_LIMRUN_WHY_WRITE, now_ms);
    } else if (r->phase == SERVO_LIMRUN_PH_CONNECT
               || r->phase == SERVO_LIMRUN_PH_ASK_SERVO
               || r->phase == SERVO_LIMRUN_PH_LEAVE) {
        limrun_abort_why(r, SERVO_LIMRUN_WHY_PROG, now_ms);
    }
}

/**
 * @brief The run writes nothing, so it searches a servo that no programmer
 *        reads.
 *
 * @param r Run state.
 * @return true when the run writes nothing.
 */
static bool any_servo(const servo_limrun_t *r)
{
    return !r->cfg.program && !r->cfg.set_pulses && !r->cfg.fine;
}

bool servo_limrun_probes(const servo_limrun_t *r)
{
    return !r->read_once
           && (servo_ask_more(&r->cfg.ask, &r->ask) || any_servo(r));
}

void servo_limrun_no_servo(servo_limrun_t *r, uint32_t now_ms)
{
    if (!servo_limrun_running(r) || r->phase != SERVO_LIMRUN_PH_CONNECT) {
        return;
    }
    if (servo_limrun_probes(r)) {
        /* The next family; after the last one the search without the
         * servo's values: its span is the bench's (limrun_search_span()). */
        r->ask.again = servo_ask_more(&r->cfg.ask, &r->ask);
        r->unread    = !r->ask.again;
        ask_leave(r, now_ms);
    } else if (!r->read_once) {
        limrun_fail(r, limrun_not_servo(r->cfg.family), now_ms);
    } else {
        servo_limrun_refused(r, now_ms);
    }
}
