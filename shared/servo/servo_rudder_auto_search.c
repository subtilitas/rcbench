/**
 * @file
 * @brief AUTO end points: the limit search that opens every run and takes
 *        its first measure; see servo_rudder_auto.h, "The limit search".
 *
 * LIMIT RUN's finder (servo_limit.h) steps each side out from PULSE CENTER
 * to the margin's range on the INA3221's windows.  The run records every
 * position the finder judges, holds the servo at the end pulse once the
 * finder judged it or a position past it free, takes the side's first
 * angle there by the measure's rule, and lets the finder go on.  A hold
 * the servo stands past comes from PULSE CENTER, as every measure does.
 * The found ends cap the run's later pulses.  An end inside the end pulse is held for
 * its angle: short of TARGET less TOLERANCE it ends the run, else that
 * side's measures drive the end, their angles scaled to the end pulse.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_rudder_auto_int.h"

#include <math.h>
#include <stdlib.h>

/** @brief The end pulse of each side, us. */
static const uint16_t k_end[2] = { 1000u, 2000u };

/**
 * @brief Tell whether a millisecond span has elapsed.
 * @param now  Current time, ms.
 * @param then Start of the span, ms.
 * @param ms   Span length, ms.
 * @return true when now - then is at least ms, across a counter wrap.
 */
static bool due(uint32_t now, uint32_t then, uint32_t ms)
{
    return (int32_t)(now - then) >= (int32_t)ms;
}

/**
 * @brief The positions a side's search commands: its 10us steps, the last
 *        short one included, and the end pulse where it lies between two
 *        of them.
 * @param travel_us How far from the center it reaches, us.
 * @param end_us    How far from the center the end pulse lies, us.
 * @return the count.
 */
static uint16_t steps_of(uint16_t travel_us, uint16_t end_us)
{
    const bool between = end_us % 10u != 0u && end_us < travel_us;
    return (uint16_t)((travel_us + 9u) / 10u + (between ? 1u : 0u));
}

/**
 * @brief The margin's range the search reaches: from the read's NEUTRAL on
 *        KST; Hitec holds no NEUTRAL in 0.1us and runs at margin 0, 1000us
 *        to 2000us.
 * @param r  Run state.
 * @param us Out: the lower and the upper end, us.
 */
static void search_range(const servo_rauto_t *r, uint16_t us[2])
{
    const uint16_t n = r->cfg.family == SERVO_RAUTO_FAM_KST
                           ? r->servo.pulse_dus[0] : 0u;
    servo_rauto_pulse_range(r->cfg.margin_pct, n, us);
}

bool servo_rauto_cmd_range(uint8_t margin_pct, uint16_t center_us,
                           uint16_t min_us, uint16_t max_us, uint16_t us[2])
{
    if (us == NULL) {
        return false;
    }
    uint16_t a[2], b[2];
    servo_rauto_pulse_range(margin_pct, SERVO_RAUTO_NEUTRAL_MIN_DUS, a);
    servo_rauto_pulse_range(margin_pct, SERVO_RAUTO_NEUTRAL_MAX_DUS, b);
    int mn = (int)min_us, mx = (int)max_us;
    mn = (int)a[0] < mn ? (int)a[0] : mn;
    mn = (int)b[0] < mn ? (int)b[0] : mn;
    mx = (int)a[1] > mx ? (int)a[1] : mx;
    mx = (int)b[1] > mx ? (int)b[1] : mx;
    const int c = (int)center_us;
    const int half = (c - mn) > (mx - c) ? (c - mn) : (mx - c);
    const int lo = c - half, hi = c + half;
    us[0] = (uint16_t)(lo < 0 ? 0 : lo);
    us[1] = (uint16_t)(hi > 65535 ? 65535 : hi);
    return lo >= (int)SERVO_RAUTO_CMD_FLOOR_US
           && hi <= (int)SERVO_RAUTO_CMD_CEILING_US;
}

bool servo_rauto_drive_range(const servo_rauto_t *r, uint16_t us[2])
{
    if (r == NULL || us == NULL || !servo_rauto_running(r) || !r->s_begun) {
        return false;
    }
    search_range(r, us);
    return true;
}

