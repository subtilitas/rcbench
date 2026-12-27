/**
 * @file
 * @brief The KST programming session on a programming port: the way into and
 *        out of PWM.
 *
 * SPDX-License-Identifier: MIT
 */

#include "kst_port.h"

#include <stddef.h>
#include <string.h>

#include "kst_plan.h"
#include "link_crc.h"
#include "link_msg.h"
#include "link_pages_prog.h"

/** @brief The page carries the session's result as the core numbers it. */
_Static_assert(KST_SES_OK == 0 && KST_SES_BUSY == 1, "kst_ses_t on the page");
_Static_assert(KST_SES_ERR_NO_SERVO == 4 && KST_SES_ERR_NOT_IN_MODE == 5
               && KST_SES_ERR_READ == 6 && KST_SES_ERR_NO_BACKUP == 7
               && KST_SES_ERR_FINGERPRINT == 8 && KST_SES_ERR_LOCKED == 9
               && KST_SES_ERR_BAD_PLAN == 10 && KST_SES_ERR_UNCONFIRMED == 11
               && KST_SES_ERR_CHANGED == 12 && KST_SES_ERR_WRITE_FAILED == 13
               && KST_SES_ERR_ROLLED_BACK == 14 && KST_SES_ERR_TORN == 15
               && KST_SES_ERR_UNINTENDED == 16 && KST_SES_ERR_VERIFY == 17
               && KST_SES_ERR_DRIVER == 18 && KST_SES_ERR_ABORTED == 19,
               "kst_ses_t on the page");
_Static_assert(KST_F_COUNT <= 64, "the unlock set is 4 registers");
_Static_assert(KST_REG_COUNT == 2u * LINK_KS_IMAGE_REGS, "image registers");
_Static_assert(LINK_KS_W_IMAGE + LINK_KS_W_STAGED == LINK_KS_W_VIEW,
               "staged registers");

_Static_assert(LINK_KST_RESULT_SUPPLY > KST_SES_ERR_NO_PLAN,
               "the supply's result is no kst_ses_t");
_Static_assert(LINK_KS_W_SUPPLY_MV == LINK_KS_W_VIEW + 1
               && LINK_KS_W_SUPPLY_MA == LINK_KS_W_VIEW + 2
               && LINK_KS_W_LEAVE_MS == LINK_KS_W_VIEW + 3
               && LINK_KS_W_COUNT == LINK_KS_W_VIEW + 4,
               "the registers after the staged ones");

/** @brief No register: the value of fail_reg when none failed. */
#define NO_REG 0xFFu
/** @brief The frame count stops at this value (12 bits). */
#define FRAMES_MAX 0x0FFFu

/** @brief Where a wait for the supply is. */
enum {
    SUP_NONE = 0, /**< no supply in this step */
    SUP_OFF,      /**< waits for the read that shows it off */
    SUP_ON,       /**< waits for the read that shows it on */
    SUP_TIMED,    /**< read; the time after it runs from t1_ms */
};

/** @brief Why PROGRAMMING is left once the session has ended. */
enum {
    LEAVE_NONE = 0, /**< it is not left */
    LEAVE_ASKED,  /**< POWER_CYCLED or REBOOT */
    LEAVE_FORCED, /**< the supply went off under the port */
};

/* --- the driver the session sees --------------------------------------------- */

/** @brief A frame starts only on a channel in PROGRAMMING and while the bench
 *        is
 * safe.  The first one marks the servo as possibly in programming mode.
 *
 * @param ctx       The port, as the driver's context.
 * @param frame     The frame to send.
 * @param window_ns The listen window in nanoseconds.
 * @return true when the driver takes the frame in PROGRAMMING with the bench
 *         safe.
 */
static bool drv_start(void *ctx, const kst_frame_t *frame, uint32_t window_ns)
{
    kst_port_t *p = (kst_port_t *)ctx;

    if (p->state != (uint8_t)LINK_KST_PROGRAMMING || p->safe == 0u
        || !p->hw.driver.start(p->hw.driver.ctx, frame, window_ns)) {
        return false;
    }
    p->framed = 1;
    if (p->frames < FRAMES_MAX) {
        p->frames++;
    }
    return true;
}

/**
 * @brief The session's poll, through the port's wire driver.
 *
 * @param ctx The port, as the driver's context.
 * @param out Receives the capture.
 * @return The driver's result: true when a capture is ready.
 */
static bool drv_poll(void *ctx, kst_capture_t *out)
{
    kst_port_t *p = (kst_port_t *)ctx;

    return p->hw.driver.poll(p->hw.driver.ctx, out);
}

/**
 * @brief The session's clock, through the port's wire driver.
 *
 * @param ctx The port, as the driver's context.
 * @return The driver's time in microseconds.
 */
static uint32_t drv_now(void *ctx)
{
    kst_port_t *p = (kst_port_t *)ctx;

    return p->hw.driver.now_us(p->hw.driver.ctx);
}

/**
 * @brief Start the session on a fresh model whose driver frames through this
 *        port.
 *
 * @param p The port.
 */
static void session_fresh(kst_port_t *p)
{
    kst_driver_t d;

    d.ctx = p;
    d.start = drv_start;
    d.poll = drv_poll;
    d.now_us = drv_now;
    (void)kst_session_init(&p->session, &d);
}

/* --- images on the page ------------------------------------------------------- */

/**
 * @brief Pack an image into LINK_KS_IMAGE_REGS registers, low byte first.
 *
 * @param img  The image.
 * @param regs Receives the registers.
 */
static void image_to_regs(const kst_image_t *img, uint16_t *regs)
{
    for (size_t k = 0; k < LINK_KS_IMAGE_REGS; ++k) {
        regs[k] = (uint16_t)(img->r[2u * k]
                             | ((uint16_t)img->r[2u * k + 1u] << 8));
    }
}

/**
 * @brief Unpack LINK_KS_IMAGE_REGS registers into an image, low byte first.
 *
 * @param regs The registers.
 * @param img  Receives the image.
 */
static void image_from_regs(const uint16_t *regs, kst_image_t *img)
{
    for (size_t k = 0; k < LINK_KS_IMAGE_REGS; ++k) {
        img->r[2u * k] = (uint8_t)(regs[k] & 0xFFu);
        img->r[2u * k + 1u] = (uint8_t)(regs[k] >> 8);
    }
}

/**
 * @brief The index of the lowest set bit of a register mask.
 *
 * @param mask One bit per register.
 * @return The index, 0 to KST_REG_COUNT - 1; NO_REG for an empty mask.
 */
