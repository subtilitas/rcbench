/**
 * @file
 * @brief ARM and DISARM of the receiver pass-through on the RECEIVER screen
 *         (analyser_pass.c): the right footer slot while the pass-through is
 *         enabled, the 2s hold through the arming service
 *         (servo_screen_rx_post()), DISARM on the press, the answer waited for,
 *         and what leaving does.
 *
 * Cases:
 * - the_middle_slot_is_arm_only_while_the_pass_through_is_enabled
 * - a_hold_of_2s_asks_an_arm_with_the_servo_profiles_range
 * - a_tap_shorter_than_2s_arms_nothing
 * - a_finger_that_leaves_ends_the_hold
 * - the_hold_ends_when_the_bench_arms_or_the_pass_through_goes
 * - a_stop_during_the_hold_ends_it_and_an_on_after_it_arms
 * - disarm_acts_on_the_press
 * - a_refused_arm_ends_its_wait_and_a_foreign_stamp_does_not
 * - the_wait_for_the_bench_ends_at_3s
 * - an_arm_that_lands_after_the_wait_is_taken_back_and_leaving_disarms
 * - any_interleaving_of_ends_leaves_the_bench_safe_within_6500ms
 * - a_collected_arm_refused_after_the_wait_retires_the_ownership
 * - a_late_success_after_the_wait_is_still_taken_back
 * - an_arm_of_another_owner_is_never_disarmed_by_the_receivers_watch
 * - off_while_the_arm_settles_retires_it_and_a_later_motor_arm_is_left_alone
 * - every_end_cancels_the_arms_posted_before_it_and_no_later_one
 * - arm_waits_while_the_iomcus_map_is_not_the_panels_and_names_the_output
 * - off_by_a_second_finger_ends_a_hold_that_has_posted_nothing
 * - leaving_takes_back_an_arm_this_screen_gave_and_no_other
 * - a_touch_loss_after_the_hold_withdraws_an_arm_not_yet_collected
 * - off_while_armed_acts_on_the_press
 * - the_footer_draws_arm_disarm_and_the_state_under_the_name
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <string.h>

#include "band_rig.h"
#include "button_look.h"
#include "greatest.h"
#include "rx_bound.h"

#include "analyser_pass.h"
#include "analyser_screen.h"
#include "link_pages_rx.h"
#include "rx_cancel.h"
#include "rx_pass_map.h"
#include "servo_screen.h"
#include "settings.h"
#include "ui_footer.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "../../shared/ui/receiver/analyser_pass_test.h"

#define W UI_PANEL_W
#define H UI_PANEL_H

static gfx_color_t *fb;
static gfx_canvas_t cv;

static rx_pass_feed_t live_feed(bool armed)
{
    rx_pass_feed_t f;

    memset(&f, 0, sizeof(f));
    f.up = true;
    f.has_page = true;
    f.known = true;
    f.enabled = true;
    f.want_on = true;
    f.state = (uint8_t)LINK_RXP_LIVE;
    f.armed = armed;
    f.armed_own = armed;
    return f;
}

static void drain(void)
{
    servo_cmd_t c;

    while (servo_screen_rx_take(&c)) {
    }
    (void)rx_pass_cmd_poll(NULL, NULL);
}

static void fresh(void)
{
    rx_pass_feed_t f = live_feed(false);

    servo_fn_screen(SERVO_FN_LIVE)->reset();
    analyser_pass_reset();
    if (fb == NULL) {
        fb = calloc((size_t)W * H, sizeof(gfx_color_t));
        REQUIRE_ALLOC(fb);
    }
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    gfx_canvas_init(&cv, fb, W, H, W);
    ui_theme_set(UI_THEME_DARK);
    ui_text_set_language(UI_LANG_EN);
    rx_bound_mapped();
    rxp_ui_feed(&f);
    analyser_pass_leave();
    drain();
    analyser_pass_cancel();
}

static touch_event_t at_ev(touch_event_type_t t, gfx_rect_t r, uint8_t id);

static touch_event_t at(touch_event_type_t t, gfx_rect_t r, uint8_t id)
{
    touch_event_t e = { t, { id, (int16_t)(r.x + r.w / 2), (int16_t)(r.y + r.h / 2), 40 }, 0u };

    return e;
}

static touch_event_t at_ev(touch_event_type_t t, gfx_rect_t r, uint8_t id)
{
    return at(t, r, id);
}

static gfx_rect_t arm_slot(void)
{
    return ui_footer_rect(UI_FOOTER_HOLD);
}

/** @brief Presses ARM, runs @p s seconds in 0.1s frames, lifts. */
static void hold_for(float s)
{
    const touch_event_t d = at(TOUCH_EVENT_DOWN, arm_slot(), 1u);
    const touch_event_t u = at(TOUCH_EVENT_UP, arm_slot(), 1u);

    CHECK(analyser_pass_event(&d, 0u, 0u));
    for (float t = 0.0f; t < s - 0.001f; t += 0.1f) {
        analyser_pass_tick(0.1f);
    }
    (void)analyser_pass_event(&u, 0u, 0u);
}

