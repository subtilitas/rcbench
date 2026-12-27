/**
 * @file
 * @brief FINE CENTER in a batch: which positions have it, its page for the
 *        run's state, the taps, the keys and the holds on it, and what its
 *        end leaves in the position's row.  See plane_batch_int.h; the pages
 *        are drawn by plane_fine_draw.c, the run is servo_fine.h's.
 *
 * The start is the batch's own hold (plane_batch_run.c).  The two holds of
 * the pages, the write's and the old center's, are kept here.  Nothing here
 * switches anything on.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_batch_int.h"

#include <stdlib.h>
#include <string.h>

#include "servo_ask.h"
#include "servo_limrun.h"

/** @brief This file's own state. */
static struct {
    uint8_t      sign;   /**< a servo_fine_sign_t                      */
    servo_fine_t last;   /**< the run as last seen under way           */
    bool         seen;   /**< @c last is of the step's run             */
    float        key_s;  /**< the finger on `-` or `+` for so long, s  */
    bool         off;    /**< it left the key: no more repeats         */
    float        over_s; /**< the run is over for so long, s           */
} s = { .sign = (uint8_t)SERVO_FINE_KST_SIGN }; /**< It. */

void pb_fine_sign(uint8_t sign)
{
    s.sign = sign;
}

/* ------------------------------------------------------------- the positions */

/** @brief Whether a servo is a KST or Chaservo as far as the batch knows: as
 *         read, as a person said, or by its label.
 *  @param r The position's row.
 *  @return true when a servo is a KST or Chaservo as far as the batch knows */
static bool is_kst(const plane_row_t *r)
{
    if (r->ident.known) {
        return r->ident.family == (uint8_t)SERVO_LIMRUN_FAM_KST;
    }
    if (r->maker != (uint8_t)PLANE_MAKER_NONE) {
        return r->maker == (uint8_t)PLANE_MAKER_KST;
    }
    uint8_t order[3];
    servo_ident_order(r->servo, order);
    return servo_ident_named(r->servo)
           && order[0] == (uint8_t)SERVO_LIMRUN_FAM_KST;
}

void pb_fine_want(void)
{
    bool want[PLANE_KEYS] = { false };
    const plane_batch_data_t *d = plane_ctl_batch();
    /* The new center is worked out for PULSE CENTER 1500us alone, and its
     * write needs a supply the bench switches; a node switches its port. */
    const bool can = plane_ctl_plane()->run == (uint8_t)PLANE_RUN_RUDDER_AUTO
                     && d->writes
                     && d->pulses == (uint8_t)PLANE_PULSES_STANDARD
                     && s.sign != (uint8_t)SERVO_FINE_SIGN_NONE
                     && (pb_on_node() || servo_run_fine_here());
    for (unsigned k = 0u; can && k < PLANE_KEYS; ++k) {
        const plane_row_t *r = &d->row[k];
        want[k] = r->servo[0] != '\0'
                  && r->center == (uint8_t)PLANE_CENTER_NONE && is_kst(r);
    }
    plane_batch_fine(&pb.b, want);
}

bool pb_fine_step(void)
{
    return pb_step() == PLANE_STEP_FINE || pb_step() == PLANE_STEP_FINING;
}

void pb_fine_cfg(servo_run_cfg_t *c)
{
    c->kind      = SERVO_RUN_FINE;
    c->fine_sign = s.sign;
}

/* ------------------------------------------------------------------ the page */

/** @brief A supply asked off reads off this long after it at the latest, s. */
#define GOING_S 2.0f

void pb_fine_began(void)
{
    s.seen = false;
    s.over_s = GOING_S;         /* no run of this step went off just now */
    pb.fine.power = (uint8_t)SERVO_RUN_PW_OFF;
    s.key_s = 0.0f;
    pb.fine.why = (uint8_t)PLANE_FINE_WHY_NONE;
    pb.fine.held = (uint8_t)PLANE_FINE_HELD_SAME;
    ui_hold_reset(&pb.fine.hold);
}

/** @brief Whether the run is over and its result not taken: the outputs go
 *         off and a node's port goes back.
 *  @return true when the run is over and its result not taken */
static bool is_over(void)
{
    return s.seen ? !servo_fine_running(&s.last)
                  : pb.st.state == SERVO_RUN_ST_ENDING
                        || pb.st.state == SERVO_RUN_ST_DONE;
}

/** @brief Why it is over, as far as the pages say it.
 *  @param end a servo_fine_end_t  @return a plane_fine_why_t */
