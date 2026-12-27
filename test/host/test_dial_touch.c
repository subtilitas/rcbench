/**
 * @file
 * @brief What a Dial does at the touch-down (shared/dial/dial_touch.c), with
 *        the M5Stack Dial's button (dial_button.c) and the JC3636K518C's
 *        glass (dk518_input.c) in front of it, stepped every 5ms as the
 *        input task does.
 *
 * The failures this is about: a cue that comes with the lift, twice, or for
 * a touch that counts for nothing; a finger that slides off the glass and
 * takes the 0% with it; a CENTER that comes before a hold that disarms; and
 * a stop that is lost with a full radio buffer or a link that breaks off.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "dial_button.h"
#include "dial_touch.h"
#include "dk518_input.h"

/** @brief The input task's period, ms. */
#define STEP 5u

/** @brief A Dial's input as the input task joins it. */
typedef struct {
    bool          k518;  /**< the glass, else the button */
    dial_button_t b;     /**< the button's gestures */
    dk518_still_t s;     /**< the glass's */
    dk518_glass_t g;     /**< its reads */
    dk518_key_t   k;     /**< the update's key */
    dial_touch_t  t;     /**< the touch-down */
    uint32_t      now;   /**< the clock, started near its wrap */
    uint8_t       view;  /**< dial_view_t */
    bool          yield; /**< an update runs */
    bool          turned; /**< a detent before the next step */
    bool          offer; /**< its question stands, on the display */
    int           cue;   /**< cues */
    int           stop;  /**< PRESS as a stop */
    int           press; /**< PRESS at a lift */
    int           hold;  /**< HOLD */
    int           accept; /**< the update's accept */
    unsigned      any;   /**< every bit seen */
} dial_t;

/** @brief A Dial with nothing touched.  @param d it @param k518 which one
 *  @param view when its PRESS goes */
static void start(dial_t *d, bool k518, dial_view_t view)
{
    memset(d, 0, sizeof *d);
    d->k518 = k518;
    dial_button_init(&d->b);
    dk518_still_init(&d->s);
    dk518_glass_init(&d->g);
    dk518_key_init(&d->k);
    dial_touch_reset(&d->t);
    d->now = 0xFFFFFE00u;
    d->view = (uint8_t)view;
}

/** @brief One step.  @param d the Dial @param r the glass's read, or the
 *         button down for DK518_READ_DOWN @param x its column */
static void step(dial_t *d, dk518_read_t r, uint16_t x)
{
    dial_touch_in_t in = { .view = d->view, .local = d->yield,
                           .turned = d->turned };
    d->turned = false;
    if (d->k518) {
        dk518_still_out_t o;
        if (dk518_glass_read(&d->g, r, x, 180u, d->now)) {
            dk518_still_lost(&d->s, d->now);
            in.broken = true;
        }
        if (dk518_glass_again(&d->g)) {
            dk518_still_again(&d->s, x, 180u, d->now);
            in.broken = true;
        }
        in.empty = r == DK518_READ_UP && dk518_glass_empty(&d->g);
        in.act = dk518_still_step(&d->s, d->g.down, d->g.x, d->g.y, 0,
                                  d->yield, dk518_glass_ms(&d->g, d->now),
                                  &o);
        d->accept += dk518_key_step(&d->k, d->offer, 1u, d->offer, in.empty,
                                    &o, d->now);
        in.down = d->g.down;
        in.counts = d->yield ? d->k.touch_ok : true;
        in.panel = !d->yield && (in.broken || !d->s.button.own);
        in.local = in.local || dial_button_local(&d->s.button);
    } else {
        in.down = r == DK518_READ_DOWN;
        if (d->yield) {
            dial_button_yield(&d->b, in.down, d->now);
        } else {
            in.act = dial_button_step(&d->b, in.down, 0, d->now);
        }
        in.counts = !d->yield;
        in.panel = !d->yield && !d->b.own;
        in.local = in.local || dial_button_local(&d->b);
    }
    const unsigned a = dial_touch_step(&d->t, &in);
    d->any |= a;
    d->cue += (a & DIAL_BTN_CUE) != 0u;
    d->stop += (a & DIAL_BTN_STOP) != 0u;
    d->press += (a & DIAL_BTN_PRESS) != 0u;
    d->hold += (a & DIAL_BTN_HOLD) != 0u;
    d->now += STEP;
}

/** @brief Steps for @p ms.  @param d the Dial @param r each read
 *  @param x the finger's column @param ms how long */