void rauto_search_begin(servo_rauto_t *r, uint8_t side, uint32_t now_ms)
{
    uint16_t us[2];
    search_range(r, us);
    r->s_begun = true;
    const uint16_t c = r->cfg.center_us;
    const uint16_t travel = side == 0u ? (uint16_t)(c - us[0])
                                       : (uint16_t)(us[1] - c);
    servo_limit_cfg_t lc;
    servo_limit_defaults(&lc, c, side == 1u);
    lc.max_travel_us = travel;
    const uint16_t other = side == 0u ? (uint16_t)(us[1] - c)
                                      : (uint16_t)(c - us[0]);
    if (lc.mirror_us > other) {
        lc.mirror_us = other;
    }
    servo_limit_init(&r->lf, &lc);
    if (side == 0u) {
        r->s_plan = (uint16_t)(steps_of(travel, (uint16_t)(c - k_end[0]))
                               + steps_of((uint16_t)(us[1] - c),
                                          (uint16_t)(k_end[1] - c)));
    }
    r->side      = side;
    r->s_hold    = false;
    r->s_via     = false;
    r->s_from_ms = now_ms;
    rauto_command(r, SERVO_RAUTO_PH_SEARCH, c, now_ms);
}

/**
 * @brief Record the position the finder just judged.
 * @param r  Run state.
 * @param us The position, us.
 */
static void add_row(servo_rauto_t *r, uint16_t us)
{
    if (r->srow_n >= SERVO_RAUTO_SEARCH_MAX) {
        return;
    }
    servo_rauto_srow_t *p = &r->srow[r->srow_n++];
    const double a = r->lf.samples > 0u
                         ? r->lf.sum_a / (double)r->lf.samples : 0.0;
    const double ma = a * 1000.0 + 0.5;
    p->us    = us;
    p->ma    = (uint16_t)(ma > 65535.0 ? 65535.0 : ma < 0.0 ? 0.0 : ma);
    p->deg   = r->angle_deg;
    p->valid = r->angle_valid;
    p->side  = r->side;
}

/**
 * @brief Command the finder's pulse, a new position or the center.
 * @param r      Run state.
 * @param us     The pulse, us.
 * @param now_ms Time, ms.
 */
static void go_to(servo_rauto_t *r, uint16_t us, uint32_t now_ms)
{
    if (us != r->cfg.center_us) {
        ++r->s_steps;
    }
    rauto_command(r, SERVO_RAUTO_PH_SEARCH, us, now_ms);
}

/**
 * @brief Hold the servo at a pulse for an angle, reached from the center
 *        side as every measure is (servo_rudder_auto.h, "The approach"):
 *        where it stands past that pulse, a step past the end pulse or the
 *        bind outside a found end, it goes to PULSE CENTER first and on
 *        once still there.
 * @param r      Run state.
 * @param us     The pulse, us.
 * @param now_ms Time, ms.
 */
static void hold_at(servo_rauto_t *r, uint16_t us, uint32_t now_ms)
{
    r->s_hold = true;
    if (r->cmd_us == us) {
        /* Reached on the way out. */
        return;
    }
    r->s_via    = true;
    r->s_via_us = us;
    go_to(r, r->cfg.center_us, now_ms);
}

uint16_t servo_rauto_side_us(const servo_rauto_t *r, uint8_t s)
{
    const unsigned k = s == 0u ? 0u : 1u;
    if (r == NULL || !r->ends[k].at_end) {
        return k_end[k];
    }
    return r->ends[k].end_us;
}

float rauto_at_side(const servo_rauto_t *r, uint8_t s, float deg)
{
    const unsigned k = s == 0u ? 0u : 1u;
    const servo_rauto_end_t *e = &r->ends[k];
    if (!e->at_end) {
        return deg;
    }
    const int c = (int)r->cfg.center_us;
    const int full = abs((int)k_end[k] - c);
    const int here = abs((int)e->end_us - c);
    return here > 0 ? deg * (float)full / (float)here : deg;
}

/**
 * @brief A side's search is through: the other side next, or both first
 *        measures judged after the return to the center.
 * @param r      Run state.
 * @param now_ms Time, ms.
 */
static void side_next(servo_rauto_t *r, uint32_t now_ms)
{
    if (r->side == 0u) {
        rauto_search_begin(r, 1u, now_ms);
        return;
    }
    rauto_command(r, SERVO_RAUTO_PH_SEARCH, r->cfg.center_us, now_ms);
    r->searched = true;
    rauto_searched(r, now_ms);
}

