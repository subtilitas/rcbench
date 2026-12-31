/**
 * @file
 * @brief The panel in the browser (web/panel-sim/) on the host: the example
 *        bench as the page runs it, driven by the functions the page calls,
 *        a frame every 16ms of a clock of the test's own.
 *
 * What the page may not get wrong beside the panel: STOP acts on the press,
 * voltage and ARM need their 2s hold, an error switches every output off,
 * the band says SIM without a watermark, and an address opens its own screen.
 *
 * Cases, in the order they run on one bench:
 * - the_first_frame_is_marked_simulated
 * - the_language_changes_the_splash
 * - every_address_opens_its_own_screen_from_every_other
 * - setup_is_left_without_a_question_and_saves
 * - arm_takes_its_hold_and_stop_acts_at_the_press
 * - an_arm_is_refused_until_the_stop_is_reset
 * - stop_acts_behind_a_full_queue
 * - two_presses_of_one_frame_leave_no_mark_behind
 * - an_event_that_is_none_changes_nothing
 * - a_trip_disarms_the_bench
 * - setup_switches_the_supply_and_cuts_its_output
 * - the_band_says_sim_and_no_watermark_is_drawn
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdint.h>
#include <string.h>

#include "greatest.h"

#include "settings.h"
#include "sim_bench.h"
#include "sim_main.h"
#include "sim_supply.h"
#include "supply_screen.h"
#include "touch_types.h"
#include "ui_band.h"
#include "ui_footer.h"
#include "ui_layout.h"
#include "ui_screen.h"

/** @brief A frame, ms. */
#define FRAME_MS 16.0
/** @brief A hold that is enough: 2s and a few frames. */
#define HOLD_MS 2200.0

/** @brief The page's clock. */
static double g_now = 1000.0;

/** @brief Frames for @p ms, the last one drawn. */
static void run(double ms)
{
    for (double t = 0.0; t < ms; t += FRAME_MS) {
        g_now += FRAME_MS;
        sim_frame(g_now);
    }
    sim_paint();
}

/** @brief The bench: whether the bits @p bit of sim_state() are on. */
static bool is(uint32_t bit)
{
    return (sim_state() & bit) == bit;
}

/** @brief An event at the center of STOP by contact @p id. */
static void stop_event(int type, int id)
{
    const gfx_rect_t r = ui_band_stop_area();
    sim_touch(type, id, r.x + r.w / 2, r.y + r.h / 2);
}

/** @brief An event at the center of the footer's hold by contact 0. */
static void hold_event(int type)
{
    const gfx_rect_t r = ui_footer_rect(UI_FOOTER_HOLD);
    sim_touch(type, 0, r.x + r.w / 2, UI_BAND_H + r.y + r.h / 2);
}

/** @brief The footer's hold, kept for @p ms. */
static void hold(double ms)
{
    hold_event(TOUCH_EVENT_DOWN);
    run(ms);
    hold_event(TOUCH_EVENT_UP);
    run(500.0);
}

/** @brief STOP kept for 2s: the reset. */
static void reset_stop(void)
{
    stop_event(TOUCH_EVENT_DOWN, 0);
    run(HOLD_MS);
    stop_event(TOUCH_EVENT_UP, 0);
    run(500.0);
}

/** @brief SERVO > LIVE armed by its hold, the supply on with it. */
static void arm_live(void)
{
    CHECK_EQ(sim_go("servo/live"), 1);
    run(100.0);
    hold(HOLD_MS);
    run(1500.0);
    CHECK(is(SIM_STATE_ARMED | SIM_STATE_SUPPLY));
}

/** @brief The frame's pixels as one number (FNV-1a, 32 bits). */
static uint32_t picture(void)
{
    const uint8_t *p = sim_rgba();
    uint32_t h = 2166136261u;
    for (size_t i = 0u; i < 1024u * 600u * 4u; ++i) {
        h = (h ^ p[i]) * 16777619u;
    }
    return h;
}