static uint8_t lowest_bit(uint32_t mask)
{
    for (uint8_t i = 0; i < KST_REG_COUNT; ++i) {
        if ((mask & ((uint32_t)1 << i)) != 0u) {
            return i;
        }
    }
    return NO_REG;
}

/* --- the supply --------------------------------------------------------------- */

/**
 * @brief What the supply says; false with no PD mini answering.
 *
 * @param p The port.
 * @param v Receives the supply's view.
 * @return true when the PD mini is online.
 */
static bool supply_view(const kst_port_t *p, supply_port_view_t *v)
{
    memset(v, 0, sizeof(*v));
    if (p->hw.supply == NULL) {
        return false;
    }
    p->hw.supply(p->hw.ctx, v);
    return v->online;
}

/**
 * @brief Ask the supply off, when the build has one to switch.
 *
 * @param p The port.
 */
static void supply_off(kst_port_t *p)
{
    if (p->hw.supply_set != NULL) {
        (void)p->hw.supply_set(p->hw.ctx, false, 0u, 0u);
    }
}

/**
 * @brief The voltage a session asked for at @p mv runs at: an output that is on
 * is lowered to it or left, never raised.
 *
 * @param v  The supply's view.
 * @param mv The requested voltage in mV.
 * @return The voltage the output runs at, in mV.
 */
static uint16_t supply_runs_at(const supply_port_view_t *v, uint16_t mv)
{
    return (v->asked_on && v->set_mv < mv) ? v->set_mv : mv;
}

/**
 * @brief Whether the PD mini gives a servo in programming mode @p mv and @p ma.
 *
 * The cap under the input holds for the voltage the output runs at.
 *
 * @param v  The supply's view.
 * @param mv The voltage in mV.
 * @param ma The current limit in mA.
 * @return true when mv and ma are in range and the cap holds at the voltage the
 *         output runs at.
 */
static bool supply_range_ok(const supply_port_view_t *v, uint16_t mv,
                            uint16_t ma)
{
    if (mv < PDMINI_V_MIN_MV || mv > KST_PORT_SUPPLY_MAX_MV
        || ma < PDMINI_I_MIN_MA || ma > PDMINI_I_MAX_MA) {
        return false;
    }
    return v->vin_mv == 0u
           || (uint32_t)supply_runs_at(v, mv) + PDMINI_CAP_MV <= v->vin_mv;
}

/* --- operations --------------------------------------------------------------- */

/**
 * @brief Start an operation: record its code and set the result to BUSY.
 *
 * @param p  The port.
 * @param op The operation.
 */
static void op_begin(kst_port_t *p, link_kst_op_t op)
{
    p->op = (uint8_t)op;
    p->result = (uint8_t)KST_SES_BUSY;
    p->frames = 0;
    p->fail_reg = NO_REG;
    p->steps_done = 0;
    p->seen_step = 0;
    p->busy = 1;
    p->running = 0;
    p->then_leave = 0;
}

/**
 * @brief End the running operation with its result.
 *
 * @param p      The port.
 * @param result The session result.
 */
static void op_end(kst_port_t *p, kst_ses_t result)
{
    p->result = (uint8_t)result;
    p->busy = 0;
    p->running = 0;
}

/**
 * @brief The session's operation ended with @p r.
 *
 * @param p The port.
 * @param r The session's result.
 */
static void session_done(kst_port_t *p, kst_ses_t r)
{
    const kst_session_t *s = &p->session;

    p->steps_done = s->step_index;
    switch (r) {
    case KST_SES_ERR_WRITE_FAILED:
    case KST_SES_ERR_ROLLED_BACK:
    case KST_SES_ERR_TORN:
        p->fail_reg = p->seen_step < s->plan.n
                          ? s->plan.step[p->seen_step].reg : NO_REG;
        break;
    case KST_SES_ERR_READ:
        p->fail_reg = lowest_bit(s->bad_regs);
        break;
    case KST_SES_ERR_VERIFY:
    case KST_SES_ERR_CHANGED:
    case KST_SES_ERR_UNINTENDED:
        p->fail_reg = lowest_bit(s->diff_regs);
        break;
    default:
        p->fail_reg = NO_REG;
        break;
    }
    if (r == KST_SES_OK && p->op == (uint8_t)LINK_KST_OP_READ_ALL) {
        p->must_read = 0;
    }
    if (r == KST_SES_ERR_CHANGED) {
        /* The servo is not the one the session knows: nothing but a read
         * goes to it. */
        p->must_read = 1;
    }
    op_end(p, r);
    if (r == KST_SES_ERR_NO_PLAN) {
        /* The planner's verdict, as the page numbers it. */
        p->result = s->plan_result == (uint8_t)KST_PLAN_ERR_TOO_COMPLEX
                        ? (uint8_t)LINK_KST_RESULT_TOO_COMPLEX
                        : (uint8_t)LINK_KST_RESULT_NO_PATH;
    }
}

/**
 * @brief What a session function returned when asked to start.
 *
 * @param p The port.
 * @param r What the session function returned.
 */
static void session_started(kst_port_t *p, kst_ses_t r)
{
    if (r == KST_SES_BUSY) {
        p->running = 1;
    } else {
        session_done(p, r);
    }
}

/**
 * @brief Back to PWM: the driver closed, the pin the generator's.
 *
 * @param p The port.
 */
static void go_pwm(kst_port_t *p)
{
    const bool had_pin = p->has_pin != 0u;

    p->state = (uint8_t)LINK_KST_PWM;
    p->framed = 0;
    p->must_read = 0;
    p->leaving = LEAVE_NONE;
    p->has_pin = 0;
    p->sup = SUP_NONE;
    p->on_here = 0;
    p->watch = 0;
    p->from_pwm = 0;
    if (had_pin) {
        p->hw.give(p->hw.ctx);
    }
}

/**
 * @brief The way in ended before a frame went out: the supply as it was found.
 *
 * @param p      The port.
 * @param result The result to report, a KST_SES_* value.
 */
static void back_out(kst_port_t *p, uint8_t result)
{
    if (p->on_here != 0u) {
        supply_off(p);
    }
    go_pwm(p);
    p->result = result;
    p->busy = 0;
    p->running = 0;
}

/** @brief End the running operation.
 *
 * A frame on the wire is finished first; the
 * session ends at one of the next steps.
 *
 * @param p The port.
 */
static void cut(kst_port_t *p)
{
    if (p->running != 0u) {
        kst_session_abort(&p->session);
    }
}