/**
 * @brief The angle at a found end inside the end pulse, judged as the end
 *        reads it (an angle of the last free step scaled to the end by the
 *        linear map): below TARGET less TOLERANCE the linkage stops the
 *        surface short of the target and the run ends STOP; else the side
 *        is measured at the end from here on, this angle its first
 *        measure.
 * @param r      Run state.
 * @param deg    The angle, signed, °.
 * @param at_us  Where it was taken, us.
 * @param now_ms Time, ms.
 */
static void end_judged(servo_rauto_t *r, float deg, uint16_t at_us,
                       uint32_t now_ms)
{
    const uint8_t s = r->side;
    servo_rauto_end_t *e = &r->ends[s];
    e->deg_taken = true;
    e->deg       = deg;
    e->deg_us    = at_us;
    /* The angle as the end reads it by the linear map: the last free
     * step's lies further out than the end and reads more. */
    const int c = (int)r->cfg.center_us;
    const int at = abs((int)at_us - c), end = abs((int)e->end_us - c);
    const float at_end = at > 0 && at != end ? deg * (float)end / (float)at
                                              : deg;
    if (fabsf(at_end) + RAUTO_EPS_DEG < r->goal_deg[s] - rauto_tol_deg(r)) {
        /* The surface stops short of the target: that side gets no
         * write. */
        r->stop_us = e->end_us;
        rauto_end(r, SERVO_RAUTO_FAIL, SERVO_RAUTO_WHY_STOP, now_ms);
        return;
    }
    /* The stop lies past the target: the writes shorten the throw, and
     * every measure of the side drives the end, not the end pulse. */
    e->at_end    = true;
    r->s_took[s] = true;
    r->s_deg[s]  = at_end;
    side_next(r, now_ms);
}

/**
 * @brief A side's search is over: its end recorded, the found end held for
 *        its angle where it lies inside the end pulse, then the other side
 *        or the first measures judged.
 * @param r      Run state.
 * @param bind   The pulse the finder judged bound, us.
 * @param now_ms Time, ms.
 */
static void side_done(servo_rauto_t *r, uint16_t bind, uint32_t now_ms)
{
    const uint8_t s = r->side;
    if (r->lf.state == SERVO_LIMIT_FAULT
        && r->lf.fault != SERVO_LIMIT_FAULT_NO_LIMIT) {
        /* The finder's own guards, the run's limits: its ceiling, its
         * stall. */
        rauto_end(r, SERVO_RAUTO_ABORTED,
                  r->lf.fault == SERVO_LIMIT_FAULT_OVERCURRENT
                      ? SERVO_RAUTO_WHY_HARD : SERVO_RAUTO_WHY_STALL,
                  now_ms);
        return;
    }
    servo_rauto_end_t *e = &r->ends[s];
    e->done    = true;
    e->bound   = r->lf.state == SERVO_LIMIT_FOUND;
    e->end_us  = r->lf.limit_us;
    e->bind_us = e->bound ? bind : 0u;
    e->free_a  = r->lf.baseline_a;
    e->bound_a = e->bound ? r->lf.knee_a : 0.0f;
    if (e->bound && e->end_us == r->cfg.center_us) {
        /* Bound within 30us of the center: no travel to measure. */
        rauto_end(r, SERVO_RAUTO_FAIL, SERVO_RAUTO_WHY_CENTER, now_ms);
        return;
    }
    const bool inside = s == 0u ? e->end_us > k_end[0]
                                : e->end_us < k_end[1];
    if (inside) {
        /* The end pulse lies past the stop: the angle at the found end
         * decides, taken by the measure's rule. */
        r->s_endhold = true;
        hold_at(r, e->end_us, now_ms);
        return;
    }
    side_next(r, now_ms);
}

/**
 * @brief The angle of the last free step of the side, as the search
 *        recorded it.
 * @param r   Run state.
 * @param deg Out: the angle, °.
 * @return true when that step has an angle.
 */
static bool last_free_deg(const servo_rauto_t *r, float *deg)
{
    for (unsigned k = r->srow_n; k > 0u; --k) {
        const servo_rauto_srow_t *p = &r->srow[k - 1u];
        if (p->side == r->side && p->us == r->lf.last_free_us) {
            *deg = p->deg;
            return p->valid;
        }
    }
    return false;
}

