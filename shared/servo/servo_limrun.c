/**
 * @file
 * @brief The limit run: see servo_limrun.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_limrun.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "servo_limrun_int.h"

/**
 * @brief Tell whether a millisecond span has elapsed.
 *
 * @param now  Current time, ms.
 * @param then Start of the span, ms.
 * @param ms   Span length, ms.
 * @return true when now - then is at least ms, across a counter wrap.
 */
static bool due(uint32_t now, uint32_t then, uint32_t ms)
{
    return (int32_t)(now - then) >= (int32_t)ms;
}

void servo_limrun_init(servo_limrun_t *r)
{
    if (r != NULL) {
        memset(r, 0, sizeof(*r));
    }
}

bool servo_limrun_running(const servo_limrun_t *r)
{
    return r != NULL && r->state == SERVO_LIMRUN_RUNNING;
}

bool servo_limrun_switching(const servo_limrun_t *r)
{
    return servo_limrun_running(r)
        && ((r->phase == SERVO_LIMRUN_PH_SAFE && r->safe_asked)
            || r->phase == SERVO_LIMRUN_PH_CONNECT
            || r->phase == SERVO_LIMRUN_PH_ASK_SERVO
            || r->phase == SERVO_LIMRUN_PH_ASK_END
            || r->phase == SERVO_LIMRUN_PH_WRITE
            || r->phase == SERVO_LIMRUN_PH_LEAVE
            || r->phase == SERVO_LIMRUN_PH_ARM);
}

bool servo_limrun_programming(const servo_limrun_t *r)
{
    return servo_limrun_running(r)
        && (r->phase == SERVO_LIMRUN_PH_CONNECT
            || r->phase == SERVO_LIMRUN_PH_ASK_SERVO
            || r->phase == SERVO_LIMRUN_PH_WRITE
            || r->phase == SERVO_LIMRUN_PH_LEAVE);
}

bool servo_limrun_wrote(const servo_limrun_t *r)
{
    return r != NULL && r->writes > 0u;
}

bool servo_limrun_restore(const servo_limrun_t *r)
{
    return limrun_restore(r);
}

bool servo_limrun_original(const servo_limrun_t *r, uint16_t *left,
                           uint16_t *right)
{
    if (r == NULL || !r->read_once) {
        return false;
    }
    if (left != NULL) {
        *left = r->servo.angle[SERVO_LIMRUN_LEFT];
    }
    if (right != NULL) {
        *right = r->servo.angle[SERVO_LIMRUN_RIGHT];
    }
    return true;
}

bool servo_limrun_held(const servo_limrun_t *r, uint16_t was[2])
{
    if (r == NULL || r->state != SERVO_LIMRUN_DONE
        || (!limrun_restore(r) && r->servo.base[0] == 0u)) {
        return false;
    }
    for (int g = 0; g < 2; ++g) {
        was[g] = r->servo.base[g] != 0u ? r->servo.base[g]
                                        : r->servo.angle[g];
    }
    return true;
}

bool servo_limrun_last(const servo_limrun_t *r, uint16_t was[2],
                       uint16_t now[2])
{
    if (r == NULL || r->state != SERVO_LIMRUN_DONE || !r->cfg.program
        || !r->read_once
        || (r->verdict != SERVO_LIMRUN_FAIL
            && r->verdict != SERVO_LIMRUN_ABORTED)) {
        return false;
    }
    for (int g = 0; g < 2; ++g) {
        if (was != NULL) {
            was[g] = r->servo.base[g] != 0u ? r->servo.base[g]
                                            : r->servo.angle[g];
        }
        now[g] = r->sent_last ? r->want[g] : r->cur[g];
    }
    return true;
}

int32_t servo_limrun_dist(const servo_limrun_servo_t *sv, uint8_t side,
                          uint16_t p_us)
{
    const int32_t p = (int32_t)p_us * 10;
    const int32_t n = (int32_t)sv->pulse_dus[SERVO_LIMRUN_P_NEUTRAL];
    return side == SERVO_LIMRUN_HI ? p - n : n - p;
}

int32_t servo_limrun_span(const servo_limrun_servo_t *sv, uint8_t side)
{
    return limrun_span(sv, side);
}

/**
 * @brief The share's terms from the pulses in force: after SERVO PULSES at
 *        1000-2000 those written, not those read.
 *
 * @param r    Run state.
 * @param side SERVO_LIMRUN_LO or SERVO_LIMRUN_HI.
 * @param p_us Pulse width, microseconds.
 * @return distance from NEUTRAL, outward positive, 0.1us.
 */
static int32_t dist_now(const servo_limrun_t *r, uint8_t side, uint16_t p_us)
{
    servo_limrun_servo_t sv;
    memset(&sv, 0, sizeof(sv));
    memcpy(sv.pulse_dus, r->pulse_now, sizeof(sv.pulse_dus));
    return servo_limrun_dist(&sv, side, p_us);
}

/**
 * @brief Clamp a register value to the range lo to hi.
 *
 * @param v  Value to clamp, 64 bit.
 * @param lo Lowest value allowed.
 * @param hi Highest value allowed.
 * @return the clamped value, as uint16_t.
 */
static uint16_t clamp_raw(uint64_t v, uint16_t lo, uint16_t hi)
{
    if (v < lo) {
        return lo;
    }
    return v > hi ? hi : (uint16_t)v;
}

uint16_t servo_limrun_overset(uint16_t v0, int32_t d, int32_t span,
                              uint16_t lo_raw)
{
    if (d <= 0 || span <= 0) {
        return lo_raw > v0 ? v0 : lo_raw;
    }
    const uint64_t num = (uint64_t)v0 * (uint64_t)d
                         * (100u + SERVO_LIMRUN_OVERSET_PCT);
    const uint64_t den = (uint64_t)span * 100u;
    return clamp_raw((num + den - 1u) / den, lo_raw > v0 ? v0 : lo_raw, v0);
}

uint16_t servo_limrun_scaled(uint16_t v, int32_t d, int32_t span,
                             uint16_t lo_raw)
{
    if (d <= 0 || span <= 0) {
        return lo_raw > v ? v : lo_raw;
    }
    return clamp_raw((uint64_t)v * (uint64_t)d / (uint64_t)span,
                     lo_raw > v ? v : lo_raw, v);
}

/**
 * @brief True while a search phase runs.
 *
 * @param r Run state.
 * @return true in the SEARCH, PROBE and CHECK phases.
 */
