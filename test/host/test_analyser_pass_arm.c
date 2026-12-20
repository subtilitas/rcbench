/*
 * ARM and DISARM of the receiver pass-through on the RECEIVER screen
 * (analyser_pass.c): the right footer slot while the pass-through is
 * enabled, the 2s hold through the arming service (servo_screen_rx_post()),
 * DISARM on the press, the answer waited for, and what leaving does.
 *
 * Cases:
 * - the_right_slot_is_arm_only_while_the_pass_through_is_enabled
 * - a_hold_of_2s_asks_an_arm_with_the_servo_profiles_range
 * - a_tap_shorter_than_2s_arms_nothing
 * - a_finger_that_leaves_ends_the_hold
 * - the_hold_ends_when_the_bench_arms_or_the_pass_through_goes
 * - disarm_acts_on_the_press
 * - a_refused_arm_ends_its_wait_and_a_foreign_stamp_does_not
 * - the_wait_for_the_bench_ends_at_3s
 * - an_arm_that_lands_after_the_wait_is_taken_back_and_leaving_disarms
 * - leaving_after_any_answer_delay_leaves_the_bench_disarmed
 * - leaving_takes_back_an_arm_this_screen_gave_and_no_other
 * - a_touch_loss_after_the_hold_withdraws_an_arm_not_yet_collected
 * - off_while_armed_acts_on_the_press
 * - the_footer_draws_arm_disarm_and_the_state_under_the_name
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "analyser_pass.h"
#include "analyser_screen.h"
#include "rx_pass_map.h"
#include "servo_screen.h"
#include "settings.h"
#include "ui_footer.h"
#include "ui_text.h"
#include "ui_theme.h"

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
    if (fb == NULL) {
        fb = calloc((size_t)W * H, sizeof(gfx_color_t));
        REQUIRE_ALLOC(fb);
    }
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    gfx_canvas_init(&cv, fb, W, H, W);
    ui_theme_set(UI_THEME_DARK);
    ui_text_set_language(UI_LANG_EN);
    rxp_ui_feed(&f);
    analyser_pass_leave();
    drain();
    analyser_pass_cancel();
}

static touch_event_t at(touch_event_type_t t, gfx_rect_t r, uint8_t id)
{
    touch_event_t e = { t, { id, (int16_t)(r.x + r.w / 2), (int16_t)(r.y + r.h / 2), 40 }, 0u };

    return e;
}

static gfx_rect_t arm_slot(void)
{
    return ui_footer_rect(UI_FOOTER_SETTINGS);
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

TEST_CASE(the_right_slot_is_arm_only_while_the_pass_through_is_enabled)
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
    (void)servo_screen_rx_take(&c);
    analyser_pass_leave();
    CHECK(servo_screen_rx_take(&c));
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_DISARM);
}

/*
 * Whatever the bench's answer delay (the arming service busy 0 to 6000ms
 * with the ARM) and wherever the screen is left, the commands this screen
 * posts leave the bench disarmed: the bench runs them in order, an ARM
 * landing at its delay, a DISARM at its turn.
 */
typedef struct {
    float    done[8];     /* when each posted command finishes */
    bool     arm[8];      /* whether it is an ARM */
    bool     refused[8];
    unsigned n;
    float    free_at;     /* when the bench is free for the next command */
} bench_t;

static bool bench_armed_at(const bench_t *b, float t)
{
    bool armed = false;

    for (unsigned i = 0u; i < b->n; ++i) {
        if (b->done[i] <= t) {
            armed = b->arm[i] ? !b->refused[i] : false;
        }
    }
    return armed;
}

static void bench_take(bench_t *b, float now, float delay, bool refuse)
{
    servo_cmd_t c;

    while (servo_screen_rx_take(&c) && b->n < 8u) {
        const float start = now > b->free_at ? now : b->free_at;

        b->arm[b->n] = c.kind == SERVO_CMD_ARM;
        b->refused[b->n] = b->arm[b->n] && refuse;
        b->done[b->n] = start + (b->arm[b->n] ? delay : 0.0f);
        b->free_at = b->done[b->n];
        ++b->n;
    }
}