static void run(dial_t *d, dk518_read_t r, uint16_t x, uint32_t ms)
{
    for (uint32_t t = 0u; t < ms; t += STEP) {
        step(d, r, x);
    }
}

/** @brief The finger down at the center, or the button.  @param d the Dial
 *  @param ms how long */
static void down(dial_t *d, uint32_t ms)
{
    run(d, DK518_READ_DOWN, 180u, ms);
}

/** @brief Nothing touched.  @param d the Dial @param ms how long */
static void up(dial_t *d, uint32_t ms) { run(d, DK518_READ_UP, 0u, ms); }

TEST_CASE(a_touch_is_felt_as_it_comes_down_and_once)
{
    for (int k = 0; k < 2; ++k) {
        for (int v = DIAL_VIEW_STOP; v <= DIAL_VIEW_LIFT; ++v) {
            dial_t d;
            start(&d, k != 0, (dial_view_t)v);
            up(&d, 50u);
            CHECK_EQ(d.cue, 0);
            down(&d, STEP);
            CHECK_EQ(d.cue, 1);
            down(&d, 300u);
            up(&d, 200u);
            CHECK_EQ(d.cue, 1);
            down(&d, 6000u);        /* HOLD, the warning */
            CHECK_EQ(d.cue, 2);
            up(&d, 100u);           /* the choice */
            down(&d, 100u);
            CHECK_EQ(d.cue, 3);
            up(&d, 100u);
            CHECK_EQ(d.cue, 3);
        }
    }
}

/* ARMED on MOTOR & ESC, or not known: 0% with the touch, and nothing more
 * at the lift.  A slide off, a hold and failed reads do not change it. */
TEST_CASE(the_stop_goes_with_the_touch_and_no_press_after_it)
{
    for (int k = 0; k < 2; ++k) {
        dial_t d;
        start(&d, k != 0, DIAL_VIEW_STOP);
        up(&d, 50u);
        down(&d, STEP);
        CHECK_EQ(d.stop, 1);
        down(&d, 200u);
        up(&d, 100u);
        CHECK_EQ(d.stop, 1);
        CHECK_EQ(d.press, 0);
        /* The next touch is a new one; HOLD follows the stop. */
        down(&d, 1100u);
        CHECK_EQ(d.stop, 2);
        CHECK_EQ(d.hold, 1);
        up(&d, 100u);
        CHECK_EQ(d.press, 0);
        CHECK_EQ(d.hold, 1);
    }
    dial_t d;
    start(&d, true, DIAL_VIEW_STOP);
    up(&d, 50u);
    down(&d, 50u);
    run(&d, DK518_READ_DOWN, 300u, 200u);       /* slides, and lifts */
    up(&d, 100u);
    CHECK_EQ(d.stop, 1);
    CHECK_EQ(d.press, 0);
    CHECK_EQ(d.hold, 0);
}

/* Another screen, SERVO ARMED among them: PRESS at the lift, and none
 * after a hold or a slide. */
TEST_CASE(another_screens_press_waits_for_the_lift)
{
    for (int k = 0; k < 2; ++k) {
        dial_t d;
        start(&d, k != 0, DIAL_VIEW_LIFT);
        up(&d, 50u);
        down(&d, 300u);
        CHECK_EQ(d.press + d.stop, 0);
        up(&d, 100u);
        CHECK_EQ(d.press, 1);
        down(&d, 1100u);
        CHECK_EQ(d.hold, 1);
        up(&d, 100u);
        CHECK_EQ(d.press, 1);
        CHECK_EQ(d.stop, 0);
    }
}

/* MOTOR & ESC read as SAFE: an ARM may be on its way.  ARMED that comes
 * under the finger stops at once, ARMED that ends brings no second PRESS. */
