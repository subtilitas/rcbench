/**
 * @file
 * @brief ARM + START's steps.  See servo_start_seq.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_start_seq.h"

#include <stddef.h>
#include <string.h>

void servo_seq_init(servo_seq_t *q)
{
    if (q != NULL) {
        memset(q, 0, sizeof(*q));
    }
}

bool servo_seq_begin(servo_seq_t *q, const servo_seq_need_t *need,
                     uint32_t now_ms)
{
    if (q == NULL || need == NULL || servo_seq_busy(q)) {
        return false;
    }
    memset(q, 0, sizeof(*q));
    q->need    = *need;
    q->step    = (uint8_t)SERVO_SEQ_CLEAR;
    q->step_ms = now_ms;
    return true;
}

bool servo_seq_busy(const servo_seq_t *q)
{
    return q != NULL && q->step != (uint8_t)SERVO_SEQ_IDLE;
}

servo_seq_step_t servo_seq_step_now(const servo_seq_t *q)
{
    if (q == NULL) {
        return SERVO_SEQ_IDLE;
    }
    /* Without a CLEAR the step is not shown: the first one is PORT PWM. */
    if (q->step == (uint8_t)SERVO_SEQ_CLEAR && !q->need.clear) {
        return SERVO_SEQ_PWM;
    }
    return (servo_seq_step_t)q->step;
}

servo_seq_part_t servo_seq_part(const servo_seq_t *q)
{
    return (q != NULL) ? (servo_seq_part_t)q->part : SERVO_SEQ_PART_NONE;
}

servo_seq_why_t servo_seq_why(const servo_seq_t *q)
{
    return (q != NULL) ? (servo_seq_why_t)q->why : SERVO_SEQ_WHY_NONE;
}

/**
 * @brief The supply part the run needs: PROG 5V before the PD mini.
 * @param n what the run needs
 * @return the part; SERVO_SEQ_PART_NONE when the run needs no supply
 */
static servo_seq_part_t supply_part(const servo_seq_need_t *n)
{
    if (n->prog_5v) {
        return SERVO_SEQ_PART_PROG_5V;
    }
    return n->pd_mini ? SERVO_SEQ_PART_PD_MINI : SERVO_SEQ_PART_NONE;
}

/**
 * @brief The first part asked for that does not read back ON: the supply
 *        before the pulse, which comes only with it on the carrier.
 * @param n what the run needs
 * @param in what the bench reads
 * @return the part; SERVO_SEQ_PART_NONE when every one reads ON
 */
static servo_seq_part_t missing(const servo_seq_need_t *n,
                                const servo_seq_in_t *in)
{
    if (n->prog_5v && !in->p5_on) {
        return SERVO_SEQ_PART_PROG_5V;
    }
    if (n->pd_mini && !in->pd_on) {
        return SERVO_SEQ_PART_PD_MINI;
    }
    if (n->port_pwm && !in->pwm_on) {
        return SERVO_SEQ_PART_PWM;
    }
    return SERVO_SEQ_PART_NONE;
}

/**
 * @brief The part the step under way names when it fails for a reason
 *        other than its time.
 * @param q the sequence
 * @param in what the bench reads; NULL for none
 * @return the part
 */
static servo_seq_part_t part_now(const servo_seq_t *q,
                                 const servo_seq_in_t *in)
{
    switch ((servo_seq_step_t)q->step) {
    case SERVO_SEQ_CLEAR:
        /* Not shown without a CLEAR: the first step shown is PORT PWM. */
        return q->need.clear ? SERVO_SEQ_PART_CLEAR : SERVO_SEQ_PART_PWM;
    case SERVO_SEQ_PWM:
        return SERVO_SEQ_PART_PWM;
    case SERVO_SEQ_SUPPLY: {
        const servo_seq_part_t p = supply_part(&q->need);
        return (p != SERVO_SEQ_PART_NONE) ? p : SERVO_SEQ_PART_PWM;
    }
    case SERVO_SEQ_READBACK: {
        const servo_seq_part_t p = (in != NULL) ? missing(&q->need, in)
                                                : supply_part(&q->need);
        if (p != SERVO_SEQ_PART_NONE) {
            return p;
        }
        return q->need.port_pwm ? SERVO_SEQ_PART_PWM
                                : supply_part(&q->need);
    }
    case SERVO_SEQ_ARM:
        return SERVO_SEQ_PART_ARM;
    default:
        return SERVO_SEQ_PART_RUN;
    }
}