static bool searching(const servo_limrun_t *r)
{
    return r->phase == SERVO_LIMRUN_PH_SEARCH
        || r->phase == SERVO_LIMRUN_PH_PROBE
        || r->phase == SERVO_LIMRUN_PH_CHECK;
}

/**
 * @brief True while the run drives the servo: a search, the return to PULSE
 *        CENTER after the last one, the first move with its ask, the center
 *        run, FINE CENTER's hold.
 *
 * @param r Run state.
 * @return true in the SEARCH, PROBE, CHECK, RETURN, FIRST, ASK_MOVE, CENTER
 *         and HOLD phases.
 */
static bool driving(const servo_limrun_t *r)
{
    return searching(r) || r->phase == SERVO_LIMRUN_PH_RETURN
        || r->phase == SERVO_LIMRUN_PH_FIRST
        || r->phase == SERVO_LIMRUN_PH_ASK_MOVE
        || r->phase == SERVO_LIMRUN_PH_CENTER
        || r->phase == SERVO_LIMRUN_PH_HOLD;
}

/**
 * @brief The servo to a pulse, by the ramp (servo_ramp.h).
 *
 * @param r      Run state.
 * @param us     The pulse, us.
 * @param now_ms Time, ms.
 */
void limrun_go(servo_limrun_t *r, uint16_t us, uint32_t now_ms)
{
    r->cmd_us = us;
    servo_ramp_to(&r->ramp, us, now_ms);
}

/* ------------------------------------------------------------ the end */

/**
 * @brief The run is over.  It lets the servo go; aborted, it also asks the
 *        supply's output off.  A run that ends between CONNECT and LEAVE with
 *        nothing running gives the port back, unless it was aborted: the
 *        programmer then holds the port for RESTORE, and a STOP or the supply
 *        switched off ends its session by itself.  Aborted or failed on an
 *        ARMED bench, or while it waits for ARMED, it asks SAFE, which ends
 *        the pulse where it stands: a release alone would send the servo to
 *        PULSE CENTER at its own speed, and does not replace an ARM not
 *        taken yet (servo_screen.c, post()).
 *
 *        An abort in RETURN that is no error (servo_limrun_why_error()), as
 *        a STOP, comes after the last measurement: the verdict found
 *        stands, return_cut says so, and the outputs go off all the same.
 *
 * @param r      Run state.
 * @param v      Verdict to store.
 * @param why    Reason to store.
 * @param now_ms Time, ms.
 */
static void finish(servo_limrun_t *r, servo_limrun_verdict_t v,
                   servo_limrun_why_t why, uint32_t now_ms)
{
    if (r->state != SERVO_LIMRUN_RUNNING) {
        return;
    }
    /* The comparison's ask waits in a session nothing runs in: an abort
     * there gives the port back at once, beside the OFF, and a FAIL out of
     * its answer (read_on()) as one out of a CONNECT. */
    const bool asked = r->phase == SERVO_LIMRUN_PH_ASK_SERVO;
    const bool in_session = asked || r->phase == SERVO_LIMRUN_PH_CONNECT
                            || r->phase == SERVO_LIMRUN_PH_WRITE;
    if (r->in_flight) {
        /* A write on its way when the run ended may have landed: RESTORE
         * is offered for it. */
        r->programmed = true;
        r->in_flight  = false;
        r->sent_last  = !r->pulse_op;
    }
    r->state   = SERVO_LIMRUN_DONE;
    r->go_due  = false;
    r->ask.kind = (uint8_t)SERVO_ASK_NONE;
    r->return_cut = v == SERVO_LIMRUN_ABORTED
                    && r->phase == SERVO_LIMRUN_PH_RETURN
                    && !servo_limrun_why_error(why, r->test_why);
    r->verdict = r->return_cut ? r->end_verdict : v;
    r->why     = why;
    r->end_ms  = now_ms;
    memset(&r->pend, 0, sizeof(r->pend));
    r->pend.release = true;
    if (v == SERVO_LIMRUN_ABORTED) {
        r->pend.off   = true;
        r->pend.leave = asked;
    } else if (in_session) {
        r->pend.leave = true;
    }
    if (v == SERVO_LIMRUN_ABORTED || v == SERVO_LIMRUN_FAIL) {
        /* The bench is ARMED, or on its way there.  In a session it is
         * SAFE already. */
        r->pend.disarm = r->phase == SERVO_LIMRUN_PH_ARM || driving(r)
                         || (r->phase == SERVO_LIMRUN_PH_SAFE
                             && !r->safe_asked);
    }
    if (r->cfg.fine) {
        limrun_fine_over(r);
    }
    if (r->cfg.center_only || r->cfg.fine) {
        /* CENTER and FINE CENTER leave nothing on, however they end. */
        r->pend.off    = true;
        r->pend.disarm = true;
    }
    servo_ramp_drop(&r->ramp);
}

/**
 * @brief The run found what it was to find: the servo back to PULSE CENTER by
 *        the ramp first, where the release at the end holds it, then the end
 *        (servo_limrun_step()).
 *
 * @param r      Run state.
 * @param v      The verdict: FOUND, FREE or PASS.
 * @param now_ms Time, ms.
 */
static void finish_well(servo_limrun_t *r, servo_limrun_verdict_t v,
                        uint32_t now_ms)
{
    r->end_verdict = v;
    r->phase       = SERVO_LIMRUN_PH_RETURN;
    r->phase_ms    = now_ms;
    limrun_go(r, r->cfg.center_us, now_ms);
}

void limrun_fail(servo_limrun_t *r, servo_limrun_why_t why, uint32_t now_ms)
{
    finish(r, SERVO_LIMRUN_FAIL, why, now_ms);
}

void limrun_found(servo_limrun_t *r, uint32_t now_ms)
{
    finish(r, SERVO_LIMRUN_FOUND, SERVO_LIMRUN_WHY_NONE, now_ms);
}

void limrun_abort_why(servo_limrun_t *r, servo_limrun_why_t why,
                      uint32_t now_ms)
{
    finish(r, SERVO_LIMRUN_ABORTED, why, now_ms);
}

void servo_limrun_abort(servo_limrun_t *r, servo_test_abort_t why,
                        uint32_t now_ms)
{
    if (!servo_limrun_running(r)) {
        return;
    }
    r->test_why = why;
    limrun_abort_why(r, SERVO_LIMRUN_WHY_TEST, now_ms);
}

/* ------------------------------------------------------- the searches */