static uint8_t why_of(uint8_t end)
{
    return (uint8_t)(end == (uint8_t)SERVO_FINE_END_IDLE
                         ? PLANE_FINE_WHY_NO_TOUCH
                     : end == (uint8_t)SERVO_FINE_END_PUSH
                         ? PLANE_FINE_WHY_PUSHED : PLANE_FINE_WHY_ENDED);
}

/** @brief ON and OVER: the outputs as they read; on the bench as long as the
 *         step's configuration names what feeds the servo.
 *  @param v The page.  @param dt_s The frame's time, s. */
static void power_tick(plane_fine_view_t *v, float dt_s)
{
    s.over_s += dt_s;
    if (!pb_on_node() && !pb.set) {
        return;
    }
    v->power = (uint8_t)servo_run_power(pb_on_node());
    if (v->power == (uint8_t)SERVO_RUN_PW_ON && s.over_s < GOING_S) {
        v->power = (uint8_t)SERVO_RUN_PW_GOING;
    }
}

/** @brief OVER: how far the outputs are, and why where a person did not say
 *         so.  @param v The page.  @param dt_s The frame's time, s. */
static void over_tick(plane_fine_view_t *v, float dt_s)
{
    v->page = (uint8_t)PLANE_FINE_OVER;
    power_tick(v, dt_s);
    const uint8_t why = why_of(s.seen ? s.last.end : 0u);
    v->why = why != (uint8_t)PLANE_FINE_WHY_ENDED
                 ? why : (uint8_t)PLANE_FINE_WHY_NONE;
}

bool pb_row_goes_on(void)
{
    return pb_step() == PLANE_STEP_CENTERING
           && (pb.chain || plane_batch_waiting(&pb.b) > 1u);
}

/** @brief Whether a run of another step than FINE CENTER's is over and its
 *         result or its port is not back.
 *  @return true when a run of another step than FINE CENTER's is over and its
 *          result or its port is not back */
static bool other_over(void)
{
    return (pb_step() == PLANE_STEP_CENTERING
            || pb_step() == PLANE_STEP_RUNNING)
           && (pb.chain || pb.st.state == SERVO_RUN_ST_ENDING
               || pb.st.state == SERVO_RUN_ST_DONE);
}

/** @brief The page of the run's state, which is under way.
 *  @param f The run.  @return a plane_fine_page_t */
static plane_fine_page_t page_of(const servo_fine_t *f)
{
    switch ((servo_fine_state_t)f->state) {
    case SERVO_FINE_HOLD:
        return PLANE_FINE_LINKAGE;
    case SERVO_FINE_CHECK:
        return PLANE_FINE_CHECK;
    case SERVO_FINE_ARM:
    case SERVO_FINE_CENTER:
        /* Once a center was read it goes there after a write. */
        return f->read ? PLANE_FINE_WRITE : PLANE_FINE_NONE;
    default:
        return PLANE_FINE_WRITE;
    }
}

/** @brief The run as it is now, once it was seen under way: what stands of
 *         the last one before that is none of this one's. */
static void look(void)
{
    const servo_fine_t *f = servo_run_fine();
    if (f != NULL && (s.seen || servo_fine_running(f))) {
        s.seen = true;
        s.last = *f;
    }
}

/** @brief The page and what it shows.  @param dt_s The frame's time, s. */
static void page_tick(float dt_s)
{
    plane_fine_view_t *v = &pb.fine;
    const uint8_t was = v->page;
    v->step_us = (uint8_t)SERVO_FINE_STEP_US;
    v->most_us = (uint8_t)SERVO_FINE_MOST_US;
    v->us = 0;
    v->left_s = 0u;
    if (pb_step() == PLANE_STEP_FINE) {
        v->page = (uint8_t)PLANE_FINE_ON;
        power_tick(v, dt_s);
    } else if (pb_step() == PLANE_STEP_FINING && is_over()) {
        over_tick(v, dt_s);
    } else if (pb_step() != PLANE_STEP_FINING || !s.seen) {
        v->page = (uint8_t)PLANE_FINE_NONE;
    } else {
        v->page = (uint8_t)page_of(&s.last);
        v->us = (v->page == (uint8_t)PLANE_FINE_CHECK) ? s.last.wrote_us
                                                       : s.last.us;
        v->left_s = (uint8_t)servo_run_fine_left_s();
        v->phase = pb.st.phase;
        /* CONNECT, WRITE and LEAVE, then ARM and CENTER as one.  SAFE is
         * over within a frame or two: it counts as the first. */
        v->of = 4u;
        v->at = s.last.state == (uint8_t)SERVO_FINE_SAFE ? 1u : 4u;
        if (s.last.state >= (uint8_t)SERVO_FINE_CONNECT
            && s.last.state <= (uint8_t)SERVO_FINE_LEAVE) {
            v->at = (uint8_t)(1u + s.last.state
                              - (uint8_t)SERVO_FINE_CONNECT);
        }
    }
    pb.over = other_over();
    if (pb.over) {
        power_tick(v, dt_s);
    } else if (pb_driven() && v->page != (uint8_t)PLANE_FINE_OVER) {
        v->power = (uint8_t)SERVO_RUN_PW_GOING;     /* what an end begins with */
        s.over_s = 0.0f;
    }
    if (v->page != was) {
        (void)ui_hold_left(&v->hold);
        s.key_s = 0.0f;
        s.off = true;           /* the finger was on another page's */
    }
}