TEST_CASE(the_middle_slot_is_arm_only_while_the_pass_through_is_enabled)
{
    rx_pass_feed_t f = live_feed(false);
    servo_cmd_t c;
    const touch_event_t d = at(TOUCH_EVENT_DOWN, arm_slot(), 1u);

    fresh();
    f.enabled = false;
    f.want_on = false;
    f.state = (uint8_t)LINK_RXP_OFF;
    rxp_ui_feed(&f);
    CHECK(!analyser_pass_event(&d, 0u, 0u));
    for (int i = 0; i < 30; ++i) {
        analyser_pass_tick(0.1f);
    }
    CHECK(!servo_screen_rx_take(&c));
    f = live_feed(false);
    f.has_page = false;
    f.up = false;
    rxp_ui_feed(&f);
    CHECK(!analyser_pass_event(&d, 0u, 0u));
}

TEST_CASE(a_hold_of_2s_asks_an_arm_with_the_servo_profiles_range)
{
    servo_cmd_t c;
    const touch_event_t d = at(TOUCH_EVENT_DOWN, arm_slot(), 1u);
    const touch_event_t u = at(TOUCH_EVENT_UP, arm_slot(), 1u);

    fresh();
    CHECK(analyser_pass_event(&d, 0u, 0u));
    for (int i = 0; i < 19; ++i) {
        analyser_pass_tick(0.1f);
    }
    CHECK(!servo_screen_rx_take(&c));          /* 1.9s: not yet */
    analyser_pass_tick(0.15f);
    CHECK(servo_screen_rx_take(&c));
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_ARM);
    CHECK(c.ask != 0u);
    CHECK(c.max_us > c.min_us);
    CHECK(c.min_us >= 500u && c.max_us <= 2500u);
    CHECK(!servo_screen_rx_take(&c));          /* once */
    (void)analyser_pass_event(&u, 0u, 0u);
    CHECK(!servo_screen_rx_take(&c));          /* the lift adds nothing */
}

TEST_CASE(a_tap_shorter_than_2s_arms_nothing)
{
    servo_cmd_t c;

    fresh();
    hold_for(0.0f);
    CHECK(!servo_screen_rx_take(&c));
    hold_for(1.5f);
    CHECK(!servo_screen_rx_take(&c));
    hold_for(1.9f);
    CHECK(!servo_screen_rx_take(&c));
    /* And after a short one, a full hold arms. */
    hold_for(2.1f);
    CHECK(servo_screen_rx_take(&c));
}

TEST_CASE(a_finger_that_leaves_ends_the_hold)
{
    servo_cmd_t c;
    const touch_event_t d = at(TOUCH_EVENT_DOWN, arm_slot(), 1u);
    const touch_event_t away = at(TOUCH_EVENT_MOVE, (gfx_rect_t){ 10, 100, 20, 20 }, 1u);

    fresh();
    CHECK(analyser_pass_event(&d, 0u, 0u));
    for (int i = 0; i < 10; ++i) {
        analyser_pass_tick(0.1f);
    }
    (void)analyser_pass_event(&away, 0u, 0u);
    for (int i = 0; i < 20; ++i) {
        analyser_pass_tick(0.1f);
    }
    CHECK(!servo_screen_rx_take(&c));
    /* A lost touch drops the hold too. */
    CHECK(analyser_pass_event(&d, 0u, 0u));
    analyser_pass_cancel();
    for (int i = 0; i < 30; ++i) {
        analyser_pass_tick(0.1f);
    }
    CHECK(!servo_screen_rx_take(&c));
}

TEST_CASE(the_hold_ends_when_the_bench_arms_or_the_pass_through_goes)
{
    servo_cmd_t c;
    rx_pass_feed_t f;
    const touch_event_t d = at(TOUCH_EVENT_DOWN, arm_slot(), 1u);

    fresh();
    CHECK(analyser_pass_event(&d, 0u, 0u));
    for (int i = 0; i < 10; ++i) {
        analyser_pass_tick(0.1f);
    }
    f = live_feed(true);                       /* armed from elsewhere */
    rxp_ui_feed(&f);
    for (int i = 0; i < 20; ++i) {
        analyser_pass_tick(0.1f);
    }
    CHECK(!servo_screen_rx_take(&c));
    fresh();
    CHECK(analyser_pass_event(&d, 0u, 0u));
    for (int i = 0; i < 10; ++i) {
        analyser_pass_tick(0.1f);
    }
    f = live_feed(false);
    f.enabled = false;                         /* OFF under the finger */
    f.state = (uint8_t)LINK_RXP_OFF;
    rxp_ui_feed(&f);
    for (int i = 0; i < 20; ++i) {
        analyser_pass_tick(0.1f);
    }
    CHECK(!servo_screen_rx_take(&c));
}

/* A STOP during the 2s hold ends the pass-through (the module's ON ends with
 * the reason STOP and ENABLE reads 0): the hold ends with it and posts no ARM,
 * and an ON after the stop gives a hold that arms. */
TEST_CASE(a_stop_during_the_hold_ends_it_and_an_on_after_it_arms)
{
    servo_cmd_t c;
    rx_pass_feed_t f;
    const touch_event_t d = at(TOUCH_EVENT_DOWN, arm_slot(), 1u);

    fresh();
    CHECK(analyser_pass_event(&d, 0u, 0u));
    for (int i = 0; i < 10; ++i) {
        analyser_pass_tick(0.1f);
    }
    f = live_feed(false);
    f.enabled = false;                         /* the stop ended the ON */
    f.want_on = false;
    f.reason = (uint8_t)RXP_R_STOP;
    f.state = (uint8_t)LINK_RXP_OFF;
    rxp_ui_feed(&f);
    for (int i = 0; i < 30; ++i) {
        analyser_pass_tick(0.1f);
    }
    CHECK(!servo_screen_rx_take(&c));          /* the hold posted nothing */
    f = live_feed(false);                      /* ON again, enabled */
    rxp_ui_feed(&f);
    hold_for(2.1f);
    CHECK(servo_screen_rx_take(&c));
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_ARM);
}

