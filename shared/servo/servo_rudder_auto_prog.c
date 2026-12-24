/**
 * @file
 * @brief RUDDER AUTO's steps with the programmer: the servo read, the
 *        comparison's ask, each write and its read-back, LEAVE, and what
 *        each of them ends on.  The run is servo_rudder_auto.c's.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_rudder_auto_int.h"

#include <stdio.h>
#include <string.h>

void servo_rauto_backup(servo_rauto_t *r, const char *name)
{
    if (r != NULL && r->read_once && name != NULL && name[0] != '\0') {
        snprintf(r->servo.backup, sizeof(r->servo.backup), "%s", name);
    }
}

/**
 * @brief Ask the programmer for LEAVE.
 * @param r      Run state.
 * @param now_ms Time, ms.
 */
static void ask_leave(servo_rauto_t *r, uint32_t now_ms)
{
    r->phase      = SERVO_RAUTO_PH_LEAVE;
    r->phase_ms   = now_ms;
    r->pend.leave = true;
}

/**
 * @brief Whether any value differs from the servo's own.
 * @param r Run state.
 */
static void mark_programmed(servo_rauto_t *r)
{
    r->programmed = r->programmed
                    || r->cur[0] != r->servo.value[0]
                    || r->cur[1] != r->servo.value[1]
                    || memcmp(r->pulse_now, r->servo.pulse_dus,
                              sizeof(r->pulse_now)) != 0;
}

/**
 * @brief The servo is read and is the one to write: the pulse write (KST)
 *        or LEAVE.
 * @param r      Run state.
 * @param now_ms Time, ms.
 */
static void read_on(servo_rauto_t *r, uint32_t now_ms)
{
    if (r->cfg.family == SERVO_RAUTO_FAM_KST) {
        const uint16_t *now = r->servo.pulse_dus;
        uint16_t p[2];
        servo_rauto_kst_pulses(r->cfg.margin_pct, now[0], p);
        if (now[1] != p[0] || now[2] != p[1]) {
            r->pulse_op = true;
            r->phase    = SERVO_RAUTO_PH_WRITE;
            r->phase_ms = now_ms;
            r->pend.pulses       = true;
            r->pend.pulse_dus[0] = p[0];
            r->pend.pulse_dus[1] = p[1];
            return;
        }
        r->pulses_held = true;
    }
    ask_leave(r, now_ms);
}

/**
 * @brief Whether the servo keeps the surface within servo_rauto_room() over
 *        the run's pulse range.
 * @param r Run state, the servo read.
 * @return true also without a room; false for a reach not known
 */
static bool in_room(const servo_rauto_t *r)
{
    if (!r->room_set) {
        return true;
    }
    float e[2];
    if (!servo_rauto_reach(r, e)) {
        return false;
    }
    const float lo = e[0] < e[1] ? e[0] : e[1], hi = e[0] < e[1] ? e[1] : e[0];
    return lo >= r->room[0] && hi <= r->room[1];
}

/**
 * @brief The read session's CONNECT: the servo as it is, held against the
 *        one expected where the run is to (servo_ask.h), then read_on().
 * @param r      Run state.
 * @param sv     The servo read.
 * @param now_ms Time, ms.
 */
