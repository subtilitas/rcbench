/**
 * @file
 * @brief FINE CENTER's states; see servo_fine.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_fine.h"

#include <stddef.h>
#include <string.h>

/** @brief Whether @p ms have passed.  @param now_ms The time, ms.
 *  @param from_ms Since, ms.  @param ms How long.  @return It. */
static bool due(uint32_t now_ms, uint32_t from_ms, uint32_t ms)
{
    return (int32_t)(now_ms - from_ms) >= (int32_t)ms;
}

/** @brief To a state.  @param f The run.  @param s The state.
 *  @param now_ms The time, ms. */
static void go(servo_fine_t *f, servo_fine_state_t s, uint32_t now_ms)
{
    f->state    = (uint8_t)s;
    f->since_ms = now_ms;
    f->rest     = false;
}

/** @brief The programmer has the port and the supply.
 *  @param f The run.  @return true then */
static bool session(const servo_fine_t *f)
{
    return f->state >= (uint8_t)SERVO_FINE_CONNECT
           && f->state <= (uint8_t)SERVO_FINE_LEAVE;
}

/** @brief Over: SAFE and the supply off, whatever it ended by.
 *  @param f The run.  @param why The reason. */
static void finish(servo_fine_t *f, servo_fine_end_t why)
{
    f->state = (uint8_t)SERVO_FINE_DONE;
    f->end   = (uint8_t)why;
    f->us    = 0;
    f->walk  = false;
    if (f->sent) {
        f->sent = false;
        f->held = (uint8_t)SERVO_FINE_HELD_UNKNOWN;
    }
    memset(&f->pend, 0, sizeof(f->pend));
    f->pend.safe = true;
    f->pend.off  = true;
}

/**
 * @brief @p num / @p den, rounded to the nearest.
 * @param num The dividend.
 * @param den The divisor, over 0.
 * @return The quotient.
 */
static int64_t rounded(int64_t num, int64_t den)
{
    return (num >= 0 ? num + den / 2 : num - den / 2) / den;
}

bool servo_fine_neutral(const servo_fine_read_t *r, uint16_t center_us,
                        int d_us, servo_fine_sign_t sign, uint16_t *dus)
{
    if (r == NULL || dus == NULL || sign == SERVO_FINE_SIGN_NONE
        || r->lower_dus >= r->neutral_dus || r->neutral_dus >= r->upper_dus) {
        return false;
    }
    const int64_t n = r->neutral_dus, c = 10 * (int64_t)center_us;
    const int64_t p = c + 10 * (int64_t)d_us;
    int64_t to = n + 10 * (int64_t)d_us;
    if (sign == SERVO_FINE_SIGN_PULSE) {
        /* f = (p - n) / (e - n) is the share of the side's travel at the
         * pulse p, e the end of the side p lies on.  The new center x has
         * the same share at c: (c - x) / (e - x) = f. */
        const int64_t e = p >= n ? r->upper_dus : r->lower_dus;
        if (e == p) {
            return false;       /* the whole side: no center has it at c */
        }
        to = rounded((c * (e - n) - e * (p - n)) * ((e > p) ? 1 : -1),
                     (e - p) * ((e > p) ? 1 : -1));
    }
    if (to < SERVO_FINE_MIN_DUS || to > SERVO_FINE_MAX_DUS) {
        return false;
    }
    *dus = (uint16_t)to;
    return true;
}

bool servo_fine_running(const servo_fine_t *f)
{
    return f != NULL && f->state != (uint8_t)SERVO_FINE_IDLE
           && f->state != (uint8_t)SERVO_FINE_DONE;
}

bool servo_fine_driven(const servo_fine_t *f)
{
    return servo_fine_running(f)
           && (f->state <= (uint8_t)SERVO_FINE_HOLD
               || f->state == (uint8_t)SERVO_FINE_CHECK);
}

uint16_t servo_fine_pulse(const servo_fine_t *f)
{
    return (uint16_t)((int)f->center_us
                      + (f->state == (uint8_t)SERVO_FINE_HOLD ? f->us : 0));
}