/* A page opened on an address draws its first frame before a sample of the
 * model is due. */
TEST_CASE(the_first_frame_is_marked_simulated)
{
    run(FRAME_MS);
    CHECK(ui_router_status()->simulated);
    CHECK(settings_get_bool(SET_DEMO_MODE));
}

/* A pick while the splash shows changes its lines too. */
TEST_CASE(the_language_changes_the_splash)
{
    CHECK_EQ(ui_router_current(), SCREEN_SPLASH);
    run(300.0);
    sim_set_lang(1);
    CHECK_EQ(sim_lang(), 1);
    run(FRAME_MS);
    CHECK_STR_EQ(sim_where(), "");
    CHECK_EQ(sim_go("servo"), 0);       /* not before the splash is through */
    sim_set_lang(0);
    run(6000.0);
    CHECK_STR_EQ(sim_where(), "menu");
}

/* Each address from each other one: the screen it names, and no other name
 * for it.  A name that is not in the list opens nothing. */
TEST_CASE(every_address_opens_its_own_screen_from_every_other)
{
    const int n = sim_routes();
    CHECK(n > 20);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            CHECK_EQ(sim_go(sim_route(j)), 1);
            CHECK_STR_EQ(sim_where(), sim_route(j));
            CHECK_EQ(sim_go(sim_route(i)), 1);
            CHECK_STR_EQ(sim_where(), sim_route(i));
        }
        CHECK(sim_route(i)[0] != '\0');
        CHECK(sim_route_label(i)[0] != '\0');
        run(FRAME_MS);
    }
    CHECK_EQ(sim_go("servo/live"), 1);
    CHECK_EQ(sim_go(""), 0);
    CHECK_EQ(sim_go("servo/"), 0);
    CHECK_EQ(sim_go("servo/live?mode=panel"), 0);
    CHECK_EQ(sim_go("SERVO"), 0);
    CHECK_EQ(sim_start("%2e%2e"), 0);
    CHECK_STR_EQ(sim_where(), "servo/live");
    CHECK_STR_EQ(sim_route(-1), "");
    CHECK_STR_EQ(sim_route(n), "");
    CHECK_STR_EQ(sim_route_label(-1), "");
    CHECK_STR_EQ(sim_route_label(n), "");
}

/* The page's own set-up is no edit; an edit is saved for the visit. */
TEST_CASE(setup_is_left_without_a_question_and_saves)
{
    CHECK(!settings_dirty());
    settings_set(SET_BRIGHTNESS, 80.0f);
    CHECK(settings_dirty());
    settings_request_save();
    run(100.0);
    CHECK(!settings_dirty());
    settings_set(SET_BRIGHTNESS, 100.0f);
    settings_request_save();
    run(100.0);
}

/* A hold let go at 1.9s switches nothing on.  A full one arms, and the
 * press on STOP alone, its release not come, ends it within a pass. */
TEST_CASE(arm_takes_its_hold_and_stop_acts_at_the_press)
{
    CHECK_EQ(sim_go("servo/live"), 1);
    run(100.0);
    hold(1900.0);
    CHECK_EQ(sim_state(), 0u);
    arm_live();
    stop_event(TOUCH_EVENT_DOWN, 0);
    CHECK(is(SIM_STATE_STOP));          /* at the press, before a frame */
    run(FRAME_MS);
    CHECK_EQ(sim_state(), SIM_STATE_STOP);
    stop_event(TOUCH_EVENT_UP, 0);
    run(100.0);
}