TEST_CASE(armed_that_begins_or_ends_during_a_touch)
{
    for (int k = 0; k < 2; ++k) {
        dial_t d;
        start(&d, k != 0, DIAL_VIEW_MAYBE);
        up(&d, 50u);
        down(&d, 100u);
        CHECK_EQ(d.stop, 1);
        up(&d, 100u);
        CHECK_EQ(d.press, 1);       /* ARMED not yet read: at the lift too */
        down(&d, 100u);
        CHECK_EQ(d.stop, 2);
        d.view = DIAL_VIEW_STOP;
        down(&d, STEP);
        CHECK_EQ(d.stop, 3);
        down(&d, 100u);
        up(&d, 100u);
        CHECK_EQ(d.stop, 3);
        CHECK_EQ(d.press, 1);
        down(&d, 100u);
        CHECK_EQ(d.stop, 4);
        d.view = DIAL_VIEW_MAYBE;
        down(&d, 100u);
        up(&d, 100u);
        CHECK_EQ(d.stop, 4);
        CHECK_EQ(d.press, 1);
        CHECK_EQ(d.cue, 3);
    }
    dial_t d;
    /* The panel leaves MOTOR & ESC under the finger: no second PRESS, which
     * would open what its new screen has in the focus. */
    start(&d, true, DIAL_VIEW_MAYBE);
    up(&d, 50u);
    down(&d, 100u);
    d.view = DIAL_VIEW_LIFT;
    down(&d, 100u);
    up(&d, 100u);
    CHECK_EQ(d.stop, 1);
    CHECK_EQ(d.press, 0);
    /* ARMED comes under a finger that slid. */
    start(&d, true, DIAL_VIEW_LIFT);
    up(&d, 50u);
    down(&d, 50u);
    run(&d, DK518_READ_DOWN, 300u, 50u);
    d.view = DIAL_VIEW_STOP;
    run(&d, DK518_READ_DOWN, 300u, 50u);
    CHECK_EQ(d.stop, 1);
}

/* A touch the controller loses stays one touch when its finger is read
 * again; one that came down in the failures is a new one; a second finger
 * reads as a failure. */
TEST_CASE(a_cancelled_glass_neither_takes_the_stop_back_nor_repeats_it)
{
    dial_t d;
    start(&d, true, DIAL_VIEW_STOP);
    up(&d, 50u);
    down(&d, 50u);
    run(&d, DK518_READ_FAIL, 0u, 50u);
    down(&d, 100u);
    CHECK_EQ(d.stop, 1);
    CHECK_EQ(d.cue, 1);
    up(&d, 100u);
    CHECK_EQ(d.press, 0);
    /* Lost, lifted meanwhile; the next outage hides another touch. */
    down(&d, 50u);
    CHECK_EQ(d.stop, 2);
    run(&d, DK518_READ_FAIL, 0u, 50u);
    up(&d, 100u);
    run(&d, DK518_READ_FAIL, 0u, 50u);
    CHECK_EQ(d.stop, 2);
    down(&d, 50u);
    CHECK_EQ(d.stop, 3);
    CHECK_EQ(d.cue, 3);
    /* The same, with the throttle turned up under the failures: 0% again. */
    up(&d, 100u);
    down(&d, 50u);
    CHECK_EQ(d.stop, 4);
    run(&d, DK518_READ_FAIL, 0u, 120u);
    d.turned = true;
    run(&d, DK518_READ_FAIL, 0u, 100u);
    down(&d, 50u);
    CHECK_EQ(d.stop, 5);
    CHECK_EQ(d.cue, 5);
    /* An outage with nothing on the glass gives nothing. */
    up(&d, 100u);
    run(&d, DK518_READ_FAIL, 0u, 300u);
    up(&d, 100u);
    CHECK_EQ(d.stop, 5);
    CHECK_EQ(d.cue, 5);
    /* The second finger under the first one's touch. */
    down(&d, 50u);
    run(&d, DK518_READ_FAIL, 0u, 300u);
    down(&d, 50u);
    CHECK_EQ(d.stop, 6);
    CHECK_EQ(d.cue, 6);
}

/* A touch that answers the update's question is felt; one from before it,
 * or while the image runs, goes to nobody. */
TEST_CASE(the_updates_question_takes_its_touch_and_no_stop_goes)
{
    dial_t d;
    start(&d, true, DIAL_VIEW_STOP);
    d.yield = true;
    d.offer = true;
    down(&d, 100u);                 /* down before a read found it empty */
    CHECK_EQ(d.cue, 0);
    up(&d, 100u);
    CHECK_EQ(d.accept, 0);
    down(&d, 100u);
    CHECK_EQ(d.cue, 1);
    CHECK_EQ(d.accept, 0);
    up(&d, 100u);
    CHECK_EQ(d.accept, 1);
    CHECK_EQ(d.cue, 1);
    d.offer = false;                /* the image runs */
    up(&d, 100u);
    down(&d, 100u);
    CHECK_EQ(d.cue, 1);
    d.yield = false;                /* and ends under the finger */
    down(&d, 100u);
    up(&d, 100u);
    CHECK_EQ(d.stop + d.press + d.hold, 0);
    start(&d, false, DIAL_VIEW_STOP);
    d.yield = true;
    down(&d, 100u);
    up(&d, 100u);
    CHECK_EQ(d.cue + d.stop + d.press, 0);
}