/**
 * @brief Start a limit search of one side, from the center outward.
 *
 * @param r      Run state.
 * @param side   SERVO_LIMRUN_LO or SERVO_LIMRUN_HI.
 * @param ph     Phase the search runs in.
 * @param now_ms Time, ms.
 */
static void begin_search(servo_limrun_t *r, uint8_t side,
                         servo_limrun_phase_t ph, uint32_t now_ms)
{
    servo_limit_cfg_t c;
    servo_limit_defaults(&c, r->ctr_us, side == SERVO_LIMRUN_HI);
    c.max_travel_us = (side == SERVO_LIMRUN_HI)
                          ? (uint16_t)(r->end_us[SERVO_LIMRUN_HI] - r->ctr_us)
                          : (uint16_t)(r->ctr_us - r->end_us[SERVO_LIMRUN_LO]);
    /* A check beside the center stays within the other side's range. */
    const uint16_t other =
        (side == SERVO_LIMRUN_HI)
            ? (uint16_t)(r->ctr_us - r->end_us[SERVO_LIMRUN_LO])
            : (uint16_t)(r->end_us[SERVO_LIMRUN_HI] - r->ctr_us);
    if (c.mirror_us > other) {
        c.mirror_us = other;
    }
    servo_limit_init(&r->lf, &c);
    r->side      = side;
    r->phase     = ph;
    r->phase_ms  = now_ms;
    r->search_ms = now_ms;
    r->searched  = true;
    r->judged    = 0u;
    limrun_go(r, r->ctr_us, now_ms);
    memset(&r->probe, 0, sizeof(r->probe));
}

/**
 * @brief Result of the search that just ended.
 *
 * @param r       Run state.
 * @param bind_us Position commanded when the bind was seen, us. Used only when
 *        the side bound.
 * @return the side result, with the probe fields of r carried over.
 */
static servo_limrun_side_t side_result(const servo_limrun_t *r,
                                       uint16_t bind_us)
{
    servo_limrun_side_t s = r->probe;
    s.done       = true;
    s.bound      = r->lf.state == SERVO_LIMIT_FOUND;
    s.limit_us   = r->lf.limit_us;
    s.bind_us    = s.bound ? bind_us : 0u;
    s.free_us    = r->lf.last_free_us;
    s.baseline_a = r->lf.baseline_a;
    s.knee_a     = r->lf.knee_a;
    return s;
}

/**
 * @brief How far @p now lies outward of @p was on @p side, us: positive further
 *        from the center.
 *
 * @param side SERVO_LIMRUN_LO or SERVO_LIMRUN_HI.
 * @param now  Result being compared.
 * @param was  Earlier result to compare against.
 * @return distance in us, positive further from the center.
 */
static int32_t outward(uint8_t side, const servo_limrun_side_t *now,
                       const servo_limrun_side_t *was)
{
    const int32_t d = (int32_t)now->limit_us - (int32_t)was->limit_us;
    return side == SERVO_LIMRUN_HI ? d : -d;
}

/**
 * @brief Register that limits a side, once the mapping is known.
 *
 * @param r    Run state.
 * @param side SERVO_LIMRUN_LO or SERVO_LIMRUN_HI.
 * @return SERVO_LIMRUN_LEFT or SERVO_LIMRUN_RIGHT.
 */
static unsigned reg_of(const servo_limrun_t *r, uint8_t side)
{
    /* Called once the mapping is known, where the two registers limit the
     * two sides: the one that is not LEFT ANGLE's is RIGHT ANGLE's. */
    return r->reg_side[SERVO_LIMRUN_LEFT] == (int8_t)side
               ? (unsigned)SERVO_LIMRUN_LEFT : (unsigned)SERVO_LIMRUN_RIGHT;
}

unsigned limrun_changes(const servo_limrun_t *r, const uint16_t *want)
{
    return (unsigned)(want[0] != r->cur[0]) + (unsigned)(want[1] != r->cur[1]);
}

void limrun_search_span(servo_limrun_t *r)
{
    if (!r->read_once) {
        r->ctr_us = r->cfg.center_us;
        r->end_us[SERVO_LIMRUN_LO] = r->cfg.min_us;
        r->end_us[SERVO_LIMRUN_HI] = r->cfg.max_us;
        return;
    }
    r->ctr_us = (uint16_t)((r->pulse_now[SERVO_LIMRUN_P_NEUTRAL] + 5u) / 10u);
    r->end_us[SERVO_LIMRUN_LO] =
        (uint16_t)((r->pulse_now[SERVO_LIMRUN_P_LOWER] + 9u) / 10u);
    r->end_us[SERVO_LIMRUN_HI] =
        (uint16_t)(r->pulse_now[SERVO_LIMRUN_P_UPPER] / 10u);
}

/**
 * @brief A bound side's values worked out for register @p reg: the overset, or,
 *        where it is left out, the final value at once (servo_limrun.h).  False
 *        where the register holds the smallest value already: nothing lowers
 *        it.
 *
 * @param r    Run state.
 * @param side SERVO_LIMRUN_LO or SERVO_LIMRUN_HI.
 * @param reg  Register that limits the side.
 * @return true when the side has a value to write; false when the register
 *        holds lo_raw or less.
 */
static bool prepare_side(servo_limrun_t *r, uint8_t side, unsigned reg)
{
    const uint16_t v0 = r->servo.angle[reg];
    const uint16_t lo = r->servo.lo_raw;
    const int32_t  d0 = r->d0_dus[side];
    const int32_t  span = span_now(r, side);
    if (v0 <= lo) {
        return false;
    }
    /* The overset from the first bound pulse: at or past the stop, so the
     * stop the overset moves out stays inside the pulse limit by the 3%. */
    const uint16_t v1 = servo_limrun_overset(v0, r->db_dus[side], span, lo);
    /* The move the model gives the stop, 0.1us: d0 x (v0 / v1 - 1), the
     * last free pulse the stop's nearest estimate. */
    const bool skip = v1 >= v0
                      || (int64_t)d0 * (int64_t)(v0 - v1)
                             < (int64_t)SERVO_LIMRUN_MOVED_US * 10
                                   * (int64_t)v1;
    r->v0[side] = v0;
    r->d1_dus[side] = 0;
    if (skip) {
        r->v1[side] = 0u;
        r->v2[side] = servo_limrun_scaled(v0, d0, span, lo);
        r->stage[side] = ST_FINAL;
    } else {
        r->v1[side] = v1;
        r->v2[side] = 0u;
        r->stage[side] = ST_OVERSET;
    }
    return true;
}