/**
 * @brief The sequence ends failed at the step under way.
 * @param q    the sequence
 * @param part what it names
 * @param why  why
 * @param d    receives all_off
 */
static void fail(servo_seq_t *q, servo_seq_part_t part, servo_seq_why_t why,
                 servo_seq_do_t *d)
{
    q->part = (uint8_t)part;
    q->why  = (uint8_t)why;
    q->step = (uint8_t)SERVO_SEQ_IDLE;
    q->done = false;
    d->all_off = true;
}

/**
 * @brief Whether the time since @p from_ms has reached @p limit: it is up at
 *        the limit itself.
 * @param now_ms the time, ms
 * @param from_ms when the span began, ms
 * @param limit its length, ms
 * @return true from the limit on, across a counter wrap
 */
static bool up(uint32_t now_ms, uint32_t from_ms, uint32_t limit)
{
    return (uint32_t)(now_ms - from_ms) >= limit;
}

/**
 * @brief The part a refusal names: the caller's, else the step's own.
 * @param q the sequence
 * @param in what the bench reads
 * @return the part
 */
static servo_seq_part_t refused_part(const servo_seq_t *q,
                                     const servo_seq_in_t *in)
{
    if (in->refused_part != (uint8_t)SERVO_SEQ_PART_NONE
        && in->refused_part < (uint8_t)SERVO_SEQ_PARTS) {
        return (servo_seq_part_t)in->refused_part;
    }
    return part_now(q, in);
}

/**
 * @brief The part READ-BACK names when its time runs out with every part
 *        ON: the reading it waited for belongs to the supply.
 * @param q the sequence
 * @return the part
 */
static servo_seq_part_t settle_part(const servo_seq_t *q)
{
    const servo_seq_part_t p = supply_part(&q->need);
    return (p != SERVO_SEQ_PART_NONE) ? p : SERVO_SEQ_PART_PWM;
}

/**
 * @brief Whether READ-BACK has the reading it waits for: one that began
 *        when or after every part read ON, or none needed.
 * @param q the sequence
 * @param in what the bench reads
 * @return true when READ-BACK has the reading it waits for
 */
static bool settled(const servo_seq_t *q, const servo_seq_in_t *in)
{
    if (!q->need.settle) {
        return true;
    }
    return in->reading
           && (int32_t)(in->reading_from_ms - q->parts_ms) >= 0;
}

/**
 * @brief Whether the IOmcu reports its failsafe: latched, or the heartbeat
 *        not trusted.  Either refuses every supply's ON and switches an
 *        output on off (safety_gate_supply_ok()).
 * @param in what the bench reads
 * @return true when the IOmcu reports its failsafe
 */
static bool failsafe(const servo_seq_in_t *in)
{
    return in->latched || in->line_out;
}

/**
 * @brief Whether the run needs a supply the steps switch: PROG 5V or the
 *        PD mini's output.
 * @param n what the run needs
 * @return true when the run needs a supply the steps switch
 */
static bool needs_supply(const servo_seq_need_t *n)
{
    return n->prog_5v || n->pd_mini;
}

/**
 * @brief Step 0: CLEAR asked once where the run needs it, then the
 *        failsafe and the heartbeat reading clear within
 *        SERVO_SEQ_CLEAR_MS; the time first.
 * @param q      the sequence
 * @param now_ms the time, ms
 * @param in     what the bench reads
 * @param d      receives what to do
 * @return true when the step is over and PORT PWM follows in this call
 */