bool servo_fine_start(servo_fine_t *f, uint16_t center_us,
                      servo_fine_sign_t sign, uint32_t now_ms)
{
    if (f == NULL || servo_fine_running(f)) {
        return false;
    }
    memset(f, 0, sizeof(*f));
    f->center_us = center_us;
    f->sign      = (uint8_t)sign;
    f->win_ms    = now_ms;
    f->pend.arm  = true;
    go(f, SERVO_FINE_ARM, now_ms);
    return true;
}

/** @brief A state a person looks at: its time without a touch counts.
 *  @param f The run.  @return true for HOLD and CHECK */
static bool waits(const servo_fine_t *f)
{
    return f->state == (uint8_t)SERVO_FINE_HOLD
           || f->state == (uint8_t)SERVO_FINE_CHECK;
}

unsigned servo_fine_left_s(const servo_fine_t *f, uint32_t now_ms)
{
    if (f == NULL || !waits(f)) {
        return 0u;
    }
    const uint32_t gone = now_ms - f->touch_ms;
    if (gone >= SERVO_FINE_IDLE_MS) {
        return 1u;
    }
    const uint32_t left = SERVO_FINE_IDLE_MS - gone;
    return left > SERVO_FINE_LAST_MS ? 0u : (unsigned)((left + 999u) / 1000u);
}

/** @brief A step back to 0 when one is due.  @param f The run.
 *  @param now_ms The time, ms. */
static void walk_tick(servo_fine_t *f, uint32_t now_ms)
{
    if (!f->walk || !due(now_ms, f->walk_ms, SERVO_FINE_WALK_MS)) {
        return;
    }
    f->walk_ms = now_ms;
    const int by = f->us > 0 ? -SERVO_FINE_STEP_US : SERVO_FINE_STEP_US;
    f->us   = (int8_t)(f->us + by);
    f->walk = f->us != 0;
}

/** @brief What the state waits for.  @param f The run.  @param in The bench.
 *  @param now_ms The time, ms. */
static void state_tick(servo_fine_t *f, const servo_fine_in_t *in,
                       uint32_t now_ms)
{
    switch ((servo_fine_state_t)f->state) {
    case SERVO_FINE_ARM:
        if (in->armed) {
            go(f, SERVO_FINE_CENTER, now_ms);
        } else if (due(now_ms, f->since_ms, SERVO_FINE_BENCH_MS)) {
            finish(f, SERVO_FINE_END_BENCH);
        }
        break;
    case SERVO_FINE_CENTER:
        if (due(now_ms, f->since_ms, SERVO_FINE_REST_MAX_MS)) {
            finish(f, SERVO_FINE_END_REST);
        }
        break;
    case SERVO_FINE_HOLD:
    case SERVO_FINE_CHECK:
        if (due(now_ms, f->touch_ms, SERVO_FINE_IDLE_MS)) {
            finish(f, SERVO_FINE_END_IDLE);
        } else {
            walk_tick(f, now_ms);
        }
        break;
    case SERVO_FINE_SAFE:
        if (!in->armed) {
            f->pend.connect = true;
            go(f, SERVO_FINE_CONNECT, now_ms);
        } else if (due(now_ms, f->since_ms, SERVO_FINE_BENCH_MS)) {
            finish(f, SERVO_FINE_END_BENCH);
        }
        break;
    default:
        if (session(f) && due(now_ms, f->since_ms, SERVO_FINE_PROG_MS)) {
            finish(f, f->state == (uint8_t)SERVO_FINE_CONNECT
                          ? SERVO_FINE_END_CONNECT
                      : f->state == (uint8_t)SERVO_FINE_WRITE
                          ? SERVO_FINE_END_WRITE : SERVO_FINE_END_LEAVE);
        }
        break;
    }
}

void servo_fine_tick(servo_fine_t *f, const servo_fine_in_t *in,
                     uint32_t now_ms)
{
    if (!servo_fine_running(f) || in == NULL) {
        return;
    }
    const bool drives = servo_fine_driven(f)
                        && f->state != (uint8_t)SERVO_FINE_ARM;
    if (!session(f) && !in->supply) {
        finish(f, SERVO_FINE_END_SUPPLY);
    } else if (drives && !in->armed) {
        finish(f, SERVO_FINE_END_BENCH);
    } else if (drives && in->ack_age_ms > SERVO_FINE_ACK_MS) {
        finish(f, SERVO_FINE_END_PULSE);
    } else if (due(now_ms, f->win_ms, SERVO_FINE_WIN_MS)) {
        finish(f, SERVO_FINE_END_METER);
    } else {
        state_tick(f, in, now_ms);
    }
}