/**
 * @brief The value the side's stage puts in its register.
 *
 * @param r    Run state.
 * @param side SERVO_LIMRUN_LO or SERVO_LIMRUN_HI.
 * @param reg  Register that limits the side.
 * @return the overset, the final value, or the register's value at the read.
 */
static uint16_t stage_value(const servo_limrun_t *r, uint8_t side,
                            unsigned reg)
{
    switch (r->stage[side]) {
    case ST_OVERSET:
    case ST_OVERSET_SEARCH:
        return r->v1[side];
    case ST_FINAL:
    case ST_DONE:
        return r->v2[side];
    default:
        return r->servo.angle[reg];
    }
}

void limrun_plan(const servo_limrun_t *r, uint16_t *want, int8_t *search)
{
    want[0] = r->cur[0];
    want[1] = r->cur[1];
    *search = -1;
    if (!r->mapped) {
        const unsigned g = r->map_reg;
        want[g] = stage_value(r, r->map_side, g);
        want[1u - g] = r->servo.angle[1u - g];
        *search = (int8_t)r->map_side;
        return;
    }
    for (uint8_t s = 0; s < 2u; ++s) {
        const unsigned g = reg_of(r, s);
        want[g] = stage_value(r, s, g);
        if (r->stage[s] == ST_OVERSET) {
            *search = (int8_t)s;
        }
    }
}

/**
 * @brief A session next: the servo back to PULSE CENTER first, where the next
 *        ARM puts the pulse, SAFE asked once it was held there for
 *        SERVO_LIMRUN_RETURN_MS (servo_limrun_step()).
 *
 * @param r      Run state.
 * @param now_ms Time, ms.
 */
static void go_safe(servo_limrun_t *r, uint32_t now_ms)
{
    r->phase      = SERVO_LIMRUN_PH_SAFE;
    r->phase_ms   = now_ms;
    r->safe_asked = false;
    limrun_go(r, r->cfg.center_us, now_ms);
}

/**
 * @brief Start the final check: both sides searched again.
 *
 * @param r      Run state.
 * @param now_ms Time, ms.
 */
static void begin_check(servo_limrun_t *r, uint32_t now_ms)
{
    memset(r->after, 0, sizeof(r->after));
    begin_search(r, SERVO_LIMRUN_LO, SERVO_LIMRUN_PH_CHECK, now_ms);
}

/**
 * @brief A session if the plan changes a value, the final check if not.
 *
 * @param r      Run state.
 * @param now_ms Time, ms.
 */
static void next_step(servo_limrun_t *r, uint32_t now_ms)
{
    uint16_t want[2];
    int8_t search = -1;
    limrun_plan(r, want, &search);
    if (limrun_changes(r, want) == 0u) {
        begin_check(r, now_ms);
    } else {
        go_safe(r, now_ms);
    }
}

/**
 * @brief The first bound side's search after its first write: which register
 *        limits it.  False where the run ended or tries the other register.
 *
 * @param r      Run state.
 * @param now_ms Time, ms.
 * @return true when the mapping is known and the run goes on; false otherwise.
 */
static bool map_side(servo_limrun_t *r, uint32_t now_ms)
{
    const servo_limrun_side_t *res = &r->probe;
    const uint8_t side = r->map_side;
    const int32_t out = outward(side, res, &r->first[side]);
    const bool moved = !res->bound || out >= (int32_t)SERVO_LIMRUN_MOVED_US;
    const bool inward = res->bound && out <= -(int32_t)SERVO_LIMRUN_MOVED_US;
    const unsigned other = 1u - r->map_reg;
    if (inward) {
        limrun_fail(r, SERVO_LIMRUN_WHY_MAPPING, now_ms);
        return false;
    }
    if (!moved) {
        if (r->map_tries >= 2u) {
            limrun_fail(r, SERVO_LIMRUN_WHY_MAPPING, now_ms);
        } else if (!prepare_side(r, side, other)) {
            /* The other register holds the smallest value already. */
            limrun_fail(r, SERVO_LIMRUN_WHY_SMALLEST, now_ms);
        } else {
            /* That register back to its value, the other one tried. */
            r->map_reg = (uint8_t)other;
            ++r->map_tries;
            go_safe(r, now_ms);
        }
        return false;
    }
    r->mapped = true;
    r->reg_side[r->map_reg] = (int8_t)side;
    r->reg_side[other]      = (int8_t)(1 - side);
    if (limrun_writes(r, (uint8_t)(1 - side))
        && !prepare_side(r, (uint8_t)(1 - side), other)) {
        limrun_fail(r, SERVO_LIMRUN_WHY_SMALLEST, now_ms);
        return false;
    }
    return true;
}

/**
 * @brief Continue after the probe search of a side.
 *
 * @param r      Run state.
 * @param now_ms Time, ms.
 */
static void next_after_probe(servo_limrun_t *r, uint32_t now_ms)
{
    const servo_limrun_side_t *res = &r->probe;
    const uint8_t side = r->side;

    if (!r->mapped && !map_side(r, now_ms)) {
        return;
    }
    if (r->stage[side] == ST_OVERSET_SEARCH) {
        if (!res->bound) {
            /* The stop the overset was to keep in reach is not there. */
            limrun_fail(r, SERVO_LIMRUN_WHY_NO_STOP, now_ms);
            return;
        }
        if (res->limit_us == r->ctr_us) {
            limrun_fail(r, SERVO_LIMRUN_WHY_CENTER, now_ms);
            return;
        }
        const int32_t d1 = dist_now(r, side, res->free_us);
        if (d1 <= 0) {
            limrun_fail(r, SERVO_LIMRUN_WHY_BEFORE_NEUTRAL, now_ms);
            return;
        }
        const bool ask = limrun_end_near(r, res, side, reg_of(r, side),
                                         r->v1[side]);
        r->d1_dus[side] = d1;
        r->v2[side] = servo_limrun_scaled(r->v1[side], d1,
                                          span_now(r, side),
                                          r->servo.lo_raw);
        r->stage[side] = ST_FINAL;
        if (ask) {
            /* Below the line now, after a trial write above it. */
            go_safe(r, now_ms);
            return;
        }
    }
    next_step(r, now_ms);
}

