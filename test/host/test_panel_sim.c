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
 * - the_wheel_moves_a_settings_list_between_its_ends
 * - the_wheel_changes_no_value_and_presses_nothing_anywhere
 * - the_wheel_waits_for_a_touch_in_the_queue
 * - the_wheel_moves_the_pane_under_it_and_the_text_viewer
 * - the_wheel_moves_the_lists_of_logs
 * - the_wheel_moves_about
 * - the_wheel_turns_the_guide_a_page_at_a_time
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
#include "ui_setlist.h"

#include "../../shared/ui/files/files_screen_test.h"
#include "../../shared/ui/files/text_view_test.h"
#include "../../shared/ui/frame/ui_screen_test.h"
#include "../../shared/ui/setup/about_screen_test.h"
#include "../../shared/ui/setup/settings_screen_test.h"

/* Last: they name LOGS' state s. */
#include "../../shared/ui/logs/log_compare_int.h"
#include "../../shared/ui/logs/log_viewer_int.h"

/** @brief A check the rest of its case stands on. */
#define REQUIRE(cond)                                                         \
    do {                                                                      \
        if (!(cond)) {                                                        \
            T_FAIL("expected %s", #cond);                                     \
            return;                                                           \
        }                                                                     \
    } while (0)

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

/** @brief A tap at a point of the panel. */
static void tap(int x, int y)
{
    sim_touch(TOUCH_EVENT_DOWN, 0, x, y);
    run(32.0);
    sim_touch(TOUCH_EVENT_UP, 0, x, y);
    run(100.0);
}

/** @brief A tap in the middle of a rect of the body. */
static void tap_body(gfx_rect_t r)
{
    tap(r.x + r.w / 2, UI_BAND_H + r.y + r.h / 2);
}

/** @brief The step that reaches either end of every list but ABOUT's, px. */
#define FAR 90000.0

TEST_CASE(the_wheel_moves_a_settings_list_between_its_ends)
{
    CHECK_EQ(sim_go("supply"), 1);
    run(100.0);
    CHECK_EQ(sim_wheel(500, 300, 100.0), 0);   /* no list yet */
    tap_body(ui_footer_rect(UI_FOOTER_SETTINGS));
    const ui_setlist_t *sl = supply_settings_list();
    REQUIRE(sl->open);
    const uint32_t top = picture();
    CHECK_EQ(sim_wheel(500, 300, 100.0), 1);
    CHECK_EQ(sl->scroll, 100);
    run(FRAME_MS);
    CHECK(picture() != top);
    /* Parts of a pixel add up; a turn the other way starts afresh. */
    for (int i = 0; i < 4; ++i) {
        CHECK_EQ(sim_wheel(500, 300, 0.25), 1);
    }
    CHECK_EQ(sl->scroll, 101);
    CHECK_EQ(sim_wheel(500, 300, 0.75), 1);
    CHECK_EQ(sim_wheel(500, 300, -0.75), 1);
    CHECK_EQ(sl->scroll, 101);
    CHECK_EQ(sim_wheel(500, 300, FAR), 1);
    CHECK_EQ(sl->scroll, sl->scroll_max);
    CHECK_EQ(sim_wheel(500, 300, 100.0), 1);   /* still the list's */
    CHECK_EQ(sl->scroll, sl->scroll_max);
    CHECK_EQ(sim_wheel(500, 300, (double)NAN), 1);
    CHECK_EQ(sl->scroll, sl->scroll_max);
    CHECK_EQ(sim_wheel(500, 300, -1.0e300), 1);
    CHECK_EQ(sl->scroll, 0);
    CHECK_EQ(sim_wheel(500, 300, 1.0e300), 1);
    CHECK_EQ(sl->scroll, sl->scroll_max);
    CHECK_EQ(sim_wheel(500, 300, -FAR), 1);
    run(FRAME_MS);
    CHECK_EQ(picture(), top);
    /* The band is not the list, and a level over it holds it still. */
    CHECK_EQ(sim_wheel(500, UI_BAND_H - 1, 100.0), 0);
    int row = 0;
    while (row < ui_setlist_count(sl) && !sl->kp.open) {
        const gfx_rect_t r =
            ui_setlist_row_part(sl, row++, UI_SL_PART_VALUE);
        if (r.y + r.h < 430) {
            tap_body(r);
        }
    }
    REQUIRE(sl->kp.open);
    CHECK_EQ(sim_wheel(500, 300, 100.0), 0);
    CHECK_EQ(sl->scroll, 0);
    CHECK_EQ(sim_go("menu"), 1);
    run(100.0);
}

/* Every screen, a wheel at 60 points of it, both ways: a slider, the horn,
 * a key or a row under the pointer stays as it is. */
TEST_CASE(the_wheel_changes_no_value_and_presses_nothing_anywhere)
{
    for (int i = 0; i < sim_routes(); ++i) {
        CHECK_EQ(sim_go(sim_route(i)), 1);
        run(300.0);
        const float volts = supply_screen_set_v();
        const float amps = supply_screen_set_i();
        const uint32_t state = sim_state();
        const uint32_t real = sim_real();
        const int changes = settings_changes();
        for (int y = 30; y < 600; y += 60) {
            for (int x = 85; x < 1024; x += 170) {
                (void)sim_wheel(x, y, 120.0);
                (void)sim_wheel(x, y, -60.0);
                g_now += FRAME_MS;
                sim_frame(g_now);
            }
        }
        CHECK_STR_EQ(sim_where(), sim_route(i));
        CHECK(supply_screen_set_v() == volts);
        CHECK(supply_screen_set_i() == amps);
        CHECK_EQ(sim_state(), state);
        CHECK_EQ(sim_real(), real);
        CHECK_EQ(settings_changes(), changes);
    }
}

TEST_CASE(the_wheel_waits_for_a_touch_in_the_queue)
{
    CHECK_EQ(sim_go("setup/sd-card"), 1);
    run(100.0);
    int max = 0;
    CHECK_EQ(settings_screen_scroll(&max), 0);
    REQUIRE(max > 0);
    sim_touch(TOUCH_EVENT_DOWN, 0, 300, 600 - 1);
    CHECK_EQ(sim_wheel(300, 250, 20.0), 1);
    CHECK_EQ(settings_screen_scroll(NULL), 0);
    sim_touch(TOUCH_EVENT_UP, 0, 300, 600 - 1);
    run(FRAME_MS);
    CHECK_EQ(sim_wheel(300, 250, FAR), 1);
    CHECK_EQ(settings_screen_scroll(NULL), max);
}

TEST_CASE(the_wheel_moves_the_pane_under_it_and_the_text_viewer)
{
    CHECK_EQ(sim_go("logs/files"), 1);
    run(300.0);
    REQUIRE(files_screen_view() == FILES_VIEW_PANES);
    REQUIRE(files_screen_pane(0)->held == 5);
    CHECK_EQ(sim_wheel(250, 300, 47.0), 1);
    CHECK_EQ(files_screen_scroll(0), 0);
    CHECK_EQ(sim_wheel(250, 300, 1.0), 1);
    CHECK_EQ(files_screen_scroll(0), 1);
    CHECK_EQ(sim_wheel(250, 300, FAR), 1);
    CHECK_EQ(files_screen_scroll(0), 1);
    CHECK_EQ(files_screen_scroll(1), 0);
    CHECK_EQ(sim_wheel(800, 300, 100.0), 0);   /* an empty folder */
    CHECK_EQ(sim_wheel(250, 300, -FAR), 1);
    CHECK_EQ(files_screen_scroll(0), 0);
    /* A text of 100 lines in the viewer. */
    CHECK_EQ(files_screen_open_text("", "NOTES.TXT", 0u, 200u, false),
             FM_OK);
    run(300.0);
    REQUIRE(files_screen_view() == FILES_VIEW_TEXT);
    size_t cap = 0u;
    text_view_begin("", "NOTES.TXT", 200u);
    uint8_t *text = text_view_load_area(&cap);
    REQUIRE(text != NULL && cap >= 200u);
    for (int i = 0; i < 200; ++i) {
        text[i] = (i % 2 == 0) ? 'a' : '\n';
    }
    text_view_loaded(FM_OK, 200u);
    CHECK_EQ(text_view_top(NULL), 0u);
    CHECK_EQ(sim_wheel(250, 300, 72.0), 1);
    CHECK_EQ(text_view_top(NULL), 3u);
    CHECK_EQ(sim_wheel(250, 300, FAR), 1);
    CHECK(text_view_at_end());
    CHECK_EQ(sim_wheel(250, 300, -FAR), 1);
    CHECK(text_view_at_start());
}

TEST_CASE(the_wheel_moves_the_lists_of_logs)
{
    CHECK_EQ(sim_go("logs"), 1);
    run(300.0);
    CHECK_EQ(lv_s.view, VIEW_BROWSE);
    CHECK_EQ(sim_wheel(300, 300, 100.0), 0);   /* one file */
    /* More files than the example's card holds. */
    const int files = lv_s.n_files;
    const int sel = lv_s.sel;
    lv_s.n_files = 12;
    CHECK_EQ(sim_wheel(300, 300, 100.0), 1);
    CHECK_EQ(lv_s.scroll, 2);
    CHECK_EQ(sim_wheel(300, 300, FAR), 1);
    CHECK_EQ(lv_s.scroll, 12 - BR_ROWS);
    CHECK_EQ(lv_s.sel, sel);
    lv_s.doomed[0] = 'A';                      /* DELETE's question */
    CHECK_EQ(sim_wheel(300, 300, -FAR), 0);
    lv_s.doomed[0] = '\0';
    CHECK_EQ(sim_wheel(300, 300, -FAR), 1);
    CHECK_EQ(lv_s.scroll, 0);
    lv_s.n_files = files;
    /* The comparison's choice list, a popup, on its box alone. */
    lv_s.view = VIEW_PLOT;
    lc.panel = true;
    lc.picking = -1;
    lc.n_pick = 20;
    const gfx_rect_t box = lc_pick_box();
    const int x = box.x + box.w / 2;
    const int y = UI_BAND_H + box.y + box.h / 2;
    CHECK_EQ(sim_wheel(x, y, 120.0), 0);
    lc.picking = 1;
    CHECK_EQ(sim_wheel(x, y, 120.0), 1);
    CHECK_EQ(lc.pick_scroll, 2);
    CHECK_EQ(sim_wheel(x, y, FAR), 1);
    CHECK_EQ(lc.pick_scroll, 20 - LC_PICK_ROWS);
    CHECK_EQ(sim_wheel(box.x - 8, y, 120.0), 0);
    lc.panel = false;
    lc.picking = -1;
    lc.n_pick = 0;
    lc.pick_scroll = 0;
    CHECK_EQ(sim_wheel(x, y, 120.0), 0);       /* the plot has no list */
    /* The import's columns. */
    lv_s.view = VIEW_IMPORT;
    CHECK_EQ(sim_wheel(x, y, 120.0), 0);
    const bool had = lv_s.have_analysis;
    const int columns = lv_s.an.n_columns;
    lv_s.have_analysis = true;
    lv_s.an.n_columns = 10;
    CHECK_EQ(sim_wheel(x, y, FAR), 1);
    CHECK_EQ(lv_s.col_scroll, 10 - IM_ROWS);
    lv_s.have_analysis = had;
    lv_s.an.n_columns = columns;
    lv_s.col_scroll = 0;
    lv_s.view = VIEW_BROWSE;
}

TEST_CASE(the_wheel_moves_about)
{
    CHECK_EQ(sim_go("setup/about"), 1);
    run(100.0);
    const int top = about_screen_top();
    CHECK_EQ(top, 0);
    CHECK_EQ(sim_wheel(300, 300, 100.0), 1);
    CHECK_EQ(about_screen_top(), 4);
    /* The licence texts are longer than one step reaches. */
    for (int i = 0; i < 50; ++i) {
        CHECK_EQ(sim_wheel(300, 300, FAR), 1);
    }
    CHECK(about_screen_at_end());
    for (int i = 0; i < 50; ++i) {
        CHECK_EQ(sim_wheel(300, 300, -FAR), 1);
    }
    CHECK_EQ(about_screen_top(), 0);
}

/* A page for a notch, one in 300ms, and never past either end. */
TEST_CASE(the_wheel_turns_the_guide_a_page_at_a_time)
{
    CHECK_EQ(sim_go("supply"), 1);
    run(500.0);
    const gfx_rect_t chip = ui_band_guide_rect();
    tap(chip.x + chip.w / 2, chip.y + chip.h / 2);
    REQUIRE(ui_router_guide_open());
    CHECK_EQ(ui_router_guide_page(), 0);
    CHECK_EQ(sim_wheel(700, 300, 120.0), 1);
    CHECK_EQ(ui_router_guide_page(), 1);
    CHECK_EQ(sim_wheel(700, 300, 120.0), 1);
    CHECK_EQ(ui_router_guide_page(), 1);
    run(400.0);
    CHECK_EQ(sim_wheel(700, 300, -20.0), 1);
    CHECK_EQ(ui_router_guide_page(), 1);
    CHECK_EQ(sim_wheel(100, 300, -40.0), 1);
    CHECK_EQ(ui_router_guide_page(), 0);
    run(400.0);
    CHECK_EQ(sim_wheel(700, 300, -120.0), 1);
    CHECK_EQ(ui_router_guide_page(), 0);
    for (int i = 0; i < 20; ++i) {
        run(400.0);
        CHECK_EQ(sim_wheel(700, 300, 120.0), 1);
    }
    CHECK(ui_router_guide_open());
    CHECK(ui_router_guide_page() >= 1);
    CHECK_EQ(sim_state(), 0u);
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
    RUN(the_wheel_moves_a_settings_list_between_its_ends);
    RUN(the_wheel_changes_no_value_and_presses_nothing_anywhere);
    RUN(the_wheel_waits_for_a_touch_in_the_queue);
    RUN(the_wheel_moves_the_pane_under_it_and_the_text_viewer);
    RUN(the_wheel_moves_the_lists_of_logs);
    RUN(the_wheel_moves_about);
    RUN(the_wheel_turns_the_guide_a_page_at_a_time);
    return test_summary("panel_sim");
}