/* A press in the switch-off's choice is the choice's: felt, no stop. */
TEST_CASE(the_choice_keeps_its_press)
{
    for (int k = 0; k < 2; ++k) {
        dial_t d;
        start(&d, k != 0, DIAL_VIEW_STOP);
        up(&d, 50u);
        down(&d, 5100u);
        up(&d, 100u);
        CHECK_EQ(d.stop, 1);
        CHECK_EQ(d.any & DIAL_BTN_KEEP, 0u);
        down(&d, 100u);
        CHECK_EQ(d.cue, 2);
        up(&d, 100u);
        CHECK(d.any & DIAL_BTN_KEEP);
        CHECK_EQ(d.stop, 1);
        CHECK_EQ(d.press, 0);
    }
}

TEST_CASE(the_view_stops_where_the_model_does_not_say_otherwise)
{
    dk_face_t f;
    memset(&f, 0, sizeof f);
    CHECK_EQ(dial_view(&f), DIAL_VIEW_STOP);
    f.have_screen = true;
    f.screen.face = DK_FACE_MOTOR;
    CHECK_EQ(dial_view(&f), DIAL_VIEW_STOP);        /* ARMED not known */
    f.have_state = true;
    CHECK_EQ(dial_view(&f), DIAL_VIEW_MAYBE);
    f.state.flags = DK_STA_ARMED;
    CHECK_EQ(dial_view(&f), DIAL_VIEW_STOP);
    f.state.flags = 0u;
    f.have_motor = true;
    f.motor.flags = DK_LIVE_ARMED;
    CHECK_EQ(dial_view(&f), DIAL_VIEW_STOP);
    f.motor.flags = 0u;
    CHECK_EQ(dial_view(&f), DIAL_VIEW_MAYBE);
    f.state.flags = DK_STA_ARMED;
    f.screen.face = DK_FACE_SERVO;
    CHECK_EQ(dial_view(&f), DIAL_VIEW_LIFT);
    f.screen.face = DK_FACE_NAV;
    CHECK_EQ(dial_view(&f), DIAL_VIEW_LIFT);
}

/** @brief Queue a gesture.  @param q the queue @param g dk_gesture_t
 *  @param is_stop a stop @param ms when */
static void add(dial_queue_t *q, uint8_t g, bool is_stop, uint32_t ms)
{
    const dial_gest_t e = { g, 0u, 0u, is_stop, ms };
    dial_queue_add(q, &e);
}

/* The panel calls the link LOST 1,000ms after the last EVENT, and an ARMED
 * bench goes SAFE: so long a stop waits.  Anything else goes with the link. */
TEST_CASE(a_stop_waits_for_the_link_until_the_panel_has_lost_it)
{
    dial_queue_t q;
    const uint32_t t0 = 0xFFFFFF00u;
    memset(&q, 0, sizeof q);
    CHECK(dial_queue_front(&q) == NULL);
    add(&q, DK_G_TAP, false, t0);
    add(&q, DK_G_PRESS, true, t0);
    add(&q, DK_G_HOLD, true, t0 + 100u);
    dial_queue_age(&q, true, t0 + DK_STALE_MS - 1u);
    CHECK_EQ(q.n, 3u);
    /* The HOLD's stamp lies after this pass's clock. */
    dial_queue_age(&q, false, t0 + 10u);
    CHECK_EQ(q.n, 2u);
    dial_queue_age(&q, false, t0 + DK_LOST_MS - 1u);
    CHECK_EQ(q.n, 2u);
    CHECK_EQ(dial_queue_front(&q)->gesture, DK_G_PRESS);
    /* A buffer that is full keeps it, one that takes it lets it go. */
    dial_queue_age(&q, true, t0 + DK_LOST_MS - 1u);
    CHECK_EQ(dial_queue_front(&q)->gesture, DK_G_PRESS);
    dial_queue_sent(&q);
    CHECK_EQ(dial_queue_front(&q)->gesture, DK_G_HOLD);
    dial_queue_age(&q, true, t0 + DK_LOST_MS + 99u);
    CHECK_EQ(q.n, 1u);
    dial_queue_age(&q, true, t0 + DK_LOST_MS + 100u);
    CHECK_EQ(q.n, 0u);
    dial_queue_sent(&q);
    CHECK_EQ(q.n, 0u);
    /* The link up and nothing taken for 300ms: a PRESS for SELECT ages. */
    add(&q, DK_G_PRESS, false, t0);
    dial_queue_age(&q, true, t0 + DK_STALE_MS);
    CHECK_EQ(q.n, 0u);
}