/**
 * @brief Whether the port waits in LEAVING after a REBOOT's cycle (4.30), not
 *        after a LEAVE.
 *
 * @param p The port.
 * @return true in the wait that follows a cycle.
 */
static bool cycle_wait(const kst_port_t *p)
{
    return p->state == (uint8_t)LINK_KST_LEAVING
           && p->op == (uint8_t)LINK_KST_OP_REBOOT;
}

/**
 * @brief Apply a stop to the port, by its state.
 *
 * @param p The port.
 */
static void on_stop(kst_port_t *p)
{
    if (cycle_wait(p)) {
        /* The servo was without power and is in no mode: a stop releases
         * the pin.  Without a heartbeat the wait ends as RAIL_WAIT does,
         * with the supply off, in this pass's step of RAIL_WAIT. */
        if (p->safe == 0u) {
            p->state = (uint8_t)LINK_KST_RAIL_WAIT;
        } else {
            go_pwm(p);
            op_end(p, KST_SES_ERR_ABORTED);
        }
        return;
    }
    switch ((link_kst_state_t)p->state) {
    case LINK_KST_STOPPING:
    case LINK_KST_LOW:
        back_out(p, (uint8_t)KST_SES_ERR_ABORTED);
        break;
    case LINK_KST_LEAVING:
        /* The leave ends where a stop finds a port that holds a servo: in
         * PROGRAMMING, which this pass then steps. */
        p->state = (uint8_t)LINK_KST_PROGRAMMING;
        op_end(p, KST_SES_ERR_ABORTED);
        p->must_read = 1;
        break;
    case LINK_KST_PROGRAMMING:
        cut(p);
        if (p->framed != 0u) {
            p->must_read = 1;
        }
        break;
    case LINK_KST_RAIL_OFF:
        /* A heartbeat or a link lost in the cycle takes its ON for good:
         * back in time for RAIL_OFF's end, or a CLEAR written before it,
         * would switch the supply on with nobody asking. */
        if (p->safe == 0u) {
            p->again = 0;
        }
        break;
    case LINK_KST_PWM:
    case LINK_KST_RAIL_WAIT:
    default:
        break;
    }
}

/**
 * @brief Start ENTER from PWM: check the port and its pin, then take the supply
 *        and the pin.
 *
 * @param p      The port.
 * @param port   Programming port index.
 * @param now_ms Current time in milliseconds.
 * @return LINK_KST_REF_NONE when ENTER starts; otherwise the refusal.
 */
static link_kst_refusal_t enter_from_pwm(kst_port_t *p, uint8_t port,
                                         uint32_t now_ms)
{
    const uint8_t pin = p->hw.pin(p->hw.ctx, port);
    supply_port_view_t v;

    if (pin > OUT_MAX_PIN) {
        return LINK_KST_REF_NO_PIN;
    }
    if (p->armed != 0u) {
        return LINK_KST_REF_BUSY;       /* the bank is armed */
    }
    if ((p->other & (1u << port)) != 0u) {
        return LINK_KST_REF_BUSY;       /* the HITEC page holds the port */
    }
    if (supply_view(p, &v)) {
        if (!supply_range_ok(&v, p->supply_mv, p->supply_ma)) {
            return LINK_KST_REF_SUPPLY_RANGE;
        }
        if (supply_runs_at(&v, p->supply_mv) < KST_PORT_SUPPLY_MIN_MV) {
            return LINK_KST_REF_SUPPLY_LOW;
        }
    }
    p->port = port;
    p->pin = pin;
    p->want_mv = p->supply_mv;
    p->want_ma = p->supply_ma;
    p->state = (uint8_t)LINK_KST_STOPPING;
    p->t0_ms = now_ms;
    op_begin(p, LINK_KST_OP_ENTER);
    return LINK_KST_REF_NONE;
}

/**
 * @brief The supply switched off for RAIL_OFF; @p again: and on after it, at
 * what it was set to.
 *
 * @param p      The port.
 * @param v      The supply's view.
 * @param again  true to switch the supply on again afterwards.
 * @param now_ms Current time in milliseconds.
 */
static void rail_off(kst_port_t *p, const supply_port_view_t *v, bool again,
                     uint32_t now_ms)
{
    p->again = again ? 1u : 0u;
    p->back_mv = v->set_mv;
    p->back_ma = v->set_ma;
    supply_off(p);
    p->state = (uint8_t)LINK_KST_RAIL_OFF;
    p->sup = SUP_OFF;
    p->t0_ms = now_ms;
}

/**
 * @brief Start REBOOT: a supply cycle, from PWM or from PROGRAMMING.
 *
 * @param p      The port.
 * @param port   Programming port index.
 * @param leave  LINK_KS_W_CMD_LEAVE: the cycle ends in LEAVING (4.30).
 * @param now_ms Current time in milliseconds.
 * @return LINK_KST_REF_NONE when REBOOT starts; otherwise the refusal.
 */
static link_kst_refusal_t reboot(kst_port_t *p, uint8_t port, bool leave,
                                 uint32_t now_ms)
{
    const link_kst_state_t state = (link_kst_state_t)p->state;
    supply_port_view_t v;

    if (p->safe == 0u) {
        return LINK_KST_REF_UNSAFE;
    }
    if ((state != LINK_KST_PWM && state != LINK_KST_PROGRAMMING)
        || p->leaving != LEAVE_NONE) {
        return LINK_KST_REF_BUSY;
    }
    if (state == LINK_KST_PROGRAMMING && port != p->port) {
        return LINK_KST_REF_PORT;
    }
    /* The wait after the cycle is a way out of programming. */
    if (leave && state == LINK_KST_PWM) {
        return LINK_KST_REF_NOT_PROGRAMMING;
    }
    if (leave && p->leave_ms > LINK_KST_LEAVE_MS_MAX) {
        return LINK_KST_REF_LEAVE_MS;
    }
    /* From PWM the port has to be one with a servo on a pin: the supply is
     * not cycled for a port that has none. */
    if (state == LINK_KST_PWM && p->hw.pin(p->hw.ctx, port) > OUT_MAX_PIN) {
        return LINK_KST_REF_NO_PIN;
    }
    if (state == LINK_KST_PWM && (p->other & (1u << port)) != 0u) {
        return LINK_KST_REF_BUSY;       /* the HITEC page holds the port */
    }
    if (!supply_view(p, &v) || !v.asked_on) {
        return LINK_KST_REF_NO_SUPPLY;
    }
    if (state == LINK_KST_PWM) {
        p->port = port;
        p->from_pwm = 1;
        op_begin(p, LINK_KST_OP_REBOOT);
        rail_off(p, &v, true, now_ms);
        return LINK_KST_REF_NONE;
    }
    /* The frame on the wire ends first.  The session keeps the mode until
     * the supply is read off. */
    cut(p);
    {
        const uint8_t was_running = p->running;

        op_begin(p, LINK_KST_OP_REBOOT);
        p->running = was_running;
    }
    p->leaving = LEAVE_ASKED;
    p->then_leave = leave ? 1u : 0u;
    p->wait_ms = p->leave_ms;
    return LINK_KST_REF_NONE;
}