TEST_CASE(disarm_acts_on_the_press)
{
    servo_cmd_t c;
    rx_pass_feed_t f = live_feed(true);
    const touch_event_t d = at(TOUCH_EVENT_DOWN, arm_slot(), 1u);

    fresh();
    rxp_ui_feed(&f);
    CHECK(analyser_pass_event(&d, 0u, 0u));
    CHECK(servo_screen_rx_take(&c));
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_DISARM);
    CHECK_EQ(c.ask, 0u);
}

TEST_CASE(a_refused_arm_ends_its_wait_and_a_foreign_stamp_does_not)
{
    servo_cmd_t c;
    uint32_t ask;

    fresh();
    hold_for(2.1f);
    CHECK(servo_screen_rx_take(&c));
    ask = c.ask;
    analyser_pass_arm_refused(ask + 1u);
    analyser_pass_arm_refused(0u);
    {
        const touch_event_t d = at(TOUCH_EVENT_DOWN, arm_slot(), 2u);

        CHECK(analyser_pass_event(&d, 0u, 0u));   /* still waiting: no hold */
        for (int i = 0; i < 20; ++i) {
            analyser_pass_tick(0.1f);
        }
        CHECK(!servo_screen_rx_take(&c));
        analyser_pass_cancel();
    }
    analyser_pass_arm_refused(ask);
    hold_for(2.1f);                            /* the wait is over: arms again */
    CHECK(servo_screen_rx_take(&c));
    CHECK(c.ask != ask);
}

TEST_CASE(the_wait_for_the_bench_ends_at_3s)
{
    servo_cmd_t c;

    fresh();
    hold_for(2.1f);
    CHECK(servo_screen_rx_take(&c));
    for (int i = 0; i < 28; ++i) {
        analyser_pass_tick(0.1f);
    }
    {
        const touch_event_t d = at(TOUCH_EVENT_DOWN, arm_slot(), 3u);

        CHECK(analyser_pass_event(&d, 0u, 0u));    /* still waiting: no hold */
        for (int i = 0; i < 25; ++i) {
            analyser_pass_tick(0.1f);
        }
        /* No answer in 3s: a DISARM, never a second ARM. */
        CHECK(servo_screen_rx_take(&c));
        CHECK_EQ((int)c.kind, (int)SERVO_CMD_DISARM);
        CHECK(!servo_screen_rx_take(&c));
        analyser_pass_cancel();
    }
    for (int i = 0; i < 10; ++i) {
        analyser_pass_tick(0.1f);
    }
    hold_for(2.1f);
    CHECK(servo_screen_rx_take(&c));
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_ARM);
}

/* The ownership of an ARM ends on an explicit end only: an ARM that lands
 * after its wait expired is taken back, and leaving always disarms. */
TEST_CASE(an_arm_that_lands_after_the_wait_is_taken_back_and_leaving_disarms)
{
    servo_cmd_t c;
    rx_pass_feed_t f;

    fresh();
    hold_for(2.1f);
    CHECK(servo_screen_rx_take(&c));
    for (int i = 0; i < 32; ++i) {
        analyser_pass_tick(0.1f);
    }
    CHECK(servo_screen_rx_take(&c));            /* the timeout's DISARM */
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_DISARM);
    f = live_feed(true);                        /* the late ARM lands */
    rxp_ui_feed(&f);
    analyser_pass_tick(0.1f);
    CHECK(servo_screen_rx_take(&c));            /* and is answered */
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_DISARM);
    analyser_pass_tick(0.1f);
    CHECK(!servo_screen_rx_take(&c));           /* once per landing */
    f = live_feed(false);                       /* SAFE confirmed */
    rxp_ui_feed(&f);
    analyser_pass_tick(0.1f);
    analyser_pass_leave();
    CHECK(!servo_screen_rx_take(&c));           /* the ownership has ended */
    /* An ARM never answered: leaving after the timeout still disarms. */
    fresh();
    hold_for(2.1f);
    CHECK(servo_screen_rx_take(&c));
    for (int i = 0; i < 32; ++i) {
        analyser_pass_tick(0.1f);
    }
    CHECK(servo_screen_rx_take(&c));            /* the timeout's DISARM */
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_DISARM);
    analyser_pass_leave();
    CHECK(!servo_screen_rx_take(&c));           /* sent once for this end */
}

/*
 * Random interleavings of the events that end an ARM against an arming
 * service that answers late.  The bench runs the commands this screen posts
 * in order: an ARM completes after its delay (0 to 6000ms) and arms or is
 * refused, a DISARM completes when the bench is free, and a STOP disarms at
 * once and drops every ARM still on its way.  Whatever the order of
 * hold-complete, OFF, leave, touch loss, STOP, link loss and a refusal of the
 * pass-through, the bench is SAFE from 6.5s after the first end, and stays so.
 */