/** @brief A current's magnitude.  @param ma It, mA.  @return It, mA. */
static int32_t mag(int16_t ma)
{
    return ma < 0 ? -(int32_t)ma : (int32_t)ma;
}

/** @brief CENTER: at rest once the means held together.
 *  @param f The run.  @param ma The window's mean, mA.  @param at Its time,
 *  ms. */
static void rest_window(servo_fine_t *f, int32_t ma, uint32_t at)
{
    if (!due(at, f->since_ms, SERVO_FINE_SETTLE_MS)) {
        return;
    }
    const int32_t lo = (f->rest && f->rest_lo < ma) ? f->rest_lo : ma;
    const int32_t hi = (f->rest && f->rest_hi > ma) ? f->rest_hi : ma;
    if (!f->rest || hi - lo > SERVO_FINE_REST_MA) {
        f->rest    = true;
        f->rest_ms = at;
        f->rest_lo = ma;
        f->rest_hi = ma;
        return;
    }
    f->rest_lo = lo;
    f->rest_hi = hi;
    if (due(at, f->rest_ms, SERVO_FINE_REST_MS)) {
        f->touch_ms = at;
        go(f, f->read ? SERVO_FINE_CHECK : SERVO_FINE_HOLD, at);
    }
}

void servo_fine_window(servo_fine_t *f, const servo_test_win_t *w)
{
    if (!servo_fine_running(f) || w == NULL || !w->current) {
        return;
    }
    const uint32_t at = w->taken_ms;
    const int32_t mean = mag(w->mean_ma);
    f->win_ms = at;
    if (w->clipped != 0u) {
        finish(f, SERVO_FINE_END_METER);
        return;
    }
    if (mag(w->max_ma) >= SERVO_FINE_HARD_MA
        || mag(w->min_ma) >= SERVO_FINE_HARD_MA
        || mean >= SERVO_FINE_HARD_MA) {
        finish(f, SERVO_FINE_END_PUSH);
        return;
    }
    if (mean <= SERVO_FINE_PUSH_MA) {
        f->push = false;
    } else if (!f->push) {
        f->push    = true;
        f->push_ms = at - SERVO_TEST_WIN_MS;
    }
    if (f->push && due(at, f->push_ms, SERVO_FINE_PUSH_MS)) {
        finish(f, SERVO_FINE_END_PUSH);
    } else if (f->state == (uint8_t)SERVO_FINE_CENTER) {
        rest_window(f, mean, at);
    }
}

/* --------------------------------------------------------------- a person */

void servo_fine_touch(servo_fine_t *f, uint32_t now_ms)
{
    if (servo_fine_running(f)) {
        f->touch_ms = now_ms;
    }
}

bool servo_fine_key(servo_fine_t *f, bool up, uint32_t now_ms)
{
    if (f == NULL || f->state != (uint8_t)SERVO_FINE_HOLD) {
        return false;
    }
    f->touch_ms = now_ms;
    f->walk     = false;
    const int to = f->us + (up ? SERVO_FINE_STEP_US : -SERVO_FINE_STEP_US);
    if (to > SERVO_FINE_MOST_US || to < -SERVO_FINE_MOST_US) {
        return false;
    }
    f->us = (int8_t)to;
    return true;
}

bool servo_fine_zero(servo_fine_t *f, uint32_t now_ms)
{
    if (f == NULL || f->state != (uint8_t)SERVO_FINE_HOLD || f->us == 0) {
        return false;
    }
    f->touch_ms = now_ms;
    if (!f->walk) {
        f->walk    = true;
        f->walk_ms = now_ms - SERVO_FINE_WALK_MS;   /* the first at once */
    }
    return true;
}

/** @brief The session begins with SAFE.  @param f The run.
 *  @param now_ms The time, ms. */
static void to_session(servo_fine_t *f, uint32_t now_ms)
{
    f->pend.safe = true;
    go(f, SERVO_FINE_SAFE, now_ms);
}