/**
 * @brief Why the planner took a request without a search.
 *
 * @param plan_result The planner's result, a kst_plan_result_t value.
 * @return The LINK_KST_REF_* refusal the planner's result maps to.
 */
static link_kst_refusal_t plan_refusal(uint8_t plan_result)
{
    switch ((kst_plan_result_t)plan_result) {
    case KST_PLAN_ERR_R00:     return LINK_KST_REF_PLAN_R00;
    case KST_PLAN_ERR_PAIRING: return LINK_KST_REF_PLAN_PAIRING;
    default:                   return LINK_KST_REF_PLAN_RULES;
    }
}

/**
 * @brief A write to the servo.
 *
 * The session plans it, from the image it read to what is staged, one slice of
 * the planner in each pass, and runs its own plan.  This call checks the
 * request and prepares the job: no search runs in the command's frame.
 *
 * @param p       The port.
 * @param op      The write or restore operation.
 * @param confirm true to confirm a restore.
 * @return LINK_KST_REF_NONE when the plan starts; otherwise the refusal.
 */
static link_kst_refusal_t start_plan(kst_port_t *p, link_kst_op_t op,
                                     bool confirm)
{
    kst_session_t *s = &p->session;
    kst_image_t *staged = &p->work;
    kst_ses_t r;

    if (s->has_image == 0u) {
        return LINK_KST_REF_NO_IMAGE;
    }
    image_from_regs(&p->staged[0], staged);
    if (op == LINK_KST_OP_RESTORE) {
        /* The session restores its own backup: a staged image that is
         * another one is no restore. */
        if (s->in_mode != 0u && s->has_backup != 0u
            && memcmp(staged->r, s->backup.r, sizeof(staged->r)) != 0) {
            op_begin(p, op);
            session_done(p, KST_SES_ERR_BAD_PLAN);
            return LINK_KST_REF_NONE;
        }
        r = kst_session_restore(s, confirm);
    } else {
        uint16_t regs[LINK_KS_IMAGE_REGS];
        const uint16_t *u = &p->staged[LINK_KS_W_UNLOCK - LINK_KS_W_IMAGE];
        const kst_field_set_t unlocked =
            (kst_field_set_t)u[0] | ((kst_field_set_t)u[1] << 16)
            | ((kst_field_set_t)u[2] << 32) | ((kst_field_set_t)u[3] << 48);

        /* The panel planned from the image this session holds. */
        image_to_regs(&s->image, regs);
        if (link_regs_crc(regs, LINK_KS_IMAGE_REGS)
            != p->staged[LINK_KS_W_START_CRC - LINK_KS_W_IMAGE]) {
            return LINK_KST_REF_START;
        }
        r = op == LINK_KST_OP_WRITE ? kst_session_edit(s, staged, unlocked)
                                    : kst_session_release_pairing(s);
    }
    if (r == KST_SES_ERR_NO_PLAN) {
        return plan_refusal(s->plan_result);
    }
    op_begin(p, op);
    session_started(p, r);
    return LINK_KST_REF_NONE;
}

/**
 * @brief Whether an operation writes to the servo.
 *
 * @param op The operation.
 * @return true for an operation that writes.
 */
static bool writes_servo(link_kst_op_t op)
{
    return op == LINK_KST_OP_WRITE || op == LINK_KST_OP_RESTORE
           || op == LINK_KST_OP_RELEASE;
}

/**
 * @brief A write frame of the session or its read-backs run now, without
 *        the tail.
 *
 * @param p The port.
 * @return true while a WRITE, a RESTORE or a RELEASE writes.
 */
static bool writing_now(const kst_port_t *p)
{
    return p->state == (uint8_t)LINK_KST_PROGRAMMING && p->running != 0u
           && writes_servo((link_kst_op_t)p->op)
           && kst_session_writing(&p->session);
}

/**
 * @brief Route one command to its operation, judged against the port's state.
 *
 * @param p      The port.
 * @param op     The operation.
 * @param port   Programming port index.
 * @param in     The command frame's registers.
 * @param now_ms Current time in milliseconds.
 * @return LINK_KST_REF_NONE when the operation is taken; otherwise the refusal.
 */