TEST_CASE(an_arm_is_refused_until_the_stop_is_reset)
{
    hold(HOLD_MS);
    CHECK_EQ(sim_state(), SIM_STATE_STOP);
    CHECK_EQ(sim_go("supply"), 1);
    run(100.0);
    hold(HOLD_MS);
    CHECK_EQ(sim_state(), SIM_STATE_STOP);
    reset_stop();
    CHECK_EQ(sim_state(), 0u);
    hold(HOLD_MS);
    CHECK_EQ(sim_state(), SIM_STATE_SUPPLY);
    CHECK(sim_supply_volts() > 0.0f);
    stop_event(TOUCH_EVENT_DOWN, 0);
    run(FRAME_MS);
    CHECK_EQ(sim_state(), SIM_STATE_STOP);
    CHECK(sim_supply_volts() <= 0.0f);
    stop_event(TOUCH_EVENT_UP, 0);
    reset_stop();
    CHECK_EQ(sim_state(), 0u);
}

/* A browser that delivers events and no frame: the queue holds 64 and the
 * press on STOP comes behind them. */
TEST_CASE(stop_acts_behind_a_full_queue)
{
    arm_live();
    sim_touch(TOUCH_EVENT_DOWN, 1, 300, 300);
    for (int i = 0; i < 500; ++i) {
        sim_touch(TOUCH_EVENT_MOVE, 1, 300 + i % 50, 300);
    }
    stop_event(TOUCH_EVENT_DOWN, 2);
    CHECK(is(SIM_STATE_STOP));
    run(FRAME_MS);
    CHECK_EQ(sim_state(), SIM_STATE_STOP);
    sim_touch(TOUCH_EVENT_UP, 1, 300, 300);
    stop_event(TOUCH_EVENT_UP, 2);
    /* And one whose own event is pushed out again. */
    reset_stop();
    CHECK_EQ(sim_state(), 0u);
    arm_live();
    stop_event(TOUCH_EVENT_DOWN, 2);
    for (int i = 0; i < 500; ++i) {
        sim_touch(TOUCH_EVENT_MOVE, 2, 900 + i % 50, 30);
    }
    run(FRAME_MS);
    CHECK_EQ(sim_state(), SIM_STATE_STOP);
    stop_event(TOUCH_EVENT_UP, 2);
    run(100.0);
    /* The router's own STOP counts after it. */
    sim_snap_t a, b;
    sim_bench_snap(&a);
    sim_bench_stop_request();
    run(FRAME_MS);
    sim_bench_snap(&b);
    CHECK_EQ(b.stops, a.stops + 1u);
    reset_stop();
}

/* The router latches the presses of a frame as one STOP; the next STOP it
 * raises by itself is not taken for one that was applied. */
TEST_CASE(two_presses_of_one_frame_leave_no_mark_behind)
{
    stop_event(TOUCH_EVENT_DOWN, 0);
    stop_event(TOUCH_EVENT_UP, 0);
    stop_event(TOUCH_EVENT_DOWN, 1);
    stop_event(TOUCH_EVENT_UP, 1);
    run(100.0);
    sim_snap_t a, b;
    sim_bench_snap(&a);
    sim_bench_stop_request();
    run(FRAME_MS);
    sim_bench_snap(&b);
    CHECK_EQ(b.stops, a.stops + 1u);
    reset_stop();
    CHECK_EQ(sim_state(), 0u);
}

TEST_CASE(an_event_that_is_none_changes_nothing)
{
    const gfx_rect_t r = ui_band_stop_area();
    sim_touch(-1, 0, r.x + 5, r.y + 5);
    sim_touch(3, 0, r.x + 5, r.y + 5);
    sim_touch(TOUCH_EVENT_DOWN, -1, r.x + 5, r.y + 5);
    sim_touch(TOUCH_EVENT_DOWN, TOUCH_MAX_POINTS, r.x + 5, r.y + 5);
    CHECK_EQ(sim_state(), 0u);
    sim_touch(TOUCH_EVENT_DOWN, 0, INT32_MIN, INT32_MAX);
    sim_touch(TOUCH_EVENT_UP, 0, INT32_MAX, INT32_MIN);
    run(100.0);
    CHECK_EQ(sim_state(), 0u);
}