#define EVENTS 6
#define K_OFF 0
#define K_LEAVE 1
#define K_TOUCH 2
#define K_STOP 3
#define K_LINK 4
#define K_CUT 5

typedef struct {
    float    done[16];
    int      kind[16];     /* 0 ARM, 1 DISARM, 2 STOP */
    bool     refused[16];
    bool     dropped[16];
    unsigned n;
    float    free_at;
} sim_bench_t;

static bool sim_armed_at(const sim_bench_t *b, float t)
{
    bool armed = false;
    bool used[16] = { false };

    for (unsigned k = 0u; k < b->n; ++k) {
        unsigned best = 16u;

        for (unsigned i = 0u; i < b->n; ++i) {
            if (!used[i] && b->done[i] <= t
                && (best == 16u || b->done[i] < b->done[best])) {
                best = i;
            }
        }
        if (best == 16u) {
            break;
        }
        used[best] = true;
        if (b->kind[best] == 0) {
            armed = !(b->refused[best] || b->dropped[best]);
        } else {
            armed = false;
        }
    }
    return armed;
}

static void sim_take(sim_bench_t *b, float now, float delay, bool refuse)
{
    servo_cmd_t c;

    while (servo_screen_rx_take(&c) && b->n < 16u) {
        const float start = now > b->free_at ? now : b->free_at;
        const bool arm = c.kind == SERVO_CMD_ARM;

        b->kind[b->n] = arm ? 0 : 1;
        b->refused[b->n] = arm && refuse;
        b->dropped[b->n] = false;
        b->done[b->n] = start + (arm ? delay : 0.0f);
        b->free_at = b->done[b->n];
        ++b->n;
    }
}

static uint32_t sim_rand(uint32_t *s)
{
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

TEST_CASE(any_interleaving_of_ends_leaves_the_bench_safe_within_6500ms)
{
    uint32_t seed = 12345u;
    unsigned checked = 0u;

    for (unsigned it = 0u; it < 4000u; ++it) {
        sim_bench_t b;
        float when[EVENTS];
        bool has[EVENTS];
        const float delay = (float)(sim_rand(&seed) % 25u) * 0.25f;
        const bool refuse = (sim_rand(&seed) % 4u) == 0u;
        bool left = false, link_up = true, pt_on = true;
        float t_post = -1.0f, t_end = 1.0e9f, t_first = -1.0f;
        const gfx_rect_t sw = analyser_pass_switch_rect();

        memset(&b, 0, sizeof(b));
        for (int k = 0; k < EVENTS; ++k) {
            has[k] = (sim_rand(&seed) % 3u) == 0u;
            when[k] = (float)(sim_rand(&seed) % 120u) * 0.1f;
        }
        fresh();
        {
            const touch_event_t d = at_ev(TOUCH_EVENT_DOWN, arm_slot(), 1u);

            (void)analyser_pass_event(&d, 0u, 0u);
        }
        for (int f10 = 0; f10 < 240; ++f10) {
            const float t = (float)f10 * 0.1f;
            rx_pass_feed_t f = live_feed(sim_armed_at(&b, t));

            f.up = link_up;
            f.enabled = pt_on && link_up;
            f.want_on = f.enabled;
            f.state = f.enabled ? (uint8_t)LINK_RXP_LIVE : (uint8_t)LINK_RXP_OFF;
            rxp_ui_feed(&f);
            for (int k = 0; k < EVENTS; ++k) {
                if (!has[k] || when[k] > t || when[k] <= t - 0.1f) {
                    continue;
                }
                if (k == K_OFF) {
                    const touch_event_t d = at_ev(TOUCH_EVENT_DOWN, sw, 9u);

                    (void)analyser_pass_stop_press(&d);
                    pt_on = false;
                } else if (k == K_LEAVE && !left) {
                    analyser_pass_leave();
                    left = true;
                } else if (k == K_TOUCH) {
                    analyser_pass_cancel();
                } else if (k == K_STOP) {
                    b.kind[b.n] = 2;
                    b.done[b.n] = t;
                    b.refused[b.n] = false;
                    for (unsigned i = 0u; i < b.n; ++i) {
                        b.dropped[i] = b.dropped[i] || b.done[i] > t;
                    }
                    ++b.n;
                    pt_on = false;
                } else if (k == K_LINK) {
                    link_up = false;
                } else if (k == K_CUT) {
                    pt_on = false;
                }
                if (t_first < 0.0f) {
                    t_first = t;
                }
                if (t_post >= 0.0f && t < t_end) {
                    t_end = t;
                }
            }
            if (!left) {
                analyser_pass_tick(0.1f);
            } else {
                analyser_pass_watch_idle(0.1f);
            }
            {
                const unsigned before = b.n;

                sim_take(&b, t, delay, refuse);
                if (b.n > before && t_post < 0.0f && b.kind[before] == 0) {
                    t_post = t;
                }
            }
            if (refuse && t_post >= 0.0f && t >= t_post + delay
                && delay <= 3.0f) {
                analyser_pass_arm_refused(1u);
            }
        }
        if (t_post >= 0.0f && t_first >= 0.0f && t_post > t_first) {
            /* The hold was still running when an end came: nothing is
             * asked after it. */
            T_FAIL("it %u: ARM asked at %.1fs after an end at %.1fs", it,
                   (double)t_post, (double)t_first);
            break;
        }
        if (t_post < 0.0f) {
            continue;                   /* an end came before the hold was done */
        }
        if (delay > 3.0f && t_post + 3.0f < t_end) {
            t_end = t_post + 3.0f;      /* the 3s wait is an end too */
        }
        if (t_end > 1.0e8f || t_end + 6.5f > 23.0f) {
            continue;                   /* nothing ended it: it may stand */
        }
        for (float t = t_end + 6.5f; t <= 23.9f; t += 0.5f) {
            if (sim_armed_at(&b, t)) {
                T_FAIL("it %u delay %.2f refuse %d: ARMED at %.1fs, ended at %.1fs",
                       it, (double)delay, (int)refuse, (double)t, (double)t_end);
                break;
            }
        }
        ++checked;
    }
    CHECK(checked > 400u);
}

TEST_CASE(a_collected_arm_refused_after_the_wait_retires_the_ownership)
{
    servo_cmd_t c;
    rx_pass_feed_t f;
    uint32_t stamp;

    fresh();
    hold_for(2.1f);
    CHECK(servo_screen_rx_take(&c));
    stamp = c.ask;
    for (int i = 0; i < 40; ++i) {
        analyser_pass_tick(0.1f);               /* the 3s wait ends at 3s */
    }
    CHECK(servo_screen_rx_take(&c));            /* the timeout's DISARM */
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_DISARM);
    analyser_pass_arm_refused(stamp);           /* the refusal comes at 4s */
    /* A MOTOR run arms the bench: this screen leaves it alone. */
    f = live_feed(true);
    rxp_ui_feed(&f);
    for (int i = 0; i < 5; ++i) {
        analyser_pass_tick(0.1f);
    }
    CHECK(!servo_screen_rx_take(&c));
    analyser_pass_leave();
    CHECK(!servo_screen_rx_take(&c));
}