TEST_CASE(leaving_after_any_answer_delay_leaves_the_bench_disarmed)
{
    for (int refuse = 0; refuse < 2; ++refuse) {
        for (int delay = 0; delay <= 6000; delay += 500) {
            for (int leave_at = 0; leave_at <= 8000; leave_at += 500) {
                bench_t b;
                float t = 0.0f;
                bool left = false;
                bool refused_said = false;
                rx_pass_feed_t f;

                memset(&b, 0, sizeof(b));
                fresh();
                hold_for(2.1f);
                bench_take(&b, 0.0f, (float)delay / 1000.0f, refuse != 0);
                for (; t < 9.0f; t += 0.1f) {
                    f = live_feed(bench_armed_at(&b, t));
                    rxp_ui_feed(&f);
                    if (refuse != 0 && !refused_said
                        && t >= (float)delay / 1000.0f) {
                        refused_said = true;
                        analyser_pass_arm_refused(b.n > 0u ? 1u : 0u);
                    }
                    if (!left) {
                        analyser_pass_tick(0.1f);
                        if (t * 1000.0f >= (float)leave_at) {
                            analyser_pass_leave();
                            left = true;
                        }
                    }
                    bench_take(&b, t, (float)delay / 1000.0f, refuse != 0);
                }
                if (!left) {
                    analyser_pass_leave();
                    bench_take(&b, t, (float)delay / 1000.0f, refuse != 0);
                }
                CHECK(!bench_armed_at(&b, 100.0f));
            }
        }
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
    CHECK(!servo_screen_rx_take(&c));
    /* The wait is over too: a new hold arms. */
    hold_for(2.1f);
    CHECK(servo_screen_rx_take(&c));
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_ARM);
    /* An ARM already collected is the arming service's: not withdrawn,
     * and still taken back on leaving. */
    analyser_pass_cancel();
    CHECK(!servo_screen_rx_take(&c));
    analyser_pass_leave();
    CHECK(servo_screen_rx_take(&c));
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_DISARM);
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
        analyser_pass_draw_footer(&cv);
        CHECK(ink(st) > 1000);
        CHECK(ink(nm) > 50);
    }
    ui_text_set_language(UI_LANG_EN);
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    analyser_pass_draw_footer(&cv);
    CHECK(fb[(size_t)(st.y + 3) * W + (size_t)(st.x + 40)]
          == ui_theme_color(UI_C_OK));
    f = live_feed(true);
    rxp_ui_feed(&f);
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    analyser_pass_draw_footer(&cv);
    CHECK(fb[(size_t)(st.y + 3) * W + (size_t)(st.x + 40)]
          == ui_theme_color(UI_C_DANGER));
    /* The switch off: no ARM, the state in the right slot as before. */
    f = live_feed(false);
    f.enabled = false;
    f.want_on = false;
    f.state = (uint8_t)LINK_RXP_OFF;
    rxp_ui_feed(&f);
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    analyser_pass_draw_footer(&cv);
    CHECK(fb[(size_t)(st.y + 3) * W + (size_t)(st.x + 40)]
          == ui_theme_color(UI_C_BG));
}

int main(void)
{
    RUN(the_right_slot_is_arm_only_while_the_pass_through_is_enabled);
    RUN(a_hold_of_2s_asks_an_arm_with_the_servo_profiles_range);
    RUN(a_tap_shorter_than_2s_arms_nothing);
    RUN(a_finger_that_leaves_ends_the_hold);
    RUN(the_hold_ends_when_the_bench_arms_or_the_pass_through_goes);
    RUN(disarm_acts_on_the_press);
    RUN(a_refused_arm_ends_its_wait_and_a_foreign_stamp_does_not);
    RUN(the_wait_for_the_bench_ends_at_3s);
    RUN(an_arm_that_lands_after_the_wait_is_taken_back_and_leaving_disarms);
    RUN(leaving_after_any_answer_delay_leaves_the_bench_disarmed);
    RUN(leaving_takes_back_an_arm_this_screen_gave_and_no_other);
    RUN(a_touch_loss_after_the_hold_withdraws_an_arm_not_yet_collected);
    RUN(off_while_armed_acts_on_the_press);
    RUN(the_footer_draws_arm_disarm_and_the_state_under_the_name);
    return test_summary("analyser_pass_arm");
}