bool limrun_map_first(servo_limrun_t *r, uint32_t now_ms)
{
    /* The first bound side's first write finds its register: LEFT ANGLE,
     * or RIGHT ANGLE where LEFT holds the smallest value already. */
    r->map_side  = limrun_writes(r, SERVO_LIMRUN_LO) ? SERVO_LIMRUN_LO
                                                     : SERVO_LIMRUN_HI;
    r->map_tries = 1u;
    if (limrun_refused(r, (uint8_t)(1u - r->map_side))) {
        /* The register of the side refused is not tried: this side's own,
         * which a failed run before found, or none. */
        r->map_reg   = (uint8_t)limrun_reg_first(r, r->map_side);
        r->map_tries = 2u;
        if (!prepare_side(r, r->map_side, r->map_reg)) {
            limrun_fail(r, SERVO_LIMRUN_WHY_SMALLEST, now_ms);
            return false;
        }
        return true;
    }
    if (prepare_side(r, r->map_side, SERVO_LIMRUN_LEFT)) {
        r->map_reg = SERVO_LIMRUN_LEFT;
    } else if (prepare_side(r, r->map_side, SERVO_LIMRUN_RIGHT)) {
        r->map_reg   = SERVO_LIMRUN_RIGHT;
        r->map_tries = 2u;          /* LEFT ANGLE cannot be lowered */
    } else {
        limrun_fail(r, SERVO_LIMRUN_WHY_SMALLEST, now_ms);
        return false;
    }
    return true;
}

/**
 * @brief The first search of both sides is over.
 *
 * @param r      Run state.
 * @param now_ms Time, ms.
 */
static void after_first_search(servo_limrun_t *r, uint32_t now_ms)
{
    r->need[SERVO_LIMRUN_LO] = r->first[SERVO_LIMRUN_LO].bound;
    r->need[SERVO_LIMRUN_HI] = r->first[SERVO_LIMRUN_HI].bound;
    if (!r->need[SERVO_LIMRUN_LO] && !r->need[SERVO_LIMRUN_HI]) {
        finish_well(r, SERVO_LIMRUN_FREE, now_ms);
        return;
    }
    if (!r->cfg.program) {
        finish_well(r, SERVO_LIMRUN_FOUND, now_ms);
        return;
    }
    for (uint8_t s = 0; s < 2u; ++s) {
        if (r->need[s] && r->first[s].limit_us == r->ctr_us) {
            /* Bound within 30us of the center: no travel to program. */
            limrun_fail(r, SERVO_LIMRUN_WHY_CENTER, now_ms);
            return;
        }
    }
    for (uint8_t s = 0; s < 2u; ++s) {
        if (!r->need[s]) {
            continue;
        }
        r->d0_dus[s] = dist_now(r, s, r->first[s].free_us);
        r->db_dus[s] = dist_now(r, s, r->first[s].bind_us);
        if (r->d0_dus[s] <= 0) {
            limrun_fail(r, SERVO_LIMRUN_WHY_BEFORE_NEUTRAL, now_ms);
            return;
        }
    }
    /* Both sides judged before the first write: the ends near the center
     * are asked about in one go, in SAFE (servo_limrun_near.c). */
    bool ask = false;
    for (uint8_t s = 0; s < 2u; ++s) {
        const unsigned g = limrun_reg_first(r, s);
        ask = (r->need[s]
               && limrun_end_near(r, &r->first[s], s, g,
                                  r->servo.angle[g])) || ask;
    }
    if (ask || limrun_map_first(r, now_ms)) {
        go_safe(r, now_ms);
    }
}

/**
 * @brief The final check is over: PASS with both ends free.  An end that binds
 *        with its register at the smallest value fails as that.
 *
 * @param r      Run state.
 * @param now_ms Time, ms.
 */
static void after_check(servo_limrun_t *r, uint32_t now_ms)
{
    /* An end the person left as it is binds as before. */
    const bool left[2] = { limrun_refused(r, 0u), limrun_refused(r, 1u) };
    if ((!r->after[0].bound || left[0]) && (!r->after[1].bound || left[1])) {
        if (left[0] || left[1]) {
            limrun_fail(r, SERVO_LIMRUN_WHY_NEAR, now_ms);
        } else {
            finish_well(r, SERVO_LIMRUN_PASS, now_ms);
        }
        return;
    }
    for (uint8_t s = 0; s < 2u; ++s) {
        if (r->after[s].bound && !left[s] && r->mapped
            && r->cur[reg_of(r, s)] <= r->servo.lo_raw) {
            limrun_fail(r, SERVO_LIMRUN_WHY_SMALLEST, now_ms);
            return;
        }
    }
    limrun_fail(r, SERVO_LIMRUN_WHY_STILL_BINDS, now_ms);
}

/**
 * @brief The search under way has ended.
 *
 * @param r       Run state.
 * @param bind_us Position commanded when the bind was seen, us.
 * @param now_ms  Time, ms.
 */
static void search_done(servo_limrun_t *r, uint16_t bind_us, uint32_t now_ms)
{
    if (r->lf.state == SERVO_LIMIT_FAULT
        && r->lf.fault != SERVO_LIMIT_FAULT_NO_LIMIT) {
        limrun_abort_why(r, r->lf.fault == SERVO_LIMIT_FAULT_STALL
                         ? SERVO_LIMRUN_WHY_STALL : SERVO_LIMRUN_WHY_HARD,
                  now_ms);
        return;
    }
    r->probe = side_result(r, bind_us);
    /* Back to the center from the end it reached, whatever comes next. */
    limrun_go(r, r->ctr_us, now_ms);
    switch (r->phase) {
    case SERVO_LIMRUN_PH_SEARCH:
        r->first[r->side] = r->probe;
        if (r->side == SERVO_LIMRUN_LO) {
            begin_search(r, SERVO_LIMRUN_HI, SERVO_LIMRUN_PH_SEARCH, now_ms);
        } else {
            after_first_search(r, now_ms);
        }
        break;
    case SERVO_LIMRUN_PH_PROBE:
        next_after_probe(r, now_ms);
        break;
    case SERVO_LIMRUN_PH_CHECK:
        r->after[r->side] = r->probe;
        if (r->side == SERVO_LIMRUN_LO) {
            begin_search(r, SERVO_LIMRUN_HI, SERVO_LIMRUN_PH_CHECK, now_ms);
        } else {
            after_check(r, now_ms);
        }
        break;
    default:
        break;
    }
}

/* ------------------------------------------------------------- inputs */

/**
 * @brief Whether the families to try are ones there are.
 *
 * @param c What the run is to ask.
 * @return true then.
 */