static link_kst_refusal_t dispatch(kst_port_t *p, link_kst_op_t op,
                                   uint8_t port, const uint16_t *in,
                                   uint32_t now_ms)
{
    const link_kst_state_t state = (link_kst_state_t)p->state;

    if (op == LINK_KST_OP_ABORT) {
        if (state == LINK_KST_STOPPING || state == LINK_KST_LOW) {
            back_out(p, (uint8_t)KST_SES_ERR_ABORTED);
        } else if (state == LINK_KST_PROGRAMMING && p->running != 0u) {
            cut(p);
            if (p->framed != 0u) {
                p->must_read = 1;
            }
        } else if (state == LINK_KST_RAIL_OFF) {
            /* The cycle ends off: nothing is switched on after an abort. */
            p->again = 0;
        } else if (state == LINK_KST_RAIL_WAIT) {
            supply_off(p);
            go_pwm(p);
            op_end(p, KST_SES_ERR_ABORTED);
        } else if (state == LINK_KST_LEAVING) {
            /* Nothing was cut: the session is as the LEAVE, or the cycle
             * before the wait, left it. */
            p->state = (uint8_t)LINK_KST_PROGRAMMING;
            op_end(p, KST_SES_ERR_ABORTED);
        }
        return LINK_KST_REF_NONE;
    }
    /* A command that names no programming port names an output channel,
     * as a panel before 4.13 does: none of those is a programming port. */
    if ((in[LINK_KS_W_CMD] & LINK_KS_W_CMD_PORT) == 0u
        || port >= p->hw.ports) {
        return LINK_KST_REF_PORT;
    }
    /* Before every other answer: a write without the enable is refused as
     * that, whatever else is wrong with it. */
    if (writes_servo(op) && in[LINK_KS_W_KEY] != LINK_KST_WRITE_KEY) {
        return LINK_KST_REF_NO_ENABLE;
    }
    if (op == LINK_KST_OP_REBOOT) {
        return reboot(p, port, (in[LINK_KS_W_CMD] & LINK_KS_W_CMD_LEAVE) != 0u,
                      now_ms);
    }
    if (op == LINK_KST_OP_POWER_CYCLED) {
        if (state == LINK_KST_PWM) {
            return LINK_KST_REF_NOT_PROGRAMMING;
        }
        if (state != LINK_KST_PROGRAMMING || p->leaving != LEAVE_NONE) {
            return LINK_KST_REF_BUSY;
        }
        if (port != p->port) {
            return LINK_KST_REF_PORT;
        }
        kst_session_power_cycled(&p->session);
        {
            const uint8_t was_running = p->running;

            op_begin(p, LINK_KST_OP_POWER_CYCLED);
            p->running = was_running;
        }
        p->leaving = LEAVE_ASKED;
        return LINK_KST_REF_NONE;
    }
    if (p->safe == 0u) {
        return LINK_KST_REF_UNSAFE;
    }
    if (state == LINK_KST_PWM) {
        return op == LINK_KST_OP_ENTER ? enter_from_pwm(p, port, now_ms)
                                       : LINK_KST_REF_NOT_PROGRAMMING;
    }
    if (state != LINK_KST_PROGRAMMING || p->busy != 0u
        || p->leaving != LEAVE_NONE) {
        return LINK_KST_REF_BUSY;
    }
    if (port != p->port) {
        return LINK_KST_REF_PORT;
    }
    if (p->must_read != 0u && op != LINK_KST_OP_ENTER
        && op != LINK_KST_OP_READ_ALL) {
        return LINK_KST_REF_MUST_READ;
    }
    if (op == LINK_KST_OP_LEAVE) {
        /* The servo keeps its supply and is not read again: one a write
         * left in doubt is not handed to the PWM generator. */
        if (p->session.locked != 0u) {
            return LINK_KST_REF_LOCKED;
        }
        if (p->leave_ms > LINK_KST_LEAVE_MS_MAX) {
            return LINK_KST_REF_LEAVE_MS;
        }
        op_begin(p, op);
        p->wait_ms = p->leave_ms;
        p->t0_ms = now_ms;
        p->state = (uint8_t)LINK_KST_LEAVING;
        return LINK_KST_REF_NONE;
    }
    if (op == LINK_KST_OP_ENTER) {
        op_begin(p, op);
        session_started(p, kst_session_enter(&p->session));
        return LINK_KST_REF_NONE;
    }
    if (op == LINK_KST_OP_READ_ALL) {
        op_begin(p, op);
        session_started(p, kst_session_read_all(&p->session));
        return LINK_KST_REF_NONE;
    }
    if (link_regs_crc(p->staged, LINK_KS_W_STAGED) != in[LINK_KS_W_CRC]) {
        return LINK_KST_REF_STAGED;
    }
    if (op == LINK_KST_OP_VERIFY) {
        image_from_regs(&p->staged[0], &p->work);
        op_begin(p, op);
        session_started(p, kst_session_verify(&p->session, &p->work));
        return LINK_KST_REF_NONE;
    }
    return start_plan(p, op, (in[LINK_KS_W_CMD] & LINK_KS_W_CMD_CONFIRM) != 0u);
}

/**
 * @brief Handle the command frame, registers 0 to 3.
 *
 * @param p      The port.
 * @param in     The command frame's four registers.
 * @param now_ms Current time in milliseconds.
 * @return 0 when the frame is acknowledged; LINK_NACK_BAD_VALUE for a bad frame
 *         or SEQ.
 */
static uint8_t command(kst_port_t *p, const uint16_t *in, uint32_t now_ms)
{
    const uint16_t cmd = in[LINK_KS_W_CMD];
    const uint8_t op = (uint8_t)(cmd & 0xFu);
    const uint8_t port = (uint8_t)((cmd >> 8) & 0xFu);

    if ((cmd & 0xF010u) != 0u || op == (uint8_t)LINK_KST_OP_NONE
        || op >= (uint8_t)LINK_KST_OP_COUNT
        || ((cmd & LINK_KS_W_CMD_CONFIRM) != 0u
            && op != (uint8_t)LINK_KST_OP_RESTORE)
        || ((cmd & LINK_KS_W_CMD_LEAVE) != 0u
            && op != (uint8_t)LINK_KST_OP_REBOOT)
        || (in[LINK_KS_W_KEY] != 0u
            && in[LINK_KS_W_KEY] != LINK_KST_WRITE_KEY)) {
        return LINK_NACK_BAD_VALUE;
    }
    /* The frame just taken, sent again: its answer was lost. */
    if (memcmp(in, p->last_cmd, sizeof(p->last_cmd)) == 0) {
        return 0u;
    }
    if (in[LINK_KS_W_SEQ] != (uint16_t)(p->seq + 1u)) {
        return LINK_NACK_BAD_VALUE;
    }
    p->seq = in[LINK_KS_W_SEQ];
    memcpy(p->last_cmd, in, sizeof(p->last_cmd));
    p->refusal = (uint8_t)dispatch(p, (link_kst_op_t)op, port, in, now_ms);
    return 0u;
}

uint8_t kst_port_write(kst_port_t *p, uint8_t off, uint8_t n,
                       const uint16_t *in, uint32_t now_ms)
{
    if (p == NULL || in == NULL || n == 0u
        || (unsigned)off + n > LINK_KS_COUNT) {
        return LINK_NACK_BAD_RANGE;
    }
    if (off < LINK_KS_W_CMD_FRAME) {
        if (off != 0u || n != LINK_KS_W_CMD_FRAME) {
            return LINK_NACK_BAD_RANGE;
        }
        return command(p, in, now_ms);
    }
    if ((unsigned)off + n > LINK_KS_W_COUNT) {
        return LINK_NACK_READ_ONLY;
    }
    if (off <= LINK_KS_W_VIEW && (unsigned)off + n > LINK_KS_W_VIEW
        && in[LINK_KS_W_VIEW - off] > 1u) {
        return LINK_NACK_BAD_VALUE;
    }
    for (unsigned i = 0; i < n; ++i) {
        const unsigned at = off + i;

        if (at == LINK_KS_W_VIEW) {
            p->view = (uint8_t)in[i];
        } else if (at == LINK_KS_W_SUPPLY_MV) {
            p->supply_mv = in[i];
        } else if (at == LINK_KS_W_SUPPLY_MA) {
            p->supply_ma = in[i];
        } else if (at == LINK_KS_W_LEAVE_MS) {
            p->leave_ms = in[i];
        } else if (at - LINK_KS_W_IMAGE < LINK_KS_W_STAGED) {
            p->staged[at - LINK_KS_W_IMAGE] = in[i];
        }
    }
    return 0u;
}