static bool clear_step(servo_seq_t *q, uint32_t now_ms,
                       const servo_seq_in_t *in, servo_seq_do_t *d)
{
    if (!q->need.clear) {
        return true;
    }
    if (!q->clear_asked) {
        d->clear       = true;
        q->clear_asked = true;
        q->step_ms     = now_ms;
        return false;
    }
    if (up(now_ms, q->step_ms, SERVO_SEQ_CLEAR_MS)) {
        fail(q, SERVO_SEQ_PART_CLEAR, SERVO_SEQ_WHY_FAILSAFE, d);
        return false;
    }
    return !failsafe(in);
}

/**
 * @brief Step 3: every part ON, then the reading after it, then the
 *        caller's checks; the time first.
 * @param q      the sequence
 * @param now_ms the time, ms
 * @param in     what the bench reads
 * @param d      receives what to do
 * @return true when the step is over and ARM follows
 */
static bool readback(servo_seq_t *q, uint32_t now_ms,
                     const servo_seq_in_t *in, servo_seq_do_t *d)
{
    const servo_seq_part_t miss = missing(&q->need, in);
    if (up(now_ms, q->step_ms, SERVO_SEQ_READBACK_MS)) {
        if (miss != SERVO_SEQ_PART_NONE) {
            fail(q, miss, SERVO_SEQ_WHY_TIMEOUT, d);
        } else if (in->refused) {
            fail(q, refused_part(q, in), SERVO_SEQ_WHY_REFUSED, d);
        } else {
            fail(q, settle_part(q), SERVO_SEQ_WHY_TIMEOUT, d);
        }
        return false;
    }
    /* The IOmcu refuses the supply's ON in its failsafe, or switches it
     * off: no read-back comes, and the failsafe is the reason. */
    if (needs_supply(&q->need) && failsafe(in)) {
        fail(q, supply_part(&q->need), SERVO_SEQ_WHY_FAILSAFE, d);
        return false;
    }
    if (miss != SERVO_SEQ_PART_NONE) {
        q->parts_on = false;
        return false;
    }
    if (!q->parts_on) {
        q->parts_on = true;
        q->parts_ms = now_ms;
    }
    if (!settled(q, in)) {
        return false;
    }
    /* A rail read low while the supply's output rises: the step's time
     * above judges it. */
    if (in->refused && in->rail_low) {
        return false;
    }
    if (in->refused) {
        fail(q, refused_part(q, in), SERVO_SEQ_WHY_REFUSED, d);
        return false;
    }
    q->readback_ms = now_ms - q->step_ms;
    return true;
}