TEST_CASE(a_late_success_after_the_wait_is_still_taken_back)
{
    servo_cmd_t c;
    rx_pass_feed_t f;

    fresh();
    hold_for(2.1f);
    CHECK(servo_screen_rx_take(&c));
    for (int i = 0; i < 40; ++i) {
        analyser_pass_tick(0.1f);
    }
    CHECK(servo_screen_rx_take(&c));
    f = live_feed(true);                        /* it lands at 4s */
    rxp_ui_feed(&f);
    analyser_pass_tick(0.1f);
    CHECK(servo_screen_rx_take(&c));
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_DISARM);
}

/* Another screen's arm (the bench ARMED, the arm not the receiver's) is never
 * answered by a DISARM of RECEIVER's watch, whatever RECEIVER did before: a
 * DISARM leaves only on the frame of an end of its own (OFF, leaving, a lost
 * touch) or of its 3s wait. */
TEST_CASE(an_arm_of_another_owner_is_never_disarmed_by_the_receivers_watch)
{
    uint32_t seed = 777u;
    unsigned checked = 0u;

    for (unsigned it = 0u; it < 3000u; ++it) {
        const float t_other = (float)(sim_rand(&seed) % 100u) * 0.1f;
        float when_off = -1.0f, when_leave = -1.0f, when_touch = -1.0f;
        float t_post = -1.0f;
        bool left = false;
        const gfx_rect_t sw = analyser_pass_switch_rect();

        if (sim_rand(&seed) % 2u == 0u) {
            when_off = (float)(sim_rand(&seed) % 100u) * 0.1f;
        }
        if (sim_rand(&seed) % 3u == 0u) {
            when_leave = (float)(sim_rand(&seed) % 100u) * 0.1f;
        }
        if (sim_rand(&seed) % 3u == 0u) {
            when_touch = (float)(sim_rand(&seed) % 100u) * 0.1f;
        }
        fresh();
        {
            const touch_event_t d = at_ev(TOUCH_EVENT_DOWN, arm_slot(), 1u);

            (void)analyser_pass_event(&d, 0u, 0u);
        }
        for (int f10 = 0; f10 < 160; ++f10) {
            const float t = (float)f10 * 0.1f;
            rx_pass_feed_t f = live_feed(false);
            servo_cmd_t c;
            bool event = false;

            /* From t_other on another screen's arm holds the bench. */
            f.armed = t >= t_other;
            f.armed_own = false;
            rxp_ui_feed(&f);
            if (when_off >= 0.0f && when_off <= t && when_off > t - 0.1f) {
                const touch_event_t d = at_ev(TOUCH_EVENT_DOWN, sw, 9u);

                (void)analyser_pass_stop_press(&d);
                event = true;
            }
            if (when_leave >= 0.0f && when_leave <= t && when_leave > t - 0.1f
                && !left) {
                analyser_pass_leave();
                left = true;
                event = true;
            }
            if (when_touch >= 0.0f && when_touch <= t && when_touch > t - 0.1f) {
                analyser_pass_cancel();
                event = true;
            }
            if (!left) {
                analyser_pass_tick(0.1f);
            } else {
                analyser_pass_watch_idle(0.1f);
            }
            while (servo_screen_rx_take(&c)) {
                if (c.kind == SERVO_CMD_ARM && t_post < 0.0f) {
                    t_post = t;
                }
                if (c.kind == SERVO_CMD_DISARM && !event
                    && !(t_post >= 0.0f && t >= t_post + 2.9f
                         && t <= t_post + 3.3f)) {
                    T_FAIL("it %u: a DISARM at %.1fs with no end of its own, "
                           "another owner armed at %.1fs", it, (double)t,
                           (double)t_other);
                    return;
                }
            }
        }
        ++checked;
    }
    CHECK(checked > 2000u);
}