/* --- the page ----------------------------------------------------------------- */

/**
 * @brief Hold a 32-bit count to 16 bits.
 *
 * @param v The count.
 * @return v, or 65535 when v is larger.
 */
static uint16_t clamp16(uint32_t v)
{
    return v > 0xFFFFu ? 0xFFFFu : (uint16_t)v;
}

/**
 * @brief The STATE register: the state, the port and the flags.
 *
 * @param p The port.
 * @return The STATE register value.
 */
static uint16_t state_reg(const kst_port_t *p)
{
    const kst_session_t *s = &p->session;
    uint16_t r = (uint16_t)(p->state | ((uint16_t)p->port << 12));
    supply_port_view_t v;

    r |= p->busy != 0u ? LINK_KS_F_BUSY : 0u;
    r |= p->framed != 0u ? LINK_KS_F_IN_MODE : 0u;
    r |= p->must_read != 0u ? LINK_KS_F_MUST_READ : 0u;
    r |= s->has_image != 0u ? LINK_KS_F_IMAGE : 0u;
    r |= s->has_backup != 0u ? LINK_KS_F_BACKUP : 0u;
    r |= s->fingerprint_ok != 0u ? LINK_KS_F_FP_OK : 0u;
    r |= s->locked != 0u ? LINK_KS_F_LOCKED : 0u;
    r |= supply_view(p, &v) ? LINK_KS_F_RAIL : 0u;
    r |= p->view != 0u ? LINK_KS_F_VIEW_BACKUP : 0u;
    return r;
}

/** @brief The operation the page names is a write whose plan the session still
 * builds: no frame of it has gone out.
 *
 * @param p The port.
 * @return true when the operation is a write or restore whose plan the session
 *         still builds.
 */
static bool plans(const kst_port_t *p)
{
    return p->running != 0u && p->session.planning != 0u
           && (p->op == (uint8_t)LINK_KST_OP_WRITE
               || p->op == (uint8_t)LINK_KST_OP_RESTORE);
}

void kst_port_read(const kst_port_t *p, uint8_t off, uint8_t n,
                   uint16_t *out)
{
    uint16_t all[LINK_KS_COUNT];
    const kst_session_t *s;
    bool replied;

    if (p == NULL || out == NULL || (unsigned)off + n > LINK_KS_COUNT) {
        return;
    }
    s = &p->session;
    replied = s->stats.replies != 0u;
    memset(all, 0, sizeof(all));
    all[LINK_KS_STATE] = state_reg(p);
    all[LINK_KS_SEQ] = p->seq;
    all[LINK_KS_OP] = (uint16_t)(((uint16_t)p->op << 12) | p->frames);
    all[LINK_KS_RESULT] = (uint16_t)(((uint16_t)p->refusal << 8)
                                     | (plans(p) ? LINK_KST_RESULT_PLANNING
                                                 : p->result));
    all[LINK_KS_FAIL] = (uint16_t)(((uint16_t)p->steps_done << 8)
                                   | p->fail_reg);
    all[LINK_KS_DIFF_LO] = (uint16_t)(s->diff_regs & 0xFFFFu);
    all[LINK_KS_DIFF_HI] = (uint16_t)(s->diff_regs >> 16);
    all[LINK_KS_BAD_LO] = (uint16_t)(s->bad_regs & 0xFFFFu);
    all[LINK_KS_BAD_HI] = (uint16_t)(s->bad_regs >> 16);
    if (s->has_image != 0u) {
        all[LINK_KS_FP_RULES] = (uint16_t)s->fingerprint.rules;
        all[LINK_KS_FP_REGS_LO] = (uint16_t)(s->fingerprint.regs & 0xFFFFu);
        all[LINK_KS_FP_REGS_HI] = (uint16_t)(s->fingerprint.regs >> 16);
    }
    if (replied) {
        all[LINK_KS_HALF_MIN_NS] = clamp16(s->stats.half_min_ns);
        all[LINK_KS_HALF_MAX_NS] = clamp16(s->stats.half_max_ns);
        all[LINK_KS_DELAY_MIN_US] = clamp16(s->stats.delay_min_ns / 1000u);
        all[LINK_KS_DELAY_MAX_US] = clamp16(s->stats.delay_max_ns / 1000u);
    }
    if (p->view != 0u && s->has_backup != 0u) {
        image_to_regs(&s->backup, &all[LINK_KS_IMAGE]);
    } else if (p->view == 0u && s->has_image != 0u) {
        image_to_regs(&s->image, &all[LINK_KS_IMAGE]);
    }
    for (unsigned i = 0; i < n; ++i) {
        out[i] = all[off + i];
    }
}

/* --- the pass ----------------------------------------------------------------- */

/**
 * @brief The servo is asked to enter programming mode.
 *
 * @param p The port.
 */
static void start_session(kst_port_t *p)
{
    p->state = (uint8_t)LINK_KST_PROGRAMMING;
    p->watch = p->sup != SUP_NONE ? 1u : 0u;
    p->sup = SUP_NONE;
    session_fresh(p);
    session_started(p, kst_session_enter(&p->session));
}

/** @brief The pin is the driver's: what the supply has to do before the servo
 *        is spoken to.
 *
 * The voltage of an output that is on is lowered or left, never
 * raised.
 *
 * @param p The port.
 */
static void low_begin(kst_port_t *p)
{
    supply_port_view_t v;

    p->sup = SUP_NONE;
    p->on_here = 0;
    if (!supply_view(p, &v)) {
        return;                 /* no PD mini: the servo's supply is not ours */
    }
    if (!supply_range_ok(&v, p->want_mv, p->want_ma)
        || supply_runs_at(&v, p->want_mv) < KST_PORT_SUPPLY_MIN_MV) {
        back_out(p, (uint8_t)LINK_KST_RESULT_SUPPLY);
        return;
    }
    if (v.asked_on) {
        /* The lower voltage and the lower current limit of the two. */
        const uint16_t mv = supply_runs_at(&v, p->want_mv);
        const bool less_ma = p->want_ma < v.set_ma;
        const uint16_t ma = less_ma ? p->want_ma : v.set_ma;

        if ((mv != v.set_mv || less_ma)
            && !p->hw.supply_set(p->hw.ctx, true, mv, ma)) {
            back_out(p, (uint8_t)LINK_KST_RESULT_SUPPLY);
            return;
        }
        p->sup = SUP_ON;
    } else {
        /* Asked off.  One that is on by itself is seen off first. */
        p->sup = SUP_OFF;
    }
}