void servo_seq_step(servo_seq_t *q, uint32_t now_ms,
                    const servo_seq_in_t *in, servo_seq_do_t *d)
{
    if (d == NULL) {
        return;
    }
    memset(d, 0, sizeof(*d));
    if (q == NULL || in == NULL || !servo_seq_busy(q)) {
        return;
    }
    /* READ-BACK judges a refusal on the reading it waits for; every other
     * step at once. */
    if (in->refused && q->step != (uint8_t)SERVO_SEQ_RUN
        && !(q->step == (uint8_t)SERVO_SEQ_READBACK && q->need.settle)) {
        fail(q, refused_part(q, in), SERVO_SEQ_WHY_REFUSED, d);
        return;
    }
    if (q->step == (uint8_t)SERVO_SEQ_CLEAR) {
        if (!clear_step(q, now_ms, in, d)) {
            return;
        }
        q->step = (uint8_t)SERVO_SEQ_PWM;
    }
    if (q->step == (uint8_t)SERVO_SEQ_PWM) {
        /* An ON the IOmcu refuses in its failsafe is not asked: the
         * failsafe is named before anything is switched. */
        if (failsafe(in)
            && ((q->need.prog_5v && !in->p5_on)
                || (q->need.pd_mini && !in->pd_on))) {
            fail(q, supply_part(&q->need), SERVO_SEQ_WHY_FAILSAFE, d);
            return;
        }
        if (q->need.port_pwm && !in->pwm_set) {
            d->set_pwm = true;
        }
        q->step = (uint8_t)SERVO_SEQ_SUPPLY;
    }
    if (q->step == (uint8_t)SERVO_SEQ_SUPPLY) {
        if (q->need.prog_5v && !in->p5_on) {
            d->p5_on = true;
        }
        if (q->need.pd_mini && !in->pd_on) {
            d->pd_on = true;
        }
        if (q->need.on_only) {
            q->step = (uint8_t)SERVO_SEQ_IDLE;
            q->done = true;
            return;
        }
        q->step     = (uint8_t)SERVO_SEQ_READBACK;
        q->step_ms  = now_ms;
        q->parts_on = false;
        /* The read-back's first look is the next call: an ON asked now has
         * not reached the bench yet. */
        if (d->set_pwm || d->p5_on || d->pd_on) {
            return;
        }
    }
    if (q->step == (uint8_t)SERVO_SEQ_READBACK) {
        if (!readback(q, now_ms, in, d)) {
            return;
        }
        q->step    = (uint8_t)SERVO_SEQ_ARM;
        q->step_ms = now_ms;
        if (!in->armed) {
            d->arm = true;
            q->arm_asked = true;
            return;
        }
    }
    if (q->step == (uint8_t)SERVO_SEQ_ARM) {
        /* The time first: an ARMED that came only after it fails. */
        if (up(now_ms, q->step_ms, q->need.arm_ms != 0u ? q->need.arm_ms
                                                     : SERVO_SEQ_ARMED_MS)) {
            fail(q, SERVO_SEQ_PART_ARM, SERVO_SEQ_WHY_TIMEOUT, d);
            return;
        }
        if (!in->armed) {
            return;
        }
        q->step    = (uint8_t)SERVO_SEQ_RUN;
        q->step_ms = now_ms;
    }
    if (q->step == (uint8_t)SERVO_SEQ_RUN) {
        /* Asked until the caller answers: a frame that cannot start it
         * asks again on the next. */
        d->start = true;
    }
}

void servo_seq_started(servo_seq_t *q, bool ok, servo_seq_do_t *d)
{
    if (d == NULL) {
        return;
    }
    memset(d, 0, sizeof(*d));
    if (q == NULL || q->step != (uint8_t)SERVO_SEQ_RUN) {
        return;
    }
    if (!ok) {
        fail(q, SERVO_SEQ_PART_RUN, SERVO_SEQ_WHY_REFUSED, d);
        return;
    }
    q->step = (uint8_t)SERVO_SEQ_IDLE;
    q->done = true;
}

void servo_seq_abort(servo_seq_t *q, servo_seq_why_t why, servo_seq_do_t *d)
{
    if (d == NULL) {
        return;
    }
    memset(d, 0, sizeof(*d));
    if (!servo_seq_busy(q)) {
        return;
    }
    fail(q, part_now(q, NULL),
         (why == SERVO_SEQ_WHY_NONE) ? SERVO_SEQ_WHY_STOP : why, d);
}

int servo_seq_number(const servo_seq_need_t *need, servo_seq_step_t step,
                     int *count)
{
    /* Whether each step shows: FAILSAFE CLEAR, PORT PWM and the supply
     * where needed, the read-back where either of the last two is. */
    const bool clr = (need != NULL) && need->clear;
    const bool pwm = (need == NULL) || need->port_pwm;
    const bool sup = (need == NULL) || need->prog_5v || need->pd_mini;
    const bool shows[SERVO_SEQ_STEPS] = { false, clr, pwm, sup, pwm || sup,
                                          true,  true };
    int n = 0, at = 0;
    for (int k = 1; k < (int)SERVO_SEQ_STEPS; ++k) {
        if (shows[k]) {
            ++n;
            if (k == (int)step) {
                at = n;
            }
        }
    }
    if (count != NULL) {
        *count = n;
    }
    return at;
}