/* The example servo draws 0.12A: a trip at 0.10A is an error, and an error
 * switches every output off, the ARMED servo with it. */
TEST_CASE(a_trip_disarms_the_bench)
{
    settings_set(SET_SUPPLY_TRIP_I, 0.10f);
    settings_set(SET_SUPPLY_TRIP_MS, 400.0f);
    supply_screen_limits_changed();
    CHECK_EQ(sim_go("servo/live"), 1);
    run(100.0);
    sim_snap_t a, b;
    sim_bench_snap(&a);
    hold(HOLD_MS);
    run(1500.0);
    sim_bench_snap(&b);
    CHECK_EQ(b.errors, a.errors + 1u);
    CHECK_EQ(sim_state(), 0u);
    settings_set(SET_SUPPLY_TRIP_I, 0.0f);
    supply_screen_limits_changed();
    arm_live();                         /* the next hold arms again */
    CHECK_EQ(sim_go("supply"), 1);
    run(500.0);
}

/* The PD mini off in SETUP: its output goes off, and SUPPLY names the
 * panel's model again. */
TEST_CASE(setup_switches_the_supply_and_cuts_its_output)
{
    CHECK_EQ(sim_go("supply"), 1);
    run(100.0);
    if (!is(SIM_STATE_SUPPLY)) {
        hold(HOLD_MS);
    }
    CHECK(is(SIM_STATE_SUPPLY));
    CHECK(sim_supply_real());
    CHECK_FEQ(supply_screen_caps().v_min, 1.0f);
    CHECK(supply_screen_caps().v_max < 14.95f);
    settings_set(SET_PDMINI_EN, 0.0f);
    run(100.0);
    CHECK_EQ(sim_state(), 0u);
    CHECK(!sim_supply_real());
    CHECK_FEQ(supply_screen_caps().v_max, 21.0f);
    settings_set(SET_PDMINI_EN, 1.0f);
    run(100.0);
    CHECK(sim_supply_real());
    hold(HOLD_MS);
    CHECK_EQ(sim_state(), SIM_STATE_SUPPLY);
    settings_set(SET_PDMINI_BAUD, 0.0f);    /* edited under a live output */
    run(100.0);
    CHECK_EQ(sim_state(), 0u);
}

/* The page starts with Demo mode on: the band says SIM and no watermark lies
 * over the screen.  SETUP's switch is the panel's own: off, the mark is
 * drawn. */
TEST_CASE(the_band_says_sim_and_no_watermark_is_drawn)
{
    CHECK_EQ(sim_go("setup/about"), 1);
    run(500.0);
    CHECK(settings_get_bool(SET_DEMO_MODE));
    CHECK(ui_router_status()->simulated);
    CHECK_STR_EQ(ui_router_status()->mode, "SIM");
    const uint32_t clear = picture();
    settings_set(SET_DEMO_MODE, 0.0f);
    run(100.0);
    CHECK(picture() != clear);
    settings_set(SET_DEMO_MODE, 1.0f);
    run(100.0);
    CHECK_EQ(picture(), clear);
}

int main(void)
{
    sim_init(g_now, 0, 1);
    RUN(the_first_frame_is_marked_simulated);
    RUN(the_language_changes_the_splash);
    RUN(every_address_opens_its_own_screen_from_every_other);
    RUN(setup_is_left_without_a_question_and_saves);
    RUN(arm_takes_its_hold_and_stop_acts_at_the_press);
    RUN(an_arm_is_refused_until_the_stop_is_reset);
    RUN(stop_acts_behind_a_full_queue);
    RUN(two_presses_of_one_frame_leave_no_mark_behind);
    RUN(an_event_that_is_none_changes_nothing);
    RUN(a_trip_disarms_the_bench);
    RUN(setup_switches_the_supply_and_cuts_its_output);
    RUN(the_band_says_sim_and_no_watermark_is_drawn);
    return test_summary("panel_sim");
}