/**
 * @brief The pass of a LOW port: hold the line low for KST_PORT_LOW_MS, then
 *        settle the supply.
 *
 * @param p      The port.
 * @param now_ms Current time in milliseconds.
 */
static void step_low(kst_port_t *p, uint32_t now_ms)
{
    const uint32_t waited = (uint32_t)(now_ms - p->t0_ms);
    supply_port_view_t v;

    if (p->sup == SUP_NONE) {
        if (waited >= KST_PORT_LOW_MS) {
            start_session(p);
        }
        return;
    }
    (void)supply_view(p, &v);
    if (v.off_asked) {
        back_out(p, KST_SES_ERR_ABORTED);       /* the panel's OFF: a cut */
        return;
    }
    if (p->sup == SUP_OFF && v.online && v.off) {
        if (!p->hw.supply_set(p->hw.ctx, true, p->want_mv, p->want_ma)) {
            back_out(p, (uint8_t)LINK_KST_RESULT_SUPPLY);
            return;
        }
        p->on_here = 1;
        p->sup = SUP_ON;
    } else if (p->sup == SUP_ON && v.online && v.on) {
        p->sup = SUP_TIMED;
        p->t1_ms = now_ms;
    }
    if (p->sup != SUP_TIMED) {
        if (waited >= KST_PORT_SUPPLY_MS) {
            back_out(p, (uint8_t)LINK_KST_RESULT_SUPPLY);
        }
        return;
    }
    /* A servo switched on here has the time to start that one switched on
     * again after RAIL_OFF has. */
    if (waited >= KST_PORT_LOW_MS
        && (p->on_here == 0u
            || (uint32_t)(now_ms - p->t1_ms) >= KST_PORT_RAIL_WAIT_MS)) {
        start_session(p);
    }
}

/**
 * @brief The pass of a PROGRAMMING port: step the session, or end the mode when
 *        the supply went off.
 *
 * @param p      The port.
 * @param now_ms Current time in milliseconds.
 */
static void step_programming(kst_port_t *p, uint32_t now_ms)
{
    supply_port_view_t v;

    /* The supply this session started under is off, or asked off: by the
     * panel, by the heartbeat lost, by the PD mini's own protection.  The
     * servo is without power and in no mode. */
    if (p->watch != 0u && p->leaving != LEAVE_FORCED && supply_view(p, &v)
        && (!v.asked_on || v.off)) {
        cut(p);
        p->leaving = LEAVE_FORCED;
    }
    if (p->running != 0u) {
        const kst_ses_t r = kst_session_step(&p->session);

        if (r == KST_SES_BUSY) {
            p->seen_step = p->session.step_index;
            return;
        }
        if (p->leaving != LEAVE_NONE) {
            p->running = 0;
        } else {
            session_done(p, r);
        }
    }
    if (p->leaving != LEAVE_NONE) {
        const bool forced = p->leaving == LEAVE_FORCED;
        const bool have = supply_view(p, &v);

        p->leaving = LEAVE_NONE;
        if (forced) {
            rail_off(p, &v, false, now_ms);
        } else if (have && v.asked_on) {
            rail_off(p, &v, true, now_ms);
        } else if (p->op == (uint8_t)LINK_KST_OP_REBOOT) {
            /* The PD mini went between the command and here. */
            p->must_read = p->framed;
            p->result = (uint8_t)LINK_KST_RESULT_SUPPLY;
            p->busy = 0;
        } else {
            /* The user's word that the servo was without power. */
            go_pwm(p);
            op_end(p, KST_SES_OK);
        }
    } else if (p->framed == 0u) {
        /* Nothing was said to the servo and nothing runs. */
        if (p->on_here != 0u) {
            supply_off(p);
        }
        go_pwm(p);
    }
}

/** @brief A LEAVE waits with the line low.
 *
 * The supply is read for one thing: a
 * servo found without power ends as it does in PROGRAMMING.
 *
 * @param p      The port.
 * @param now_ms Current time in milliseconds.
 */
static void step_leaving(kst_port_t *p, uint32_t now_ms)
{
    supply_port_view_t v;
    const bool off = supply_view(p, &v) && (!v.asked_on || v.off);

    if (off && cycle_wait(p)) {
        /* After a cycle the servo has no session to end: a supply that
         * goes off ends the wait in PWM, as it ends RAIL_WAIT. */
        go_pwm(p);
        op_end(p, KST_SES_ERR_ABORTED);
        return;
    }
    if (off && p->watch != 0u) {
        p->state = (uint8_t)LINK_KST_PROGRAMMING;
        step_programming(p, now_ms);
        return;
    }
    if ((uint32_t)(now_ms - p->t0_ms) >= p->wait_ms) {
        go_pwm(p);
        op_end(p, KST_SES_OK);
    }
}

/**
 * @brief The pass of RAIL_OFF: wait for the supply to read off and its off
 *        time, then the switch-on.
 *
 * @param p      The port.
 * @param now_ms Current time in milliseconds.
 */
static void step_rail_off(kst_port_t *p, uint32_t now_ms)
{
    supply_port_view_t v;

    (void)supply_view(p, &v);
    if (p->sup != SUP_TIMED) {
        if (v.online && v.off) {
            p->sup = SUP_TIMED;
            p->t0_ms = now_ms;
            kst_session_power_cycled(&p->session);
        } else if ((uint32_t)(now_ms - p->t0_ms) >= KST_PORT_SUPPLY_MS) {
            /* Not seen off: the servo may have power still. */
            if (p->from_pwm != 0u) {
                go_pwm(p);
            } else {
                p->state = (uint8_t)LINK_KST_PROGRAMMING;
                p->sup = SUP_NONE;
                p->watch = 0;
                p->must_read = p->framed;
            }
            p->result = (uint8_t)LINK_KST_RESULT_SUPPLY;
            p->busy = 0;
            p->running = 0;
        }
        return;
    }
    if ((uint32_t)(now_ms - p->t0_ms) < KST_PORT_RAIL_OFF_MS) {
        return;
    }
    /* On again only for the command that asked, and only while a panel is
     * there to switch it off. */
    if (p->again == 0u || p->safe == 0u) {
        go_pwm(p);
        op_end(p, KST_SES_ERR_ABORTED);
    } else if (!p->hw.supply_set(p->hw.ctx, true, p->back_mv, p->back_ma)) {
        go_pwm(p);
        if (v.off_asked) {
            /* Refused by the panel's own OFF alone: cut, and no fault. */
            op_end(p, KST_SES_ERR_ABORTED);
        } else {
            p->result = (uint8_t)LINK_KST_RESULT_SUPPLY;
            p->busy = 0;
            p->running = 0;
        }
    } else {
        p->state = (uint8_t)LINK_KST_RAIL_WAIT;
        p->sup = SUP_ON;
        p->t0_ms = now_ms;
    }
}