/** @brief Whether a page's hold may run: something to write, or a center to
 *         bring back.  @return true when a page's hold may run */
static bool may_hold(void)
{
    const plane_fine_view_t *v = &pb.fine;
    return (v->page == (uint8_t)PLANE_FINE_LINKAGE
            || v->page == (uint8_t)PLANE_FINE_CHECK)
           && v->us != 0 && servo_fine_running(&s.last);
}

/** @brief A held key's repeats: 0.45s, then 8 a second.
 *  @param dt_s The frame's time, s. */
static void key_tick(float dt_s)
{
    const bool up = pl_pressed(PLANE_C_FINE_UP, 0);
    if ((!up && !pl_pressed(PLANE_C_FINE_DOWN, 0)) || s.off) {
        return;
    }
    for (int n = ui_key_repeat(&s.key_s, dt_s); n > 0; --n) {
        (void)servo_run_fine_do(up ? SERVO_FINE_ASK_UP : SERVO_FINE_ASK_DOWN);
    }
}

void pb_fine_tick(float dt_s)
{
    pb_fine_want();
    if (pb_step() == PLANE_STEP_FINING) {
        look();
    }
    page_tick(dt_s);
    key_tick(dt_s);
    ui_hold_t *h = &pb.fine.hold;
    if (h->down && !h->fired && !may_hold()) {
        (void)ui_hold_left(h);
    }
    ui_hold_flash_step(&pb.fine.hold, dt_s);
    if (ui_hold_tick(h, dt_s)) {
        (void)servo_run_fine_do(pb.fine.page == (uint8_t)PLANE_FINE_LINKAGE
                                    ? SERVO_FINE_ASK_WRITE
                                    : SERVO_FINE_ASK_BACK);
    }
}

/* ---------------------------------------------------------------- the person */

void pb_fine_touch(void)
{
    if (pb_step() == PLANE_STEP_FINING) {
        (void)servo_run_fine_do(SERVO_FINE_ASK_TOUCH);
    }
}

/** @brief Whether a control is one of the two holds.
 *  @param id It.  @return true when a control is one of the two holds */
static bool is_hold(uint8_t id)
{
    return id == (uint8_t)PLANE_C_FINE_WRITE
           || id == (uint8_t)PLANE_C_FINE_BACK;
}

void pb_fine_press(uint8_t id)
{
    s.key_s = 0.0f;
    s.off = false;
    if (is_hold(id) && may_hold()) {
        ui_hold_begin(&pb.fine.hold, id == (uint8_t)PLANE_C_FINE_WRITE
                                         ? TX_HOLD_HINT_WRITE
                                         : TX_HOLD_HINT_RESTORE);
    }
}

void pb_fine_leave(void)
{
    s.off = true;
    (void)ui_hold_leave(&pb.fine.hold);
}

bool pb_fine_up(const plane_part_t *p, const touch_event_t *evt)
{
    if (!is_hold(p->id)) {
        return false;
    }
    (void)ui_hold_end(&pb.fine.hold, evt, p->r);
    return true;
}

/** @brief STANDS STRAIGHT with everything off. */
static void straight(void)
{
    plane_row_t *r = pb_row_now();
    if (plane_batch_straight(&pb.b)) {
        r->center = (uint8_t)(r->center_was_dus != 0u ? PLANE_CENTER_SET
                                                      : PLANE_CENTER_STRAIGHT);
        pb.have = false;
        pb_fine_began();
        ui_hold_reset(&pb.hold);
        pb_owe_save();
    }
}