/**
 * @brief Whether a position lies at the side's end pulse or past it.
 * @param s  The side.
 * @param us The position, us.
 * @return true at or past 1000us (2000us).
 */
static bool at_or_past(uint8_t s, uint16_t us)
{
    return s == 0u ? us <= k_end[0] : us >= k_end[1];
}

void rauto_search_window(servo_rauto_t *r, uint16_t ma, uint32_t at_ms)
{
    if (r->s_hold || r->lf.state != SERVO_LIMIT_RUNNING
        || servo_ramp_moving(&r->ramp)
        || !due(at_ms, r->s_from_ms, SERVO_LIMRUN_RETURN_MS)) {
        return;
    }
    const uint16_t before = r->lf.cmd_us;
    const uint16_t cmd = servo_limit_step(&r->lf, (float)ma / 1000.0f, at_ms);
    const bool ended = r->lf.state != SERVO_LIMIT_RUNNING;
    if (cmd == before && !ended) {
        return;
    }
    if (!ended && !r->lf.judged) {
        /* A check beside the center: no position of the plan, no row. */
        rauto_command(r, SERVO_RAUTO_PH_SEARCH, cmd, at_ms);
        return;
    }
    /* A position judged: free, bound, or the end of the travel. */
    add_row(r, before);
    const uint8_t s = r->side;
    if (!r->s_took[s] && r->lf.last_free_us == before
        && at_or_past(s, before)) {
        /* The end pulse, or a position past it, judged free: the servo
         * held at the end pulse for the angle. */
        r->s_next_us = cmd;
        hold_at(r, k_end[s], at_ms);
        return;
    }
    if (ended) {
        side_done(r, before, at_ms);
        return;
    }
    go_to(r, cmd, at_ms);
}

void rauto_search_arrived(servo_rauto_t *r, uint32_t now_ms)
{
    if (r->s_hold) {
        return;                     /* the hold waits from move_ms */
    }
    if (r->lf.started) {
        servo_limit_resume(&r->lf, now_ms);
    } else {
        r->s_from_ms = now_ms;
    }
}

void rauto_search_step(servo_rauto_t *r, uint32_t now_ms,
                       const servo_rauto_in_t *in)
{
    if (!r->s_hold || servo_ramp_moving(&r->ramp)) {
        return;
    }
    if (r->s_via) {
        /* At PULSE CENTER on the way to the hold: on once still. */
        if (rauto_still(r, now_ms, in)) {
            r->s_via = false;
            go_to(r, r->s_via_us, now_ms);
        } else if (due(now_ms, r->move_ms, servo_rauto_wait_ms(r))) {
            rauto_end(r, SERVO_RAUTO_FAIL, SERVO_RAUTO_WHY_NOT_STILL, now_ms);
        }
        return;
    }
    if (r->s_endhold) {
        if (rauto_still(r, now_ms, in)) {
            r->s_hold = r->s_endhold = false;
            end_judged(r, in->angle_deg, r->cmd_us, now_ms);
            return;
        }
        float deg = 0.0f;
        if (!due(now_ms, r->move_ms, servo_rauto_wait_ms(r))) {
            return;
        }
        r->s_hold = r->s_endhold = false;
        if (!last_free_deg(r, &deg)) {
            rauto_end(r, SERVO_RAUTO_FAIL, SERVO_RAUTO_WHY_NOT_STILL, now_ms);
            return;
        }
        /* No settled angle at the end: the last free step's, named so. */
        r->ends[r->side].fallback = true;
        end_judged(r, deg, r->lf.last_free_us, now_ms);
        return;
    }
    if (rauto_still(r, now_ms, in)) {
        const uint8_t s = r->side;
        r->s_took[s] = true;
        r->s_deg[s]  = in->angle_deg;
        r->s_hold    = false;
        if (r->lf.state == SERVO_LIMIT_RUNNING) {
            /* On from where the finder stood. */
            go_to(r, r->s_next_us, now_ms);
            servo_limit_resume(&r->lf, now_ms);
        } else {
            side_done(r, r->lf.cmd_us, now_ms);
        }
    } else if (due(now_ms, r->move_ms, servo_rauto_wait_ms(r))) {
        rauto_end(r, SERVO_RAUTO_FAIL, SERVO_RAUTO_WHY_NOT_STILL, now_ms);
    }
}