TEST_CASE(off_while_the_arm_settles_retires_it_and_a_later_motor_arm_is_left_alone)
{
    servo_cmd_t c;
    rx_pass_feed_t f = live_feed(false);
    const touch_event_t off = at(TOUCH_EVENT_DOWN,
                                 analyser_pass_switch_rect(), 2u);
    uint32_t stamp;

    fresh();
    hold_for(2.1f);
    CHECK(servo_screen_rx_take(&c));
    stamp = c.ask;
    CHECK(analyser_pass_stop_press(&off));      /* OFF while the arm settles */
    CHECK(servo_screen_rx_take(&c));
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_DISARM);
    analyser_pass_arm_refused(stamp);           /* the policy refused its stamp */
    /* A MOTOR run arms the bench. */
    f.armed = true;
    f.armed_own = false;
    rxp_ui_feed(&f);
    for (int i = 0; i < 40; ++i) {
        analyser_pass_tick(0.1f);
    }
    CHECK(!servo_screen_rx_take(&c));
    analyser_pass_leave();
    CHECK(!servo_screen_rx_take(&c));
}

/* Every end of the screen's own raises the cancellation watermark
 * (rx_cancel.h) over the ARM posted before it, whether or not that ARM was
 * taken from the mailbox, and an ARM posted after the end is not covered: the
 * cancellation is a number, so no queue pressure or pass order loses it. */
TEST_CASE(every_end_cancels_the_arms_posted_before_it_and_no_later_one)
{
    servo_cmd_t c;

    for (unsigned end = 0u; end < 4u; ++end) {
        uint32_t stamp;
        const touch_event_t off = at(TOUCH_EVENT_DOWN,
                                     analyser_pass_switch_rect(), 2u);

        rx_cancel_reset();
        fresh();
        hold_for(2.1f);                         /* the ARM is posted */
        CHECK(servo_screen_rx_take(&c));        /* queued on the control side */
        stamp = c.ask;
        CHECK(stamp != 0u);
        CHECK(!rx_cancelled(stamp));
        if (end == 0u) {
            CHECK(analyser_pass_stop_press(&off));      /* OFF */
        } else if (end == 1u) {
            analyser_pass_leave();                      /* leaving */
        } else if (end == 2u) {
            analyser_pass_cancel();                     /* a lost touch */
            analyser_pass_leave();
        } else {
            for (int i = 0; i < 40; ++i) {              /* the 3s wait */
                analyser_pass_tick(0.1f);
            }
        }
        CHECK(rx_cancelled(stamp));
        /* An ARM posted after the end is not covered by it. */
        drain();
        fresh();
        hold_for(2.1f);
        if (servo_screen_rx_take(&c)) {
            CHECK(!rx_cancelled(c.ask));
            CHECK(c.ask > stamp);
        }
    }
}

TEST_CASE(arm_waits_while_the_iomcus_map_is_not_the_panels_and_names_the_output)
{
    servo_cmd_t c;
    rx_pass_feed_t f = live_feed(false);
    const touch_event_t d = at(TOUCH_EVENT_DOWN, arm_slot(), 1u);

    fresh();
    f.map_diff = 0x0001u;                       /* output 1 differs */
    rxp_ui_feed(&f);
    CHECK(analyser_pass_event(&d, 0u, 0u));     /* the press is taken ... */
    for (int i = 0; i < 30; ++i) {
        analyser_pass_tick(0.1f);               /* ... and no hold runs */
    }
    CHECK(!servo_screen_rx_take(&c));
    /* A hold under way when the maps part ends. */
    fresh();
    f.map_diff = 0u;
    rxp_ui_feed(&f);
    CHECK(analyser_pass_event(&d, 0u, 0u));
    for (int i = 0; i < 10; ++i) {
        analyser_pass_tick(0.1f);
    }
    f.map_diff = 0x0004u;
    rxp_ui_feed(&f);
    for (int i = 0; i < 20; ++i) {
        analyser_pass_tick(0.1f);
    }
    CHECK(!servo_screen_rx_take(&c));
    /* The maps agree: ARM asks. */
    fresh();
    f.map_diff = 0u;
    rxp_ui_feed(&f);
    hold_for(2.1f);
    CHECK(servo_screen_rx_take(&c));
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_ARM);
}

/* ARM's colour goes with its press: green takes a hold; grey, with the bench
 * ARMED from another screen or the IOmcu's map another, names the reason on
 * the press and holds nothing.  Its own ARMED is DISARM, red. */