static bool more_ok(const servo_ask_cfg_t *c)
{
    if (c->more_n > 2u) {
        return false;
    }
    for (unsigned k = 0; k < c->more_n; ++k) {
        if (c->more[k] >= (uint8_t)SERVO_LIMRUN_FAM_COUNT) {
            return false;
        }
    }
    return true;
}

void limrun_begin_run(servo_limrun_t *r, uint32_t now_ms)
{
    if (r->cfg.read) {
        /* The servo read first: its pulses are the search's ends. */
        go_safe(r, now_ms);
    } else {
        begin_search(r, SERVO_LIMRUN_LO, SERVO_LIMRUN_PH_SEARCH, now_ms);
    }
}

bool servo_limrun_start(servo_limrun_t *r, const servo_limrun_cfg_t *cfg,
                        uint32_t now_ms)
{
    if (r == NULL || cfg == NULL || servo_limrun_running(r)
        || !(cfg->min_us < cfg->center_us && cfg->center_us < cfg->max_us)
        || ((cfg->program || cfg->set_pulses) && !cfg->read)
        || !limrun_family_ok(cfg) || (cfg->ask.move && !cfg->enc_on)
        || ((cfg->center_only || cfg->fine)
            && (cfg->read || cfg->ask.move))
        || (cfg->fine && (cfg->center_only
                          || cfg->fine_sign == SERVO_FINE_SIGN_NONE))
        || !more_ok(&cfg->ask) || (cfg->set_pulses && cfg->ask.more_n > 0u)) {
        return false;
    }
    memset(r, 0, sizeof(*r));
    r->cfg         = *cfg;
    r->state       = SERVO_LIMRUN_RUNNING;
    r->start_ms    = now_ms;
    r->last_win_ms = now_ms;
    r->reg_side[0] = -1;
    r->reg_side[1] = -1;
    r->probe_side  = -1;
    limrun_search_span(r);
    servo_ramp_rate(&r->ramp, cfg->min_us, cfg->center_us, cfg->max_us);
    if (cfg->from_us != 0u) {
        servo_ramp_at(&r->ramp, cfg->from_us, now_ms);
    }
    if (cfg->fine) {
        limrun_fine_start(r, now_ms);
        return true;
    }
    if (cfg->ask.move || cfg->center_only) {
        r->phase    = cfg->center_only ? SERVO_LIMRUN_PH_CENTER
                                       : SERVO_LIMRUN_PH_FIRST;
        r->phase_ms = now_ms;
        limrun_go(r, cfg->center_us, now_ms);
        return true;
    }
    limrun_begin_run(r, now_ms);
    return true;
}

/**
 * @brief A current's magnitude, mA.  Wider than the reading: -32768mA is 32768
 *        mA, past every ceiling, not a negative value under them.
 *
 * @param ma Current, mA, signed.
 * @return absolute value, mA.
 */
static int32_t mag(int16_t ma)
{
    return ma < 0 ? -(int32_t)ma : (int32_t)ma;
}

/**
 * @brief A window of the center run: at rest once the means held together
 *        for SERVO_CENTER_REST_MS.
 *
 * @param r  Run state, in PH_CENTER.
 * @param ma The window's mean, its magnitude, mA.
 * @param at Its time, ms.
 */
static void center_window(servo_limrun_t *r, int32_t ma, uint32_t at)
{
    if (ma > r->center_ma[0]) {
        r->center_ma[0] = ma;
    }
    if (servo_ramp_moving(&r->ramp)
        || !due(at, r->phase_ms, SERVO_LIMRUN_RETURN_MS)) {
        r->resting = false;
        return;
    }
    if (r->resting) {
        const int32_t lo = ma < r->rest_ma[0] ? ma : r->rest_ma[0];
        const int32_t hi = ma > r->rest_ma[1] ? ma : r->rest_ma[1];
        r->resting = hi - lo <= SERVO_CENTER_REST_MA;
        r->rest_ma[0] = lo;
        r->rest_ma[1] = hi;
    }
    if (!r->resting) {
        r->resting    = true;
        r->rest_ma[0] = ma;
        r->rest_ma[1] = ma;
        r->rest_ms    = at;
        r->rest_sum   = ma;
        r->rest_n     = 1u;
        return;
    }
    r->rest_sum += ma;
    ++r->rest_n;
    if (!due(at, r->rest_ms, SERVO_CENTER_REST_MS)) {
        return;
    }
    r->rested       = true;
    r->center_ma[1] = r->rest_sum / (int32_t)r->rest_n;
    if (r->center_ma[0] < SERVO_CENTER_SEEN_MA) {
        limrun_fail(r, SERVO_LIMRUN_WHY_NOT_SEEN, at);
    } else if (r->center_ma[1] > SERVO_CENTER_LOADED_MA) {
        limrun_fail(r, SERVO_LIMRUN_WHY_LOADED, at);
    } else {
        finish(r, SERVO_LIMRUN_FOUND, SERVO_LIMRUN_WHY_NONE, at);
    }
}