/* Known to be on another screen, a waiting 0% is nobody's; a HOLD goes. */
TEST_CASE(a_waiting_stop_goes_to_no_other_screen)
{
    dial_queue_t q;
    memset(&q, 0, sizeof q);
    add(&q, DK_G_PRESS, true, 0u);
    add(&q, DK_G_HOLD, true, 1u);
    add(&q, DK_G_PRESS, false, 2u);
    dial_queue_view(&q, DIAL_VIEW_STOP);
    dial_queue_view(&q, DIAL_VIEW_MAYBE);
    CHECK_EQ(q.n, 3u);
    dial_queue_view(&q, DIAL_VIEW_LIFT);
    CHECK_EQ(q.n, 2u);
    CHECK_EQ(q.g[0].gesture, DK_G_HOLD);
    CHECK_EQ(q.g[1].gesture, DK_G_PRESS);
    CHECK_EQ(dial_view_now(DIAL_VIEW_LIFT, false), DIAL_VIEW_LIFT);
    CHECK_EQ(dial_view_now(DIAL_VIEW_MAYBE, false), DIAL_VIEW_STOP);
    CHECK_EQ(dial_view_now(DIAL_VIEW_MAYBE, true), DIAL_VIEW_MAYBE);
}

/* The panel tells a stop from a SELECT or CENTER by the button's bit. */
TEST_CASE(a_stop_carries_the_down_bit_and_a_lifts_press_never)
{
    const uint8_t other = DK_BTN_TOUCH | DK_BTN_STAMP;
    const dial_gest_t stop = { DK_G_PRESS, 0u, 0u, true, 0u };
    const dial_gest_t lift = { DK_G_PRESS, 0u, 0u, false, 0u };
    const dial_gest_t hold = { DK_G_HOLD, 0u, 0u, true, 0u };
    for (unsigned b = 0u; b < 8u; ++b) {
        const uint8_t on = (uint8_t)b;
        CHECK_EQ(dial_queue_buttons(on, &stop), (on & other) | DK_BTN_SCREEN);
        CHECK_EQ(dial_queue_buttons(on, &lift), on & other);
        CHECK_EQ(dial_queue_buttons(on, &hold), on);
        CHECK_EQ(dial_queue_buttons(on, NULL), on);
    }
}

TEST_CASE(a_full_queue_makes_room_for_a_stop)
{
    dial_queue_t q;
    memset(&q, 0, sizeof q);
    add(&q, DK_G_HOLD, true, 0u);
    for (unsigned i = 0u; i < DIAL_QUEUE_MAX; ++i) {
        add(&q, DK_G_TAP, false, i);
    }
    CHECK_EQ(q.n, DIAL_QUEUE_MAX);
    add(&q, DK_G_PRESS, true, 9u);
    CHECK_EQ(q.n, DIAL_QUEUE_MAX);
    CHECK_EQ(q.g[0].gesture, DK_G_HOLD);
    CHECK_EQ(q.g[2].ms, 1u);            /* the newest tap went */
    CHECK_EQ(q.g[3].gesture, DK_G_PRESS);
    for (unsigned i = 0u; i < 2u * DIAL_QUEUE_MAX; ++i) {
        add(&q, DK_G_PRESS, true, 10u);
    }
    CHECK_EQ(q.n, DIAL_QUEUE_MAX);
    CHECK_EQ(q.g[0].gesture, DK_G_HOLD);
}

int main(void)
{
    RUN(a_touch_is_felt_as_it_comes_down_and_once);
    RUN(the_stop_goes_with_the_touch_and_no_press_after_it);
    RUN(another_screens_press_waits_for_the_lift);
    RUN(armed_that_begins_or_ends_during_a_touch);
    RUN(a_cancelled_glass_neither_takes_the_stop_back_nor_repeats_it);
    RUN(the_updates_question_takes_its_touch_and_no_stop_goes);
    RUN(the_choice_keeps_its_press);
    RUN(the_view_stops_where_the_model_does_not_say_otherwise);
    RUN(a_stop_waits_for_the_link_until_the_panel_has_lost_it);
    RUN(a_waiting_stop_goes_to_no_other_screen);
    RUN(a_stop_carries_the_down_bit_and_a_lifts_press_never);
    RUN(a_full_queue_makes_room_for_a_stop);
    return test_summary("dial_touch");
}