TEST_CASE(arm_is_grey_with_its_reason_while_the_hold_would_do_nothing)
{
    const touch_event_t d = at(TOUCH_EVENT_DOWN, arm_slot(), 1u);
    servo_cmd_t c;

    for (int why = 0; why < 3; ++why) {
        rx_pass_feed_t f = live_feed(false);

        fresh();
        band_live();
        f.armed = why == 1;
        f.map_diff = why == 2 ? 0x0001u : 0u;
        rxp_ui_feed(&f);
        analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_SBUS);
        CHECK(button_looks(fb, arm_slot(), "HOLD 2s: ARM",
                           why == 0 ? UI_ACTION_AVAILABLE : UI_ACTION_REFUSED,
                           UI_FONT_BODY));
        CHECK(analyser_pass_event(&d, 0u, 0u));
        CHECK_EQ(band()[0] != '\0', why != 0);
        if (why == 1) {
            CHECK_STR_EQ(band(), TR(RXP_REFUSE_ARMED));
        } else if (why == 2) {
            /* No reading of the outputs: no output has a name. */
            static bind_reading_t r;
            memset(&r, 0, sizeof(r));
            r.state = BIND_READ_NONE;
            outputs_screen_set_reading(&r);
            ui_router_set_alert(NULL);
            CHECK(analyser_pass_event(&d, 0u, 0u));
            CHECK_STR_EQ(band(), TR(RXP_MAP_UNREAD));
        }
        for (int i = 0; i < 25; ++i) {
            analyser_pass_tick(0.1f);
        }
        CHECK_EQ(servo_screen_rx_take(&c), why == 0);
    }
    rx_pass_feed_t f = live_feed(true);
    fresh();
    f.armed_own = true;
    rxp_ui_feed(&f);
    analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_SBUS);
    CHECK(button_looks(fb, arm_slot(), "DISARM", UI_ACTION_ACTIVE,
                       UI_FONT_BODY));
}

TEST_CASE(off_by_a_second_finger_ends_a_hold_that_has_posted_nothing)
{
    servo_cmd_t c;
    const touch_event_t d = at(TOUCH_EVENT_DOWN, arm_slot(), 1u);
    const touch_event_t off = at(TOUCH_EVENT_DOWN,
                                 analyser_pass_switch_rect(), 2u);

    fresh();
    CHECK(analyser_pass_event(&d, 0u, 0u));
    for (int i = 0; i < 19; ++i) {
        analyser_pass_tick(0.1f);               /* 1.9s of the 2s hold */
    }
    CHECK(analyser_pass_stop_press(&off));
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 2u);
    for (int i = 0; i < 3; ++i) {
        analyser_pass_tick(0.05f);              /* 0.15s: past 2s */
    }
    while (servo_screen_rx_take(&c)) {
        CHECK(c.kind != SERVO_CMD_ARM);
    }
}

TEST_CASE(leaving_takes_back_an_arm_this_screen_gave_and_no_other)
{
    servo_cmd_t c;
    rx_pass_feed_t f;

    fresh();
    analyser_pass_leave();                     /* nothing given: nothing sent */
    CHECK(!servo_screen_rx_take(&c));
    hold_for(2.1f);
    CHECK(servo_screen_rx_take(&c));
    f = live_feed(true);                       /* the bench armed */
    rxp_ui_feed(&f);
    analyser_pass_tick(0.1f);
    analyser_pass_leave();
    CHECK(servo_screen_rx_take(&c));
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_DISARM);
    analyser_pass_leave();
    CHECK(!servo_screen_rx_take(&c));          /* once */
    /* Armed by another screen, then RECEIVER shown and left: left alone. */
    rxp_ui_feed(&f);
    analyser_pass_tick(0.1f);
    analyser_pass_leave();
    CHECK(!servo_screen_rx_take(&c));
    /* An ARM that was asked and not yet answered goes back on leaving. */
    f = live_feed(false);
    rxp_ui_feed(&f);
    hold_for(2.1f);
    CHECK(servo_screen_rx_take(&c));
    analyser_pass_leave();
    CHECK(servo_screen_rx_take(&c));
    /* A STOP that disarmed: nothing of ours is armed, leaving sends none. */
    f = live_feed(false);
    rxp_ui_feed(&f);
    hold_for(2.1f);
    (void)servo_screen_rx_take(&c);
    f = live_feed(true);
    rxp_ui_feed(&f);
    analyser_pass_tick(0.1f);
    f = live_feed(false);
    rxp_ui_feed(&f);
    analyser_pass_tick(0.1f);
    analyser_pass_leave();
    CHECK(!servo_screen_rx_take(&c));
}


TEST_CASE(a_touch_loss_after_the_hold_withdraws_an_arm_not_yet_collected)
{
    servo_cmd_t c;
    rx_pass_feed_t f;

    fresh();
    hold_for(2.1f);                            /* posted, not collected */
    analyser_pass_cancel();                    /* the touch stream broke */
    CHECK(servo_screen_rx_take(&c));           /* the ARM is gone: a DISARM */
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_DISARM);
    CHECK(!servo_screen_rx_take(&c));
    /* The wait is over too: a new hold arms. */
    hold_for(2.1f);
    CHECK(servo_screen_rx_take(&c));
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_ARM);
    /* An ARM already collected is the arming service's: not withdrawn, and
     * answered with a DISARM, which leaving does not repeat. */
    analyser_pass_cancel();
    CHECK(servo_screen_rx_take(&c));
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_DISARM);
    analyser_pass_leave();
    CHECK(!servo_screen_rx_take(&c));
    /* A DISARM posted before the loss survives it. */
    f = live_feed(true);
    rxp_ui_feed(&f);
    {
        const touch_event_t d = at(TOUCH_EVENT_DOWN, arm_slot(), 1u);

        CHECK(analyser_pass_event(&d, 0u, 0u));
    }
    analyser_pass_cancel();
    CHECK(servo_screen_rx_take(&c));
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_DISARM);
}