bool pb_fine_act(uint8_t id)
{
    const bool on = pb_step() == PLANE_STEP_FINE;
    switch ((plane_ctl_id_t)id) {
    case PLANE_C_FINE_DOWN:
    case PLANE_C_FINE_UP:
        if (s.key_s < UI_REPEAT_DELAY_S) {  /* its repeats were the taps */
            (void)servo_run_fine_do(id == (uint8_t)PLANE_C_FINE_UP
                                        ? SERVO_FINE_ASK_UP
                                        : SERVO_FINE_ASK_DOWN);
        }
        return true;
    case PLANE_C_FINE_ZERO:
        (void)servo_run_fine_do(SERVO_FINE_ASK_ZERO);
        return true;
    case PLANE_C_FINE_ADJUST:
        (void)servo_run_fine_do(SERVO_FINE_ASK_ADJUST);
        return true;
    case PLANE_C_FINE_OK:
        if (on) {
            straight();
        } else {
            (void)servo_run_fine_do(SERVO_FINE_ASK_STRAIGHT);
        }
        return true;
    default:
        return is_hold(id);
    }
}

/* ------------------------------------------------------------------- its end */

/** @brief What a session left in the servo, into the row: its center, the one
 *         before the first write of the batch, and a PASS that no longer
 *         holds.
 *  @param row The position's row.  @param held a servo_fine_held_t */
static void keep(plane_row_t *row, uint8_t held)
{
    const servo_fine_t *f = &s.last;
    const uint16_t first = row->center_was_dus != 0u ? row->center_was_dus
                                                     : f->was_dus;
    const bool known = held != (uint8_t)SERVO_FINE_HELD_UNKNOWN;
    const uint16_t now = held == (uint8_t)SERVO_FINE_HELD_NEW ? f->now_dus
                                                              : f->was_dus;
    const bool same = known && abs((int)now - (int)first)
                                   <= SERVO_FINE_SAME_DUS;
    row->center_was_dus = same ? 0u : first;
    if (pb.have && pb.res.ident.known) {
        row->ident = pb.res.ident;
    }
    /* RUDDER AUTO compares the servo it finds with this one. */
    row->ident.range = row->ident.range && known;
    if (known) {
        row->ident.pulse_dus[SERVO_LIMRUN_P_NEUTRAL] = now;
    }
    const uint8_t state = plane_ctl_plane()->pos[pb.b.key].state;
    if (held != (uint8_t)SERVO_FINE_HELD_OLD && state != (uint8_t)PLANE_OPEN
        && state != (uint8_t)PLANE_SKIPPED) {
        (void)plane_set_result(plane_ctl_edit(), pb.b.key, PLANE_OPEN, NULL);
        row->throws = false;    /* measured with the center before */
    }
}

void pb_fine_over(plane_ended_t ended)
{
    plane_row_t *row = pb_row_now();
    look();
    const bool pass = ended == PLANE_ENDED_PASS;
    const uint8_t end = s.seen ? s.last.end : (uint8_t)SERVO_FINE_END_NONE;
    uint8_t held = (uint8_t)PLANE_FINE_HELD_SAME;
    if (s.seen && (s.last.read || s.last.sent)) {
        /* Its last look may be from before its end. */
        const uint8_t h = s.last.sent ? (uint8_t)SERVO_FINE_HELD_UNKNOWN
                                      : s.last.held;
        held = h == (uint8_t)SERVO_FINE_HELD_OLD   ? PLANE_FINE_HELD_OLD
               : h == (uint8_t)SERVO_FINE_HELD_NEW ? PLANE_FINE_HELD_NEW
                                                   : PLANE_FINE_HELD_UNKNOWN;
        keep(row, h);
        pb_owe_save();
    }
    if (pass) {
        row->center = (uint8_t)(row->center_was_dus != 0u
                                    ? PLANE_CENTER_SET
                                    : PLANE_CENTER_STRAIGHT);
        pb_owe_save();
    }
    (void)plane_batch_fined(&pb.b, ended);
    const uint8_t power = pb.fine.power;
    const float over = s.over_s;
    pb_fine_began();
    pb.fine.power = power;      /* until the next reading */
    s.over_s = over;
    if (!pass) {
        pb.fine.held = held;
        pb.fine.why = why_of(end);
    } else {
        pb.have = false;
    }
}