void servo_limrun_window(servo_limrun_t *r, const servo_test_win_t *w)
{
    if (!servo_limrun_running(r) || w == NULL) {
        return;
    }
    /* A window without a current reading is no window: the protections
     * cannot read it, and the meter's silence runs on through it. */
    if (!w->current) {
        return;
    }
    const uint32_t at = w->taken_ms;
    ++r->windows;
    r->have_win    = true;
    r->last_win_ms = at;
    /* Every 1ms sample against the ceiling, and a sample at the meter's
     * end as one past it: its true value is not known. */
    if (w->clipped != 0u) {
        limrun_abort_why(r, SERVO_LIMRUN_WHY_CLIPPED, at);
        return;
    }
    if (mag(w->max_ma) >= SERVO_LIMRUN_HARD_MA
        || mag(w->min_ma) >= SERVO_LIMRUN_HARD_MA
        || mag(w->mean_ma) >= SERVO_LIMRUN_HARD_MA) {
        limrun_abort_why(r, SERVO_LIMRUN_WHY_HARD, at);
        return;
    }
    /* Window means above the working level, timed from the window's start
     * across every phase. */
    if (r->cfg.fine) {
        r->elevated = false;        /* its own time: servo_fine.h */
    } else if (mag(w->mean_ma) > SERVO_LIMRUN_STALL_MA) {
        const uint32_t from = at - SERVO_TEST_WIN_MS;
        if (!r->elevated) {
            r->elevated    = true;
            r->elevated_ms = from;
        }
        if (due(at, r->elevated_ms, SERVO_LIMRUN_STALL_MS)) {
            limrun_abort_why(r, SERVO_LIMRUN_WHY_STALL, at);
            return;
        }
    } else {
        r->elevated = false;
    }
    if (w->voltage
        && servo_ask_rail_off(&r->ask, w->mean_mv, SERVO_LIMRUN_RAIL_MIN_MV,
                              at, SERVO_TEST_WIN_MS)) {
        servo_limrun_abort(r, SERVO_TEST_AB_SUPPLY_OFF, at);
        return;
    }
    /* While a search drives the servo every window holds the rail the start
     * was let through on (servo_rail.h), the first one included, before it
     * moves the search: a rail that went off after START reads free ends on
     * a servo that never moved. */
    if (driving(r)) {
        const servo_rail_is_t is = servo_rail_window(&r->rail, w);
        if (is != SERVO_RAIL_OK) {
            limrun_abort_why(r, is == SERVO_RAIL_NO_READING
                                    ? SERVO_LIMRUN_WHY_NO_VOLTAGE
                                    : SERVO_LIMRUN_WHY_SUPPLY_CHANGED, at);
            return;
        }
    }
    if (r->cfg.fine) {
        limrun_fine_window(r, w);
        return;
    }
    if (r->phase == SERVO_LIMRUN_PH_CENTER) {
        center_window(r, mag(w->mean_ma), at);
        return;
    }
    /* The free current is not to see the servo travel: no window of the
     * ramp to the center goes into the search. */
    if (!searching(r) || r->lf.state != SERVO_LIMIT_RUNNING
        || servo_ramp_moving(&r->ramp)
        || !due(at, r->search_ms, SERVO_LIMRUN_RETURN_MS)) {
        return;
    }
    const uint16_t before = r->lf.cmd_us;
    const uint16_t free_before = r->lf.last_free_us;
    /* The magnitude, as the protections read it: a shunt fitted the other
     * way round reads a bound servo as a more negative current. */
    const uint16_t cmd = servo_limit_step(&r->lf,
                                          (float)mag(w->mean_ma) / 1000.0f,
                                          at);
    if (r->lf.judged) {
        limrun_row_take(r, before, w->mean_mv);   /* a position judged */
    }
    if (r->enc_valid && r->lf.last_free_us != free_before) {
        /* The angle at the furthest free position so far: the servo is
         * still there. */
        r->probe.enc     = true;
        r->probe.enc_deg = r->enc_deg;
    }
    if (cmd != r->cmd_us) {
        limrun_go(r, cmd, at);
    }
    if (r->lf.state != SERVO_LIMIT_RUNNING) {
        search_done(r, before, at);
    }
}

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

/**
 * @brief The reason a gap of the run's angle source ends it with, named
 *        after the source.
 * @param r     The run.
 * @param twice The gap began less than SERVO_GAP_EVERY_MS after the one
 *              before.
 * @return The reason (servo_test_source_abort()).
 */
static servo_test_abort_t src_abort(const servo_limrun_t *r, bool twice)
{
    return servo_test_source_abort(r->cfg.enc_imu, r->cfg.enc_node, twice);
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
            servo_limrun_abort(r, src_abort(r, true), e->taken_ms);
        }
    } else if (servo_gap_back(&r->enc_gap, e->taken_ms)
                   == SERVO_GAP_TOO_LONG
               && !returning) {
        servo_limrun_abort(r, src_abort(r, false), e->taken_ms);
    }
}

/**
 * @brief The pulse to send now, by the ramp.  The times that count from the
 *        servo's arrival at a center start as its last pulse goes out.
 *
 * @param r      Run state, RUNNING.
 * @param now_ms Time, ms.
 * @param out    Out: command and cmd_us.
 */
static void command_step(servo_limrun_t *r, uint32_t now_ms,
                         servo_limrun_do_t *out)
{
    bool arrived = false;
    out->command = servo_ramp_step(&r->ramp, now_ms, &out->cmd_us, &arrived);
    if (!arrived) {
        return;
    }
    if (searching(r) && r->lf.started) {
        /* A check beside the center: its position starts as the servo gets
         * there, the search's own time and its wait at the center stay. */
        servo_limit_resume(&r->lf, now_ms);
    } else if (searching(r)) {
        r->search_ms = now_ms;
    } else {
        r->phase_ms = now_ms;
    }
}

/**
 * @brief The first move's step (phase FIRST): the angle at PULSE CENTER, the
 *        move, the angle there, and the ask waits.
 *
 * @param r      Run state.
 * @param now_ms Time, ms.
 * @param in     What the caller knows.
 */
static void first_step(servo_limrun_t *r, uint32_t now_ms,
                       const servo_limrun_in_t *in)
{
    if (servo_ramp_moving(&r->ramp)) {
        return;
    }
    if (!due(now_ms, r->phase_ms, SERVO_ASK_STILL_MS) || !in->enc_valid
        || in->still_ms < SERVO_ASK_STILL_MS || r->enc_gap.open) {
        if (due(now_ms, r->phase_ms, SERVO_ASK_WAIT_MS)) {
            limrun_abort_why(r, SERVO_LIMRUN_WHY_NOT_STILL, now_ms);
        }
        return;
    }
    if (!r->ask.out) {
        servo_ask_center(&r->ask, in->enc_deg, &in->grav);
        r->phase_ms = now_ms;
        limrun_go(r, servo_ask_move_us(r->cfg.center_us, r->cfg.max_us), now_ms);
        return;
    }
    servo_ask_moved(&r->ask, r->cfg.center_us, r->cmd_us, in->enc_deg,
                    &in->grav, now_ms);
    r->phase    = SERVO_LIMRUN_PH_ASK_MOVE;
    r->phase_ms = now_ms;
}

/**
 * @brief The step of the phases beside the searches and the sessions: the
 *        first move, the two asks, the center run.
 *
 * @param r      Run state.
 * @param now_ms Time, ms.
 * @param in     What the caller knows.
 */