/**
 * @brief The pass of RAIL_WAIT: wait for the supply to read on, then the rail
 *        wait.
 *
 * @param p      The port.
 * @param now_ms Current time in milliseconds.
 */
static void step_rail_wait(kst_port_t *p, uint32_t now_ms)
{
    supply_port_view_t v;

    (void)supply_view(p, &v);
    if (v.online && !v.asked_on) {
        /* Switched off again: by the panel or by the heartbeat lost. */
        go_pwm(p);
        op_end(p, KST_SES_ERR_ABORTED);
        return;
    }
    if (p->safe == 0u) {
        /* No panel is there to switch it off: the cycle does not end with
         * the supply on, in the pass of the deadline either. */
        supply_off(p);
        go_pwm(p);
        op_end(p, KST_SES_ERR_ABORTED);
        return;
    }
    if (p->sup != SUP_TIMED) {
        if (v.online && v.on) {
            p->sup = SUP_TIMED;
            p->t0_ms = now_ms;
        } else if ((uint32_t)(now_ms - p->t0_ms) >= KST_PORT_SUPPLY_MS) {
            supply_off(p);
            go_pwm(p);
            p->result = (uint8_t)LINK_KST_RESULT_SUPPLY;
            p->busy = 0;
            p->running = 0;
        }
        return;
    }
    if ((uint32_t)(now_ms - p->t0_ms) < KST_PORT_RAIL_WAIT_MS) {
        return;
    }
    if (p->then_leave != 0u && p->wait_ms != 0u) {
        /* The wait of a LEAVE, from here: the pin stays the driver's and
         * low.  The supply it waits under is the one just read on.  The
         * cycle ended the session a stop cut, as go_pwm() does for a
         * cycle without the wait: no READ_ALL is owed after it. */
        p->state = (uint8_t)LINK_KST_LEAVING;
        p->must_read = 0;
        p->sup = SUP_NONE;
        p->watch = 1;
        p->t0_ms = now_ms;
    } else {
        go_pwm(p);
        op_end(p, KST_SES_OK);
    }
}

void kst_port_step(kst_port_t *p, bool safe, bool stop, uint32_t now_ms)
{
    if (p == NULL) {
        return;
    }
    p->safe = safe ? 1u : 0u;
    if (stop || !safe) {
        on_stop(p);
    }
    switch ((link_kst_state_t)p->state) {
    case LINK_KST_STOPPING:
        if ((uint32_t)(now_ms - p->t0_ms) >= KST_PORT_STOP_MS) {
            p->state = (uint8_t)LINK_KST_LOW;
            p->t0_ms = now_ms;
            p->has_pin = 1;
            if (!p->hw.take(p->hw.ctx, p->port, p->pin)) {
                back_out(p, (uint8_t)KST_SES_ERR_DRIVER);
            } else {
                low_begin(p);
            }
        }
        break;
    case LINK_KST_LOW:
        step_low(p, now_ms);
        break;
    case LINK_KST_PROGRAMMING:
        step_programming(p, now_ms);
        break;
    case LINK_KST_RAIL_OFF:
        step_rail_off(p, now_ms);
        break;
    case LINK_KST_RAIL_WAIT:
        step_rail_wait(p, now_ms);
        break;
    case LINK_KST_LEAVING:
        step_leaving(p, now_ms);
        break;
    case LINK_KST_PWM:
    default:
        break;
    }
    /* The write's tail: from the step that finds it ended. */
    {
        const bool w = writing_now(p);

        if (p->wrote != 0u && !w) {
            p->tail = 1;
            p->tail_t0 = now_ms;
        } else if (p->tail != 0u
                   && (uint32_t)(now_ms - p->tail_t0)
                          >= KST_PORT_WRITE_TAIL_MS) {
            p->tail = 0;
        }
        p->wrote = w ? 1u : 0u;
    }
}

bool kst_port_init(kst_port_t *p, const kst_port_hw_t *hw)
{
    if (p == NULL) {
        return false;
    }
    memset(p, 0, sizeof(*p));
    p->fail_reg = NO_REG;
    if (hw == NULL || hw->ports == 0u || hw->ports > LINK_PG_PORTS_MAX
        || hw->pin == NULL || hw->take == NULL || hw->give == NULL
        || (hw->supply == NULL) != (hw->supply_set == NULL)
        || hw->driver.start == NULL || hw->driver.poll == NULL
        || hw->driver.now_us == NULL) {
        return false;
    }
    p->hw = *hw;
    p->leave_ms = (uint16_t)LINK_KST_LEAVE_MS_DEFAULT;
    session_fresh(p);
    return true;
}

link_kst_state_t kst_port_state(const kst_port_t *p)
{
    return p != NULL ? (link_kst_state_t)p->state : LINK_KST_PWM;
}

uint8_t kst_port_quiet_mask(const kst_port_t *p)
{
    return (uint8_t)(p != NULL && p->state != (uint8_t)LINK_KST_PWM
                         ? 1u << p->port : 0u);
}

bool kst_port_frame_out(const kst_port_t *p)
{
    return p != NULL && p->running != 0u;
}

bool kst_port_writing(const kst_port_t *p)
{
    return p != NULL && (writing_now(p) || p->tail != 0u);
}

void kst_port_bench_armed(kst_port_t *p, bool armed)
{
    if (p != NULL) {
        p->armed = armed ? 1u : 0u;
    }
}

void kst_port_other(kst_port_t *p, uint8_t mask)
{
    if (p != NULL) {
        p->other = mask;
    }
}

uint8_t kst_port_pin_mask(const kst_port_t *p)
{
    return (uint8_t)(p != NULL && p->has_pin != 0u ? 1u << p->port : 0u);
}

void kst_port_facts(const kst_port_t *p, uint32_t now_ms, wire_facts_t *out)
{
    (void)now_ms;
    *out = wire_facts(kst_port_quiet_mask(p), kst_port_pin_mask(p), 0u, 0u,
                      kst_port_state(p) != LINK_KST_PWM, kst_port_writing(p),
                      kst_port_frame_out(p));
}