TEST_CASE(off_while_armed_acts_on_the_press)
{
    rx_pass_feed_t f = live_feed(true);
    const touch_event_t d = at(TOUCH_EVENT_DOWN, analyser_pass_switch_rect(), 1u);

    fresh();
    rxp_ui_feed(&f);
    CHECK(analyser_pass_event(&d, 0u, 0u));
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 2u);
}

/** @brief The ink of @p r on the canvas. */
static long ink(gfx_rect_t r)
{
    long n = 0;

    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            n += fb[(size_t)y * W + (size_t)x] != ui_theme_color(UI_C_BG);
        }
    }
    return n;
}

/* The right slot, where ARM stood, is the switch's: a hold there arms
 * nothing, and what stops an ARMED bench from the middle slot is there. */
TEST_CASE(the_right_slot_neither_arms_nor_disarms)
{
    const gfx_rect_t old = ui_footer_rect(UI_FOOTER_SETTINGS);
    rx_pass_feed_t f = live_feed(false);
    servo_cmd_t c;

    fresh();
    f.want_on = false;
    rxp_ui_feed(&f);
    const touch_event_t d = at(TOUCH_EVENT_DOWN, old, 1u);
    (void)analyser_pass_event(&d, 0u, 0u);
    for (int i = 0; i < 30; ++i) {
        analyser_pass_tick(0.1f);
    }
    while (servo_screen_rx_take(&c)) {
        CHECK(c.kind != SERVO_CMD_ARM);
    }
    f = live_feed(true);
    rxp_ui_feed(&f);
    CHECK(analyser_pass_safe_at(arm_slot().x + arm_slot().w / 2,
                                arm_slot().y + 4));
}

TEST_CASE(the_footer_draws_arm_disarm_and_the_state_under_the_name)
{
    rx_pass_feed_t f;
    const gfx_rect_t st = arm_slot();
    const gfx_rect_t nm = ui_footer_rect(UI_FOOTER_NAME);

    fresh();
    f = live_feed(false);
    rxp_ui_feed(&f);
    for (int l = 0; l < 2; ++l) {
        ui_text_set_language(l == 0 ? UI_LANG_EN : UI_LANG_DE);
        memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
        analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_SBUS);
        CHECK(ink(st) > 1000);
        CHECK(ink(nm) > 50);
    }
    ui_text_set_language(UI_LANG_EN);
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_SBUS);
    CHECK(fb[(size_t)(st.y + 3) * W + (size_t)(st.x + 40)]
          == ui_theme_color(UI_C_OK));
    f = live_feed(true);
    rxp_ui_feed(&f);
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_SBUS);
    CHECK(fb[(size_t)(st.y + 3) * W + (size_t)(st.x + 40)]
          == ui_theme_color(UI_C_DANGER_FILL));
    /* The switch off: no ARM, the state in the middle slot. */
    f = live_feed(false);
    f.enabled = false;
    f.want_on = false;
    f.state = (uint8_t)LINK_RXP_OFF;
    rxp_ui_feed(&f);
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_SBUS);
    CHECK(fb[(size_t)(st.y + 3) * W + (size_t)(st.x + 40)]
          == ui_theme_color(UI_C_BG));
}

int main(void)
{
    RUN(the_middle_slot_is_arm_only_while_the_pass_through_is_enabled);
    RUN(the_right_slot_neither_arms_nor_disarms);
    RUN(a_hold_of_2s_asks_an_arm_with_the_servo_profiles_range);
    RUN(a_tap_shorter_than_2s_arms_nothing);
    RUN(a_finger_that_leaves_ends_the_hold);
    RUN(the_hold_ends_when_the_bench_arms_or_the_pass_through_goes);
    RUN(a_stop_during_the_hold_ends_it_and_an_on_after_it_arms);
    RUN(disarm_acts_on_the_press);
    RUN(a_refused_arm_ends_its_wait_and_a_foreign_stamp_does_not);
    RUN(the_wait_for_the_bench_ends_at_3s);
    RUN(an_arm_that_lands_after_the_wait_is_taken_back_and_leaving_disarms);
    RUN(any_interleaving_of_ends_leaves_the_bench_safe_within_6500ms);
    RUN(a_collected_arm_refused_after_the_wait_retires_the_ownership);
    RUN(a_late_success_after_the_wait_is_still_taken_back);
    RUN(an_arm_of_another_owner_is_never_disarmed_by_the_receivers_watch);
    RUN(off_while_the_arm_settles_retires_it_and_a_later_motor_arm_is_left_alone);
    RUN(every_end_cancels_the_arms_posted_before_it_and_no_later_one);
    RUN(arm_waits_while_the_iomcus_map_is_not_the_panels_and_names_the_output);
    RUN(arm_is_grey_with_its_reason_while_the_hold_would_do_nothing);
    RUN(off_by_a_second_finger_ends_a_hold_that_has_posted_nothing);
    RUN(leaving_takes_back_an_arm_this_screen_gave_and_no_other);
    RUN(a_touch_loss_after_the_hold_withdraws_an_arm_not_yet_collected);
    RUN(off_while_armed_acts_on_the_press);
    RUN(the_footer_draws_arm_disarm_and_the_state_under_the_name);
    return test_summary("analyser_pass_arm");
}