static void ask_step(servo_limrun_t *r, uint32_t now_ms,
                     const servo_limrun_in_t *in)
{
    if (r->phase != SERVO_LIMRUN_PH_ASK_SERVO && !in->live) {
        servo_limrun_abort(r, SERVO_TEST_AB_DISARMED, now_ms);
    } else if (r->phase == SERVO_LIMRUN_PH_FIRST) {
        first_step(r, now_ms, in);
    } else if (r->phase == SERVO_LIMRUN_PH_CENTER) {
        if (!servo_ramp_moving(&r->ramp)
            && due(now_ms, r->phase_ms, SERVO_CENTER_MAX_MS)) {
            limrun_abort_why(r, SERVO_LIMRUN_WHY_NOT_AT_REST, now_ms);
        }
    } else if (servo_ask_late(&r->ask, now_ms)) {
        servo_limrun_abort(r, SERVO_TEST_AB_NO_ANSWER, now_ms);
    }
}

void servo_limrun_step(servo_limrun_t *r, uint32_t now_ms,
                       const servo_limrun_in_t *in, servo_limrun_do_t *out)
{
    if (out != NULL) {
        memset(out, 0, sizeof(*out));
    }
    if (r == NULL) {
        return;
    }
    if (servo_limrun_running(r) && in != NULL) {
        r->enc_valid = in->enc_valid;
        r->enc_deg   = in->enc_deg;
        /* The meter's silence: at SERVO_LIMRUN_WIN_STALE_MS without a
         * window, not after it. */
        if (r->phase == SERVO_LIMRUN_PH_ASK_END) {
            /* The supply is off and nothing is measured: a meter fed by
             * it, or a source that sleeps, ends nothing. */
            r->last_win_ms = now_ms;
        } else if (due(now_ms, r->last_win_ms,
                       SERVO_LIMRUN_STALE_OF(&r->cfg))) {
            servo_limrun_abort(r, SERVO_TEST_AB_WIN_STALE, now_ms);
        } else if (r->phase != SERVO_LIMRUN_PH_RETURN
                   && servo_gap_check(&r->enc_gap, now_ms)
                          == SERVO_GAP_TOO_LONG) {
            /* The encoder's silence: 1ms past SERVO_GAP_MAX_MS. */
            servo_limrun_abort(r, src_abort(r, false), now_ms);
        }
    }
    if (servo_limrun_running(r) && in != NULL && r->cfg.fine) {
        limrun_fine_step(r, now_ms, in);
    } else if (servo_limrun_running(r) && in != NULL) {
        switch (r->phase) {
        case SERVO_LIMRUN_PH_SEARCH:
        case SERVO_LIMRUN_PH_PROBE:
        case SERVO_LIMRUN_PH_CHECK:
            if (!in->live) {
                servo_limrun_abort(r, SERVO_TEST_AB_DISARMED, now_ms);
            } else if (due(now_ms, r->search_ms, SERVO_LIMRUN_SEARCH_MS)) {
                limrun_abort_why(r, SERVO_LIMRUN_WHY_SEARCH_LONG, now_ms);
            }
            break;
        case SERVO_LIMRUN_PH_SAFE:
            if (!r->safe_asked) {
                if (!in->live) {
                    servo_limrun_abort(r, SERVO_TEST_AB_DISARMED, now_ms);
                } else if (!servo_ramp_moving(&r->ramp)
                           && due(now_ms, r->phase_ms,
                                  SERVO_LIMRUN_RETURN_MS)) {
                    r->safe_asked  = true;
                    r->phase_ms    = now_ms;
                    r->pend.disarm = true;
                }
            } else if (in->safe && limrun_ask_waits(r)) {
                limrun_ask_begin(r, now_ms);
            } else if (in->safe) {
                r->phase    = SERVO_LIMRUN_PH_CONNECT;
                r->phase_ms = now_ms;
                r->pend.connect = true;
            } else if (due(now_ms, r->phase_ms, SERVO_LIMRUN_BENCH_OF(&r->cfg))) {
                limrun_abort_why(r, SERVO_LIMRUN_WHY_BENCH, now_ms);
            }
            break;
        case SERVO_LIMRUN_PH_CONNECT:
        case SERVO_LIMRUN_PH_WRITE:
        case SERVO_LIMRUN_PH_LEAVE:
            if (due(now_ms, r->phase_ms, SERVO_LIMRUN_PROG_MS)) {
                limrun_abort_why(r, SERVO_LIMRUN_WHY_PROG, now_ms);
            }
            break;
        case SERVO_LIMRUN_PH_ASK_END:
            if (servo_limrun_ask_left(r, now_ms) == 0u) {
                servo_limrun_abort(r, SERVO_TEST_AB_NO_ANSWER, now_ms);
            }
            break;
        case SERVO_LIMRUN_PH_FIRST:
        case SERVO_LIMRUN_PH_ASK_MOVE:
        case SERVO_LIMRUN_PH_ASK_SERVO:
        case SERVO_LIMRUN_PH_CENTER:
            ask_step(r, now_ms, in);
            break;
        case SERVO_LIMRUN_PH_RETURN:
            if (!in->live) {
                servo_limrun_abort(r, SERVO_TEST_AB_DISARMED, now_ms);
            } else if (!servo_ramp_moving(&r->ramp)
                       && due(now_ms, r->phase_ms, SERVO_RAMP_HOLD_MS)) {
                finish(r, r->end_verdict, SERVO_LIMRUN_WHY_NONE, now_ms);
            }
            break;
        case SERVO_LIMRUN_PH_ARM:
            if (in->live) {
                /* An ARM puts the pulse at PULSE CENTER. */
                servo_ramp_at(&r->ramp, r->cfg.center_us, now_ms);
                if (!r->searched) {
                    /* The read session is over: the first search. */
                    begin_search(r, SERVO_LIMRUN_LO, SERVO_LIMRUN_PH_SEARCH,
                                 now_ms);
                } else if (r->probe_side < 0) {
                    begin_check(r, now_ms);
                } else {
                    begin_search(r, (uint8_t)r->probe_side,
                                 SERVO_LIMRUN_PH_PROBE, now_ms);
                }
            } else if (due(now_ms, r->phase_ms, SERVO_LIMRUN_BENCH_OF(&r->cfg))) {
                limrun_abort_why(r, SERVO_LIMRUN_WHY_BENCH, now_ms);
            }
            break;
        default:
            break;
        }
    }
    if (out == NULL) {
        return;
    }
    *out = r->pend;
    memset(&r->pend, 0, sizeof(r->pend));
    if (servo_limrun_running(r) && (out->write || out->pulses)) {
        r->in_flight = true;
    }
    if (servo_limrun_running(r)) {
        /* On the way to a search's position, or to PULSE CENTER. */
        command_step(r, now_ms, out);
    }
}