static void first_read(servo_rauto_t *r, const servo_rauto_servo_t *sv,
                       uint32_t now_ms)
{
    if (!sv->ok || sv->lo > sv->hi || sv->value[0] < sv->lo
        || sv->value[1] < sv->lo || sv->value[0] > sv->hi
        || sv->value[1] > sv->hi
        || (r->cfg.family == SERVO_RAUTO_FAM_HITEC_D && sv->mid == 0u)) {
        /* A D series servo without NEUTRAL has no end point positions. */
        rauto_fail(r, SERVO_RAUTO_WHY_NO_SERVO, now_ms);
        return;
    }
    if (r->cfg.family == SERVO_RAUTO_FAM_KST
        && (sv->pulse_dus[0] < SERVO_RAUTO_NEUTRAL_MIN_DUS
            || sv->pulse_dus[0] > SERVO_RAUTO_NEUTRAL_MAX_DUS)) {
        /* The margin's range is taken from NEUTRAL, which the KST holds
         * in 1360.0us to 1640.0us; outside it the range would not be the
         * servo's. */
        rauto_fail(r, SERVO_RAUTO_WHY_NEUTRAL, now_ms);
        return;
    }
    if (r->cfg.family != SERVO_RAUTO_FAM_KST && r->cfg.margin_pct > 0u) {
        /* Found among the families tried: no pulse registers to hold a
         * reserve. */
        rauto_fail(r, SERVO_RAUTO_WHY_RESERVE, now_ms);
        return;
    }
    r->read_once = true;
    r->servo     = *sv;
    if (r->cfg.family == SERVO_RAUTO_FAM_HITEC_D && !sv->reversion) {
        /* Known: LEFT END (0xB2) at 1000us, RIGHT END (0xB0) at 2000us on
         * a D series servo set to CW (servo_rudder_auto.h). */
        r->reg_side[0] = 0;
        r->reg_side[1] = 1;
    }
    r->cur[0]    = sv->value[0];
    r->cur[1]    = sv->value[1];
    memcpy(r->pulse_now, sv->pulse_dus, sizeof(r->pulse_now));
    if (sv->two_fit) {
        rauto_fail(r, SERVO_RAUTO_WHY_TWO_FIT, now_ms);
        return;
    }
    if (!in_room(r)) {
        rauto_fail(r, SERVO_RAUTO_WHY_ROOM, now_ms);
        return;
    }
    if (servo_ask_servo(&r->ask, &r->cfg.ask, r->cfg.servo_id, &sv->ident,
                        now_ms)) {
        r->phase    = SERVO_RAUTO_PH_ASK_SERVO;
        r->phase_ms = now_ms;
        return;
    }
    read_on(r, now_ms);
}

bool servo_rauto_answer(servo_rauto_t *r, servo_ask_kind_t kind, bool go_on,
                        uint32_t now_ms)
{
    if (!servo_rauto_running(r) || kind == SERVO_ASK_NONE
        || r->ask.kind != (uint8_t)kind) {
        return false;
    }
    r->ask.kind = (uint8_t)SERVO_ASK_NONE;
    if (!go_on) {
        servo_rauto_abort(r, SERVO_TEST_AB_DECLINED, now_ms);
    } else if (kind == SERVO_ASK_MOVE) {
        rauto_go_safe(r, now_ms);
    } else {
        read_on(r, now_ms);
    }
    return true;
}

void servo_rauto_connected(servo_rauto_t *r, const servo_rauto_servo_t *sv,
                           uint32_t now_ms)
{
    if (!servo_rauto_running(r) || sv == NULL
        || (r->phase != SERVO_RAUTO_PH_READ
            && r->phase != SERVO_RAUTO_PH_CONNECT)) {
        return;
    }
    ++r->sessions;
    if (r->phase == SERVO_RAUTO_PH_READ) {
        first_read(r, sv, now_ms);
        return;
    }
    if (!sv->ok || sv->value[0] != r->cur[0] || sv->value[1] != r->cur[1]
        || sv->lo != r->servo.lo || sv->hi != r->servo.hi
        || sv->reversion != r->servo.reversion
        || memcmp(sv->pulse_dus, r->pulse_now, sizeof(r->pulse_now)) != 0) {
        /* Another servo, or one set otherwise since the run left it. */
        rauto_abort_why(r, SERVO_RAUTO_WHY_PROG, now_ms);
        return;
    }
    r->pulse_op = false;
    r->phase    = SERVO_RAUTO_PH_WRITE;
    r->phase_ms = now_ms;
    r->pend.write    = true;
    r->pend.value[0] = r->want[0];
    r->pend.value[1] = r->want[1];
}

/**
 * @brief A write that failed once sent: part of it may have landed.
 * @param r      Run state.
 * @param now_ms Time, ms.
 */
static void sent_failed(servo_rauto_t *r, uint32_t now_ms)
{
    r->in_flight = false;
    ++r->write_ops;
    r->programmed   = true;
    r->left_unknown = true;
    rauto_abort_why(r, SERVO_RAUTO_WHY_WRITE, now_ms);
}

