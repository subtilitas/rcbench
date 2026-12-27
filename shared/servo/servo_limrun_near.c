/**
 * @file
 * @brief LIMIT RUN's ends near the center: which of them wait for a person's
 *        word, the ask, and the way on or out (servo_limrun.h, "An end near
 *        the center").
 *
 * The one rule this file holds: a supply switched off for the ask comes on
 * again only by the CONNECT that follows a 2s hold.  So an answer that came
 * with no hold never goes on by itself (go_due).
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_limrun_int.h"

/** @brief The value a register's whole travel counts by: the one read, or
 *         where that is more the one before a failed run that may have been on
 *         this servo.
 *  @param r Run state.  @param reg SERVO_LIMRUN_LEFT or SERVO_LIMRUN_RIGHT.
 *  @return the register's value the travel counts by */
static uint16_t whole(const servo_limrun_t *r, unsigned reg)
{
    const uint16_t now = r->servo.angle[reg], was = r->servo.wide[reg];
    return was > now ? was : now;
}

unsigned limrun_reg_first(const servo_limrun_t *r, uint8_t side)
{
    const servo_limrun_servo_t *sv = &r->servo;
    if (sv->base[0] != 0u) {
        for (unsigned g = 0; g < 2u; ++g) {
            if (sv->base_side[g] >= 0) {
                return sv->base_side[g] == (int8_t)side ? g : 1u - g;
            }
        }
    }
    return (uint32_t)sv->angle[SERVO_LIMRUN_LEFT] * whole(r, SERVO_LIMRUN_RIGHT)
                   <= (uint32_t)sv->angle[SERVO_LIMRUN_RIGHT]
                          * whole(r, SERVO_LIMRUN_LEFT)
               ? (unsigned)SERVO_LIMRUN_LEFT : (unsigned)SERVO_LIMRUN_RIGHT;
}

/** @brief The row that found a side's end last.
 *  @param r Run state.  @param side The side.  @return from 1; 0 for none */
static uint16_t row_of(const servo_limrun_t *r, uint8_t side)
{
    for (uint16_t i = r->rows_n; i > 0u; --i) {
        if (r->rows[i - 1u].side == side
            && r->rows[i - 1u].state == (uint8_t)SERVO_LIMRUN_ROW_BOUND) {
            return i;
        }
    }
    return 0u;
}

/** @brief Whether the side a register limits is known: found by a write of
 *         this run or of a failed one before it.
 *  @param r Run state.
 *  @return true when the side a register limits is known */
static bool side_known(const servo_limrun_t *r)
{
    return r->mapped
           || (r->servo.base[0] != 0u
               && (r->servo.base_side[0] >= 0 || r->servo.base_side[1] >= 0));
}

bool limrun_end_near(servo_limrun_t *r, const servo_limrun_side_t *res,
                     uint8_t side, unsigned reg, uint16_t v)
{
    servo_limrun_end_t *e = &r->end[side];
    servo_limrun_servo_t now = r->servo;
    memcpy(now.pulse_dus, r->pulse_now, sizeof(now.pulse_dus));
    /* With the register at v in the search, the end's share of the side's
     * pulses counts v / whole of the travel. */
    const int64_t end = (int64_t)servo_limrun_dist(&now, side, res->limit_us)
                        * v;
    const int64_t span = span_now(r, side);
    const uint16_t of = whole(r, reg);
    const int64_t full = span * of;
    const bool in = end > 0 && full > 0;
    const int64_t pct = in ? end * 100 / full : 0;
    const bool ask = e->asked != (uint8_t)SERVO_LIMRUN_END_WRITE
                     && end * 100 < full * (int64_t)SERVO_LIMRUN_ASK_PCT;
    if (e->judged && !ask) {
        return false;               /* as judged before the first write */
    }
    e->judged = true;
    e->known  = side_known(r);
    e->reg    = (uint8_t)reg;
    e->pct    = (uint8_t)(pct > 100 ? 100 : pct);
    e->us     = res->limit_us;
    e->value  = in ? (uint16_t)(end / span) : 0u;
    e->of     = of;
    e->row    = row_of(r, side);
    if (ask) {
        e->asked = (uint8_t)SERVO_LIMRUN_END_WAITS;
    }
    return ask;
}

bool limrun_ask_waits(const servo_limrun_t *r)
{
    return r->end[0].asked == (uint8_t)SERVO_LIMRUN_END_WAITS
           || r->end[1].asked == (uint8_t)SERVO_LIMRUN_END_WAITS;
}

void limrun_ask_begin(servo_limrun_t *r, uint32_t now_ms)
{
    r->phase       = SERVO_LIMRUN_PH_ASK_END;
    r->phase_ms    = now_ms;
    r->ask.kind    = (uint8_t)SERVO_ASK_END;
    r->ask.from_ms = now_ms;
    r->trial       = r->mapped;
    r->go_due      = false;
    r->no_side     = false;
    /* A D series session switches no supply on: its supply stays on. */
    const bool off = r->cfg.family != (uint8_t)SERVO_LIMRUN_FAM_HITEC_D;
    r->own_off     = off && r->sup_online && r->sup_out;
    r->off_seen    = false;
    r->pend.pause  = off;
}

/** @brief The answered run goes on: a session, which switches the supply on.
 *  @param r Run state.  @param now_ms Time, ms. */