bool servo_fine_write(servo_fine_t *f, uint32_t now_ms)
{
    if (f == NULL || f->state != (uint8_t)SERVO_FINE_HOLD || f->us == 0
        || f->walk) {
        return false;
    }
    f->back = false;
    to_session(f, now_ms);
    return true;
}

bool servo_fine_adjust(servo_fine_t *f, uint32_t now_ms)
{
    if (f == NULL || f->state != (uint8_t)SERVO_FINE_CHECK) {
        return false;
    }
    f->us       = 0;
    f->touch_ms = now_ms;
    go(f, SERVO_FINE_HOLD, now_ms);
    return true;
}

bool servo_fine_back(servo_fine_t *f, uint32_t now_ms)
{
    if (f == NULL || f->state != (uint8_t)SERVO_FINE_CHECK
        || f->held != (uint8_t)SERVO_FINE_HELD_NEW) {
        return false;
    }
    f->back = true;
    to_session(f, now_ms);
    return true;
}

bool servo_fine_straight(servo_fine_t *f)
{
    if (f == NULL || !waits(f) || f->us != 0) {
        return false;
    }
    finish(f, SERVO_FINE_END_STRAIGHT);
    return true;
}

void servo_fine_stop(servo_fine_t *f, servo_fine_end_t why)
{
    if (servo_fine_running(f)) {
        finish(f, why);
    }
}

/* ----------------------------------------------------------- the session */

/** @brief Whether two centers are one.  @param a 0.1us.  @param b 0.1us.
 *  @return true within SERVO_FINE_SAME_DUS */
static bool same(uint16_t a, uint16_t b)
{
    const int d = (int)a - (int)b;
    return d <= SERVO_FINE_SAME_DUS && d >= -SERVO_FINE_SAME_DUS;
}

void servo_fine_connected(servo_fine_t *f, const servo_fine_read_t *r,
                          uint32_t now_ms)
{
    if (f == NULL || f->state != (uint8_t)SERVO_FINE_CONNECT) {
        return;
    }
    if (r == NULL || (f->read && !same(r->neutral_dus, f->now_dus))) {
        /* None, or another one than this run wrote. */
        finish(f, SERVO_FINE_END_CONNECT);
        return;
    }
    if (!f->read) {
        f->read    = true;
        f->was_dus = r->neutral_dus;
    }
    f->now_dus = r->neutral_dus;
    uint16_t to = f->was_dus;
    if (!f->back
        && !servo_fine_neutral(r, f->center_us, f->us,
                               (servo_fine_sign_t)f->sign, &to)) {
        finish(f, SERVO_FINE_END_RANGE);
        return;
    }
    f->pend.write = true;
    f->pend.dus   = to;
    f->sent       = true;
    go(f, SERVO_FINE_WRITE, now_ms);
}

void servo_fine_written(servo_fine_t *f, const servo_fine_read_t *r,
                        uint32_t now_ms)
{
    if (f == NULL || f->state != (uint8_t)SERVO_FINE_WRITE) {
        return;
    }
    if (r == NULL) {
        finish(f, SERVO_FINE_END_WRITE);    /* sent stands: not known */
        return;
    }
    f->sent    = false;
    f->now_dus = r->neutral_dus;
    f->held    = (uint8_t)(same(f->now_dus, f->was_dus)
                               ? SERVO_FINE_HELD_OLD : SERVO_FINE_HELD_NEW);
    if (!same(f->now_dus, f->pend.dus)) {
        finish(f, SERVO_FINE_END_WRITE);
        return;
    }
    f->wrote_us   = f->back ? 0 : f->us;
    f->pend.leave = true;
    go(f, SERVO_FINE_LEAVE, now_ms);
}

void servo_fine_left(servo_fine_t *f, bool ok, uint32_t now_ms)
{
    if (f == NULL || f->state != (uint8_t)SERVO_FINE_LEAVE) {
        return;
    }
    if (!ok) {
        finish(f, SERVO_FINE_END_LEAVE);
        return;
    }
    f->us       = 0;
    f->push     = false;
    f->win_ms   = now_ms;
    f->pend.arm = true;
    go(f, SERVO_FINE_ARM, now_ms);
}
