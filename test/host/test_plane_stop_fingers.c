/**
 * @file test_plane_stop_fingers.c
 * @brief PLANE's STOP RUN acts on the press, whatever other fingers hold:
 *        through the router, on the simulated plane
 *        (plane_batch_run_rig.h).
 *
 * The failures this is about: a STOP RUN that waits for the finger that
 * still rests on GO, on a dot or beside it, or for a release that never
 * came.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_batch_run_rig.h"

#include "ui_layout.h"

/* A finger on a point of the body, through the router. */
static void finger(int x, int y, touch_event_type_t t, uint8_t id)
{
    const touch_event_t e = { .type = t,
                              .point = { .id = id, .x = (int16_t)x,
                                         .y = (int16_t)(y + UI_BAND_H),
                                         .strength = 40 } };
    ui_router_event(&e);
}

/* A finger on a control. */
static void on(plane_ctl_id_t id, int arg, touch_event_type_t t, uint8_t n)
{
    const gfx_rect_t r = plane_screen_part(id, arg);
    CHECK(!gfx_rect_empty(r));
    finger(cx(r), cy(r), t, n);
}

/* A finger off the hold's place, whatever is there by now. */
static void lift(uint8_t id)
{
    const gfx_rect_t r = ui_footer_rect(UI_FOOTER_HOLD);
    finger(cx(r), cy(r), TOUCH_EVENT_UP, id);
}

/* What is driven ended with the press, before a frame. */
static void stopped(const char *how)
{
    if (servo_screen_limit_running() || pb.chain) {
        T_FAIL("%s: it runs on", how);
    }
    CHECK(bp_run_out());
    bp_all_off(how);
}

/* CENTER's row (@p center) or a run, started by finger 1, which stays on
 * its button when @p rests. */
static void runs(bool center, bool rests)
{
    bp_up();
    bp_open();
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    if (!center) {
        bp_center();
    }
    CHECK(bp_ready());
    on(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN, 1u);
    bp_ms(2060u);
    CHECK(pb_driven());
    if (!rests) {
        lift(1u);
    }
    for (int i = 0; i < 500 && !servo_screen_limit_running(); ++i) {
        bp_ms(20u);
    }
    CHECK(servo_screen_limit_running());
}

TEST_CASE(stop_run_acts_under_the_finger_that_rests_on_go)
{
    for (int center = 0; center < 2; ++center) {
        runs(center != 0, true);
        on(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN, 2u);
        stopped("GO's own finger rests");
        lift(2u);
        lift(1u);
        bp_all_off("both lifted");
        bp_down();
    }
}

TEST_CASE(stop_run_acts_while_other_fingers_hold_the_page)
{
    for (int fingers = 1; fingers <= 3; ++fingers) {
        runs(false, false);
        on(PLANE_C_DOT, PLANE_K_AILERON_R1, TOUCH_EVENT_DOWN, 2u);
        for (int i = 1; i < fingers; ++i) {
            finger(300 + 40 * i, 300, TOUCH_EVENT_DOWN, (uint8_t)(2 + i));
        }
        on(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN, 6u);
        stopped("others rest on the page");
        bp_down();
    }
}

/* The release of an earlier press never came: neither the same contact's
 * next press nor another's waits for it. */
TEST_CASE(stop_run_acts_after_a_release_that_never_came)
{
    for (uint8_t id = 1u; id <= 3u; ++id) {
        runs(false, false);
        on(PLANE_C_DOT, PLANE_K_AILERON_R1, TOUCH_EVENT_DOWN, 1u);
        bp_ms(500u);
        on(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN, id);
        stopped("an UP is missing");
        bp_down();
    }
}

/* The page takes a press again after an UP that went missing. */
TEST_CASE(a_missing_release_does_not_deafen_the_page)
{
    bp_up();
    bp_open();
    on(PLANE_C_RUN, PLANE_RUN_TEST, TOUCH_EVENT_DOWN, 1u);
    on(PLANE_C_RUN, PLANE_RUN_LIMIT_RUN, TOUCH_EVENT_DOWN, 1u);
    on(PLANE_C_RUN, PLANE_RUN_LIMIT_RUN, TOUCH_EVENT_UP, 1u);
    CHECK_EQ(pb.run, PLANE_RUN_LIMIT_RUN);
    bp_down();
}

/* The press that stopped does nothing more: held on or lifted, no new hold
 * begins from it. */
TEST_CASE(the_press_that_stopped_starts_nothing)
{
    runs(true, false);
    on(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN, 1u);
    stopped("the press");
    bp_ms(5000u);
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
    CHECK(!pb.hold.down);
    lift(1u);
    bp_all_off("lifted");
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
    bp_down();
}

int main(void)
{
    RUN(stop_run_acts_under_the_finger_that_rests_on_go);
    RUN(stop_run_acts_while_other_fingers_hold_the_page);
    RUN(stop_run_acts_after_a_release_that_never_came);
    RUN(a_missing_release_does_not_deafen_the_page);
    RUN(the_press_that_stopped_starts_nothing);
    return test_summary("plane_stop_fingers");
}