static void go_on(servo_limrun_t *r, uint32_t now_ms)
{
    r->ask.kind = (uint8_t)SERVO_ASK_NONE;
    r->go_due   = false;
    /* A gap of the angle source while nothing was measured is none. */
    memset(&r->enc_gap, 0, sizeof(r->enc_gap));
    r->last_win_ms = now_ms;
    if (!r->mapped && !limrun_map_first(r, now_ms)) {
        return;
    }
    r->phase        = SERVO_LIMRUN_PH_CONNECT;
    r->phase_ms     = now_ms;
    r->pend.connect = true;
}

/** @brief Every side is answered: on, out, or the wait for a hold.
 *  @param r Run state.  @param held The last answer came with a 2s hold.
 *  @param now_ms Time, ms. */
static void settled(servo_limrun_t *r, bool held, uint32_t now_ms)
{
    const bool any = limrun_writes(r, SERVO_LIMRUN_LO)
                     || limrun_writes(r, SERVO_LIMRUN_HI);
    const bool left = limrun_refused(r, SERVO_LIMRUN_LO)
                      || limrun_refused(r, SERVO_LIMRUN_HI);
    /* The first write could go to the register of the side refused. */
    r->no_side = any && left && !side_known(r);
    const bool none = r->trial ? limrun_refused(r, r->side)
                               : !any || r->no_side;
    if (none) {
        limrun_fail(r, SERVO_LIMRUN_WHY_NEAR, now_ms);
    } else if (held) {
        go_on(r, now_ms);
    } else {
        r->go_due = true;
        r->go_ms  = now_ms;
    }
}

bool servo_limrun_answer_end(servo_limrun_t *r, uint8_t side, bool write_held,
                             uint32_t now_ms)
{
    if (!servo_limrun_running(r) || r->phase != SERVO_LIMRUN_PH_ASK_END
        || side > (uint8_t)SERVO_LIMRUN_HI
        || r->end[side].asked != (uint8_t)SERVO_LIMRUN_END_WAITS) {
        return false;
    }
    r->end[side].asked = (uint8_t)(write_held ? SERVO_LIMRUN_END_WRITE
                                              : SERVO_LIMRUN_END_REFUSED);
    if (!limrun_ask_waits(r)) {
        settled(r, write_held, now_ms);
    }
    return true;
}

uint32_t servo_limrun_ask_left(const servo_limrun_t *r, uint32_t now_ms)
{
    if (!servo_limrun_running(r) || r->phase != SERVO_LIMRUN_PH_ASK_END) {
        return 0u;
    }
    const uint32_t gone = now_ms - (r->go_due ? r->go_ms : r->ask.from_ms);
    const uint32_t all = r->go_due ? SERVO_ASK_GO_MS : SERVO_ASK_END_MS;
    return gone < all ? all - gone : 0u;
}

bool servo_limrun_all_or_none(const servo_limrun_t *r)
{
    return servo_limrun_running(r) && r->phase == SERVO_LIMRUN_PH_ASK_END
           && r->need[SERVO_LIMRUN_LO] && r->need[SERVO_LIMRUN_HI]
           && !side_known(r);
}

bool servo_limrun_go(servo_limrun_t *r, uint32_t now_ms)
{
    if (!servo_limrun_running(r) || !r->go_due) {
        return false;
    }
    go_on(r, now_ms);
    return true;
}

bool limrun_ask_supply(servo_limrun_t *r, const servo_test_reading_t *s,
                       uint32_t now_ms)
{
    if (r->phase != SERVO_LIMRUN_PH_ASK_END || !r->own_off) {
        return false;               /* on as before: held to what it was */
    }
    if ((int32_t)(s->taken_ms - r->phase_ms) <= 0) {
        return true;                /* from before the ask */
    }
    if (!s->online) {
        servo_limrun_abort(r, SERVO_TEST_AB_SUPPLY_LOST, now_ms);
    } else if (s->trip != 0u) {
        servo_limrun_abort(r, SERVO_TEST_AB_TRIPPED, now_ms);
    } else if (!s->output) {
        r->off_seen = true;
    } else if (r->off_seen
               || (uint32_t)(s->taken_ms - r->phase_ms)
                      >= SERVO_LIMRUN_BENCH_MS) {
        /* On again by another hand, or the OFF did nothing. */
        limrun_abort_why(r, SERVO_LIMRUN_WHY_SUPPLY_CHANGED, now_ms);
    }
    return true;
}

servo_str_t servo_limrun_end_str(const servo_limrun_t *r, uint8_t side)
{
    const servo_limrun_end_t *e = &r->end[side];
    if (r->no_side && limrun_writes(r, side)) {
        return SERVO_STR_L_END_NO_SIDE;
    }
    switch (e->asked) {
    case SERVO_LIMRUN_END_WAITS:   return SERVO_STR_L_END_NO_ANSWER;
    case SERVO_LIMRUN_END_REFUSED: return SERVO_STR_L_END_REFUSED;
    case SERVO_LIMRUN_END_WRITE:
        return r->stage[side] == (uint8_t)ST_DONE ? SERVO_STR_L_END_WRITTEN
                                                  : SERVO_STR_L_END_ALLOWED;
    default:                       return SERVO_STR_L_END_NOT_ASKED;
    }
}