void servo_rauto_written(servo_rauto_t *r, bool ok, const uint16_t *value,
                         uint32_t now_ms)
{
    if (!servo_rauto_running(r) || r->phase != SERVO_RAUTO_PH_WRITE
        || r->pulse_op) {
        return;
    }
    if (!ok || value == NULL) {
        sent_failed(r, now_ms);
        return;
    }
    r->in_flight = false;
    ++r->write_ops;
    r->cur[0] = value[0];
    r->cur[1] = value[1];
    mark_programmed(r);
    if (value[0] != r->want[0] || value[1] != r->want[1]) {
        rauto_abort_why(r, SERVO_RAUTO_WHY_WRITE, now_ms);
        return;
    }
    ++r->writes[r->side];
    ++r->total;
    ask_leave(r, now_ms);
}

void servo_rauto_pulsed(servo_rauto_t *r, bool ok, const uint16_t *pulse_dus,
                        uint32_t now_ms)
{
    if (!servo_rauto_running(r) || r->phase != SERVO_RAUTO_PH_WRITE
        || !r->pulse_op) {
        return;
    }
    if (!ok || pulse_dus == NULL) {
        sent_failed(r, now_ms);
        return;
    }
    r->in_flight = false;
    ++r->write_ops;
    memcpy(r->pulse_now, pulse_dus, sizeof(r->pulse_now));
    mark_programmed(r);
    r->pulse_op = false;
    uint16_t p[2];
    servo_rauto_kst_pulses(r->cfg.margin_pct, r->servo.pulse_dus[0], p);
    /* The range is the read NEUTRAL's: a NEUTRAL moved by the write
     * leaves it wrong. */
    if (pulse_dus[0] != r->servo.pulse_dus[0] || pulse_dus[1] != p[0]
        || pulse_dus[2] != p[1]) {
        rauto_abort_why(r, SERVO_RAUTO_WHY_WRITE, now_ms);
        return;
    }
    r->pulses_landed = true;
    r->pulses_held   = true;
    ask_leave(r, now_ms);
}

void servo_rauto_left(servo_rauto_t *r, bool ok, uint32_t now_ms)
{
    if (!servo_rauto_running(r) || r->phase != SERVO_RAUTO_PH_LEAVE) {
        return;
    }
    if (!ok) {
        rauto_abort_why(r, SERVO_RAUTO_WHY_PROG, now_ms);
        return;
    }
    if (r->ask.again) {
        /* No servo answered as the family before: the next one. */
        r->ask.again    = false;
        r->cfg.family   = r->cfg.ask.more[r->ask.more_at++];
        r->phase        = SERVO_RAUTO_PH_READ;
        r->phase_ms     = now_ms;
        r->pend.connect = true;
        return;
    }
    r->phase    = SERVO_RAUTO_PH_ARM;
    r->phase_ms = now_ms;
    r->pend.arm = true;
}

void servo_rauto_refused(servo_rauto_t *r, uint32_t now_ms)
{
    if (!servo_rauto_running(r)) {
        return;
    }
    r->in_flight = false;           /* refused before it was sent */
    if (r->phase == SERVO_RAUTO_PH_WRITE) {
        rauto_abort_why(r, SERVO_RAUTO_WHY_WRITE, now_ms);
    } else if (rauto_prog_phase(r->phase)) {
        rauto_abort_why(r, SERVO_RAUTO_WHY_PROG, now_ms);
    }
}

bool servo_rauto_probes(const servo_rauto_t *r)
{
    return r->phase == SERVO_RAUTO_PH_READ
           && servo_ask_more(&r->cfg.ask, &r->ask);
}

void servo_rauto_no_servo(servo_rauto_t *r, uint32_t now_ms)
{
    if (!servo_rauto_running(r)) {
        return;
    }
    if (servo_rauto_probes(r)) {
        r->ask.again = true;
        ask_leave(r, now_ms);
    } else if (r->phase == SERVO_RAUTO_PH_READ) {
        rauto_fail(r, SERVO_RAUTO_WHY_NO_SERVO, now_ms);
    } else if (r->phase == SERVO_RAUTO_PH_CONNECT) {
        servo_rauto_refused(r, now_ms);
    }
}
