/**
 * @file
 * @brief Each file that holds a part of the SERVO screens' state clears it
 *        at the screen's start (svs_reset()), and the ends of a run, a
 *        sweep and a hold clear theirs.
 *
 * The state is static in the file that owns it, so the start has to reach
 * every one of them.  Each case sets one file's state the way a finger or
 * the panel does where it can, sees it, and starts the screen again.
 *
 * Cases:
 * - a_start_clears_arm_its_hold_and_the_benchs_arm
 * - a_start_clears_what_the_panel_told
 * - a_start_clears_the_cards_press_and_the_steps
 * - a_start_clears_rudders_zero
 * - a_start_clears_the_runs_files_and_graph
 * - a_start_clears_tests_box_and_its_hold
 * - a_start_clears_limit_runs_modes_and_its_hold
 * - a_start_clears_rudder_autos_run_and_its_box
 * - a_start_clears_the_sweep_and_its_clock
 * - a_start_clears_the_dials_drag
 * - a_start_clears_expert_modes_hold
 * - a_start_clears_the_zero_taken_on_live
 * - a_start_draws_every_card_again
 * - a_stop_drops_every_start_hold
 * - a_leave_drops_every_start_hold
 * - a_lost_touch_drops_every_start_hold
 * - a_leave_forgets_a_paused_sweep
 * - a_finger_that_leaves_drops_its_hold
 * - a_finger_that_moves_on_its_hold_keeps_it
 * - a_touch_lost_on_arm_of_an_armed_bench_asks_safe
 * - a_bench_disarmed_under_the_finger_ends_arms_hold
 * - a_hold_of_arm_ends_as_a_run_takes_the_bench
 * - each_reason_against_the_ina3221_has_its_text
 * - a_tap_on_rudder_autos_grey_hold_says_why
 * - a_meter_that_dropped_out_ends_a_run_with_its_reason
 * - every_run_keeps_the_horn_from_the_dial_the_knob_and_the_settings
 * - a_run_is_active_until_its_last_line_is_out
 * - servo_keeps_the_surfaces_from_its_arm_to_safe
 * - an_armed_bench_keeps_disarm_under_a_run
 * - graph_takes_one_finger
 * - the_hv_warnings_hold_is_drawn_in_both_buffers
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "prog_choice.h"
#include "servo_screen.h"
#include "settings.h"
#include "settings_sensors.h"
#include "splash_screen.h"
#include "supply_screen.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"

/* Last: its layout macros have short names (W, H, PAD). */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"
#include "servo_screen_test.h"
#include "servo_state_test.h"

static gfx_color_t *g_fb;       /**< the panel's frame  */
static gfx_canvas_t g_cv;       /**< a canvas on it     */
static const ui_screen_t *scr;  /**< the function shown */

/** @brief The screens at their start with the settings' own values, @p fn
 *         shown.  @param fn the function */
static void start(servo_fn_t fn)
{
    if (g_fb == NULL) {
        g_fb = calloc((size_t)UI_PANEL_W * UI_PANEL_H, sizeof(gfx_color_t));
        REQUIRE_ALLOC(g_fb);
    }
    gfx_canvas_init(&g_cv, g_fb, UI_PANEL_W, UI_PANEL_H, UI_PANEL_W);
    settings_set_store(NULL);
    settings_init();
    ui_theme_set(UI_THEME_DARK);
    ui_text_set_language(UI_LANG_EN);
    supply_screen()->reset();
    supply_screen_settings_loaded();
    scr = servo_fn_screen(fn);
    scr->reset();
    servo_screen_show_fn(fn);
}

/** @brief The start of the screens again, @p fn shown before and after.
 *  @param fn the function */
static void again(servo_fn_t fn)
{
    scr->reset();
    servo_screen_show_fn(fn);
}

/** @brief A touch event of contact 1 in the middle of @p r.
 *  @param r the rectangle  @param type the event */
static void touch(gfx_rect_t r, touch_event_type_t type)
{
    const touch_event_t e = { .type = type,
                              .point = { .id = 1,
                                         .x = (int16_t)(r.x + r.w / 2),
                                         .y = (int16_t)(r.y + r.h / 2),
                                         .strength = 40 } };
    scr->event(&e);
}

/** @brief The bench's own outputs read and bound as servo PWM, the supply
 *         the panel's model: what the start holds ask of them. */
static void outputs_bound(void)
{
    servo_screen_set_link(true);
    servo_screen_set_drive(0u, SERVO_SCREEN_NO_PIN, false);
    servo_screen_set_pins(1u << 2, true);
    servo_screen_clock(5000u);
    supply_state_t st;
    memset(&st, 0, sizeof(st));
    st.online = true;
    st.ok = SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT;
    st.set_v = supply_screen_set_v();
    st.samples = 1u;
    st.taken_ms = 5000u;
    st.stamped = true;
    servo_screen_supply(&st);
    scr->tick(0.02f);
}

/** @brief The INA3221 the rail's meter, a window of 5.0V just taken: what
 *         LIMIT RUN's hold asks beside outputs_bound(). */
static void ina_meters(void)
{
    settings_set(SET_INA_FIT(0), 1.0f);
    servo_screen_source(SERVO_SOURCE_INA3221, 1u);
    const sense_link_win_t w = {
        .number = 1u, .current = true, .voltage = true,
        .mean_ma = 50, .max_ma = 50, .min_ma = 50,
        .mean_mv = 5000u, .min_mv = 5000u,
        .taken_ms = 5000u, .stamped = true,
    };
    servo_screen_window(&w, SERVO_SOURCE_INA3221, 1u);
}

TEST_CASE(a_start_clears_arm_its_hold_and_the_benchs_arm)
{
    start(SERVO_FN_LIVE);
    outputs_bound();
    touch(svs_arm_rect(), TOUCH_EVENT_DOWN);
    CHECK(svs_arm_down());
    again(SERVO_FN_LIVE);
    CHECK(!svs_arm_down());
    CHECK(!svs_arm_hold()->down);

    servo_screen_set_bench_armed(true);
    servo_screen_set_armed(true);
    CHECK(svs_armed() && value_live() && svs_bench_armed());
    again(SERVO_FN_LIVE);
    CHECK(!svs_armed() && !value_live() && !svs_bench_armed());
    CHECK(!bench_arming());
}

TEST_CASE(a_start_clears_what_the_panel_told)
{
    start(SERVO_FN_LIVE);
    servo_screen_set_imu_axis(2u, true);
    servo_screen_feedback(1600u, 0.0f, true);
    servo_screen_set_surfaces(false);
    outputs_bound();
    servo_screen_set_link(false);
    CHECK(svs_told()->have_feedback && svs_told()->pins_known);
    again(SERVO_FN_LIVE);
    CHECK_EQ(svs_told()->imu_axis, 0u);
    CHECK(!svs_told()->imu_neg && !svs_told()->have_feedback);
    CHECK(!svs_told()->pins_known);
    /* What stands until the panel says otherwise. */
    CHECK(svs_told()->link_up && svs_told()->surfaces);
    CHECK_EQ(svs_told()->drive_pin, SERVO_SCREEN_NO_PIN);
    CHECK_EQ(svs_told()->source, SERVO_SOURCE_MODEL);
}

TEST_CASE(a_start_clears_the_cards_press_and_the_steps)
{
    start(SERVO_FN_LIVE);
    touch(drive_tag_rect(), TOUCH_EVENT_DOWN);
    CHECK(ready_tag_pressed());
    again(SERVO_FN_LIVE);
    CHECK(!ready_pressed());

    start(SERVO_FN_TEST);
    outputs_bound();
    servo_screen_set_armed(false);
    (void)svs_seq_begin();
    CHECK(svs_seq_busy());
    again(SERVO_FN_TEST);
    CHECK(!svs_seq_busy());
}

TEST_CASE(a_start_clears_rudders_zero)
{
    start(SERVO_FN_RUDDER);
    rudder_zero_t z = { 0 };
    z.geo.zeroed = true;
    z.geo.zero_deg = 12.5f;
    rudder_zero_put(&z);
    CHECK(rudder_zeroed());
    again(SERVO_FN_RUDDER);
    CHECK(!rudder_zeroed());
    CHECK(!rudder_pressed());
}

TEST_CASE(a_start_clears_the_runs_files_and_graph)
{
    start(SERVO_FN_LIMRUN);
    for (int k = 0; k < 2; ++k) {
        /* An ended run with its file: GRAPH shows once the card drew it. */
        servo_state_lim()->state = SERVO_LIMRUN_DONE;
        servo_state_lim()->out_done = true;
        servo_state_lim()->rows_n = 3u;
        servo_state_file(PEEK_LIM)->number = 13;
        if (k == 0) {
            scr->render(&g_cv, 0);
            CHECK(svs_gk_rect(GRAPH_KEY_LIMIT).w > 0);
            servo_screen_test_logger_busy(true);
            again(SERVO_FN_LIMRUN);
            CHECK_EQ(svs_run_file(PEEK_LIM)->number, 0);
            CHECK(!svs_logger_busy());
        }
    }
    CHECK_EQ(svs_gk_rect(GRAPH_KEY_LIMIT).w, 0);
}

TEST_CASE(a_start_clears_tests_box_and_its_hold)
{
    start(SERVO_FN_TEST);
    outputs_bound();
    test_box_set(true);
    servo_state_test()->state = SERVO_TEST_DONE;
    again(SERVO_FN_TEST);
    CHECK(!test_box_open());
    CHECK_EQ(svs_test()->state, SERVO_TEST_IDLE);

    outputs_bound();
    CHECK(!test_box_open());
    touch(test_start_rect(), TOUCH_EVENT_DOWN);
    CHECK(test_hold_is_down());
    again(SERVO_FN_TEST);
    CHECK(!test_hold_is_down() && !test_hold_begun());
}

TEST_CASE(a_start_clears_limit_runs_modes_and_its_hold)
{
    start(SERVO_FN_LIMRUN);
    lim_modes_set(true, true);
    servo_state_lim()->state = SERVO_LIMRUN_DONE;
    again(SERVO_FN_LIMRUN);
    CHECK(!lim_mode_prog() && !lim_mode_pulses());
    CHECK_EQ(svs_lim()->state, SERVO_LIMRUN_IDLE);

    outputs_bound();
    ina_meters();
    touch(svs_arm_rect(), TOUCH_EVENT_DOWN);
    CHECK(lim_hold_is_down());
    again(SERVO_FN_LIMRUN);
    CHECK(!lim_hold_is_down() && !lim_hold_begun());
}

TEST_CASE(a_start_clears_rudder_autos_run_and_its_box)
{
    start(SERVO_FN_RAUTO);
    CHECK(rauto_viewed());
    servo_state_rauto_lined(true);
    servo_state_rauto()->state = SERVO_RAUTO_DONE;
    const touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                              .point = { .id = 1 } };
    rauto_graph_press(&e);
    CHECK(rauto_pressed());
    scr->reset();
    CHECK(!rauto_lined());
    CHECK_EQ(svs_rauto()->state, SERVO_RAUTO_IDLE);
    CHECK(!rauto_pressed());
    CHECK(!rauto_viewed());
}

/** @brief SWEEP running on an ARMED bench: @p frames frames of it. */
static void sweeping(int frames)
{
    start(SERVO_FN_SWEEP);
    outputs_bound();
    servo_screen_set_sweep(true);
    servo_screen_set_armed(true);
    touch(drive_act_rect(SERVO_FN_SWEEP), TOUCH_EVENT_DOWN);
    CHECK(svs_sweeping());
    for (int i = 0; i < frames; ++i) {
        scr->tick(0.02f);
    }
}

TEST_CASE(a_start_clears_the_sweep_and_its_clock)
{
    sweeping(5);
    CHECK(svs_clock_ms() > 0u);
    again(SERVO_FN_SWEEP);
    CHECK(!svs_sweeping() && !svs_paused() && !svs_sweep_able());
    CHECK(!svs_sweep_under_way());
    CHECK_EQ(svs_clock_ms(), 0u);
}

TEST_CASE(a_start_clears_the_dials_drag)
{
    start(SERVO_FN_LIVE);
    outputs_bound();
    servo_screen_set_armed(true);
    const gfx_rect_t arc = { SHAFT_X + 100, SHAFT_Y - 1, 2, 2 };
    touch(arc, TOUCH_EVENT_DOWN);
    CHECK(svs_dragging());
    again(SERVO_FN_LIVE);
    CHECK(!svs_dragging());
}

TEST_CASE(a_start_clears_expert_modes_hold)
{
    start(SERVO_FN_KST);
    ui_hold_reached(kx_hold());
    kx_flash(0.02f);
    CHECK(kx_rev() > 0u);
    again(SERVO_FN_KST);
    CHECK(!ui_hold_flashing(kx_hold()));
    CHECK_EQ(kx_rev(), 0u);
}

TEST_CASE(a_start_clears_the_zero_taken_on_live)
{
    start(SERVO_FN_LIVE);
    settings_set(SET_ENC_EN, 1.0f);
    servo_screen_set_link(true);
    const servo_test_enc_t e = { .valid = true, .raw = 0u };
    servo_screen_encoder(&e);
    /* A zero at count 0 is SET only as one taken since the start. */
    CHECK(drive_enc_center_take());
    CHECK(drive_zero_set());
    again(SERVO_FN_LIVE);
    CHECK(!drive_zero_set());
}

TEST_CASE(a_start_draws_every_card_again)
{
    start(SERVO_FN_LIVE);
    CHECK(!svs_buffer_mark(0));
    CHECK(svs_buffer_mark(0));
    CHECK(!svs_buffer_mark(1));
    again(SERVO_FN_LIVE);
    CHECK(!svs_buffer_mark(0));
    CHECK(!svs_buffer_mark(1));
}

/** @brief TEST's ARM + START held for 1s. */
static void test_held(void)
{
    start(SERVO_FN_TEST);
    outputs_bound();
    touch(test_start_rect(), TOUCH_EVENT_DOWN);
    for (int i = 0; i < 50; ++i) {
        scr->tick(0.02f);
    }
    CHECK(test_hold_is_down() && test_hold_begun());
}

/** @brief LIMIT RUN's ARM + START under its finger. */
static void lim_held(void)
{
    start(SERVO_FN_LIMRUN);
    outputs_bound();
    ina_meters();
    touch(svs_arm_rect(), TOUCH_EVENT_DOWN);
    scr->tick(0.02f);
    CHECK(lim_hold_is_down() && lim_hold_begun());
}

/** @brief ARM on LIVE held for 1s. */
static void arm_held(void)
{
    start(SERVO_FN_LIVE);
    outputs_bound();
    touch(svs_arm_rect(), TOUCH_EVENT_DOWN);
    for (int i = 0; i < 50; ++i) {
        scr->tick(0.02f);
    }
    CHECK(svs_arm_down() && svs_arm_hold()->held_s > 0.5f);
}

/** @brief No start hold stands or has a part of its 2s. */
static void none_held(void)
{
    CHECK(!svs_hold_down());
    CHECK(!test_hold_begun() && !lim_hold_begun());
    CHECK(!(svs_arm_hold()->held_s > 0.0f));
}

TEST_CASE(a_stop_drops_every_start_hold)
{
    test_held();
    servo_screen_cancel_arm();
    none_held();
    lim_held();
    servo_screen_cancel_arm();
    none_held();
    arm_held();
    servo_screen_cancel_arm();
    none_held();
}

TEST_CASE(a_leave_drops_every_start_hold)
{
    test_held();
    scr->leave();
    none_held();
    lim_held();
    scr->leave();
    none_held();
    arm_held();
    scr->leave();
    none_held();
}

TEST_CASE(a_lost_touch_drops_every_start_hold)
{
    test_held();
    scr->cancel();
    none_held();
    lim_held();
    scr->cancel();
    none_held();
    arm_held();
    scr->cancel();
    none_held();
}

/** @brief The sweep started by the panel, then paused by its key. */
static void pause_sweep(void)
{
    servo_cmd_t c;
    CHECK(servo_screen_take(&c));
    servo_screen_sweep_started(c.start_seq, 0u, SERVO_SWEEP_FROM_REST, 0u);
    scr->tick(0.02f);
    touch(drive_act_rect(SERVO_FN_SWEEP), TOUCH_EVENT_DOWN);
    CHECK(svs_paused() && svs_sweep_under_way());
}

TEST_CASE(a_leave_forgets_a_paused_sweep)
{
    sweeping(2);
    pause_sweep();
    scr->leave();
    CHECK(!svs_paused() && !svs_sweeping());
    CHECK(!svs_sweep_under_way());
}

/** @brief Contact 1 moved to the left edge of the panel, then lifted. */
static void slide_off(void)
{
    static const gfx_rect_t edge = { 0, UI_PANEL_H / 2, 2, 2 };
    touch(edge, TOUCH_EVENT_MOVE);
    none_held();
    for (int i = 0; i < 150; ++i) {
        scr->tick(0.02f);
    }
    none_held();
    touch(edge, TOUCH_EVENT_UP);
    CHECK(!svs_seq_busy() && !svs_armed());
    servo_cmd_t c;
    while (servo_screen_take(&c)) {
        CHECK(c.kind != SERVO_CMD_ARM);
    }
}

TEST_CASE(a_finger_that_leaves_drops_its_hold)
{
    test_held();
    slide_off();
    lim_held();
    slide_off();
    arm_held();
    slide_off();
}

TEST_CASE(a_finger_that_moves_on_its_hold_keeps_it)
{
    test_held();
    touch(test_start_rect(), TOUCH_EVENT_MOVE);
    CHECK(test_hold_is_down() && test_hold_begun());
    lim_held();
    touch(svs_arm_rect(), TOUCH_EVENT_MOVE);
    CHECK(lim_hold_is_down() && lim_hold_begun());
    arm_held();
    touch(svs_arm_rect(), TOUCH_EVENT_MOVE);
    CHECK(svs_arm_down() && svs_arm_hold()->held_s > 0.5f);
}

/** @brief The commands waiting.  @param kind which
 *  @return how many of them are @p kind */
static int posted(servo_cmd_kind_t kind)
{
    servo_cmd_t c;
    int n = 0;
    while (servo_screen_take(&c)) {
        n += c.kind == kind ? 1 : 0;
    }
    return n;
}

TEST_CASE(a_touch_lost_on_arm_of_an_armed_bench_asks_safe)
{
    arm_held();
    servo_screen_set_armed(true);       /* armed by another hand */
    CHECK(svs_arm_down());
    (void)posted(SERVO_CMD_DISARM);
    scr->cancel();
    CHECK_EQ(posted(SERVO_CMD_DISARM), 1);
    none_held();
}

TEST_CASE(a_bench_disarmed_under_the_finger_ends_arms_hold)
{
    arm_held();
    servo_screen_set_armed(true);
    CHECK(svs_arm_down());
    servo_screen_set_armed(false);
    CHECK(!svs_arm_down());
    none_held();
    for (int i = 0; i < 150; ++i) {
        scr->tick(0.02f);
    }
    CHECK_EQ(posted(SERVO_CMD_ARM), 0);
}

TEST_CASE(a_hold_of_arm_ends_as_a_run_takes_the_bench)
{
    arm_held();
    servo_state_lim()->state = SERVO_LIMRUN_RUNNING;
    CHECK(svs_arm_locked());
    /* RUDDER AUTO's run locks ARM as LIMIT RUN's does. */
    servo_state_lim()->state = SERVO_LIMRUN_IDLE;
    CHECK(!svs_arm_locked());
    servo_state_rauto()->state = SERVO_RAUTO_RUNNING;
    CHECK(svs_arm_locked());
    svs_arm_frame(0.02f);
    none_held();
    for (int i = 0; i < 150; ++i) {
        svs_arm_frame(0.02f);
    }
    servo_cmd_t c;
    while (servo_screen_take(&c)) {
        CHECK(c.kind != SERVO_CMD_ARM);
    }
}

TEST_CASE(each_reason_against_the_ina3221_has_its_text)
{
    static const struct {
        servo_source_why_t why;     /**< what the panel told   */
        bool setup;                 /**< SETUP's text, not OFFLINE's */
    } k[] = {
        { SERVO_SOURCE_WHY_OFF, true },
        { SERVO_SOURCE_WHY_OLD, true },
        { SERVO_SOURCE_WHY_NOT_HELD, true },
        { SERVO_SOURCE_WHY_NO_LINK, false },
        { SERVO_SOURCE_WHY_SILENT, false },
        { SERVO_SOURCE_WHY_RESET, false },
    };
    start(SERVO_FN_LIMRUN);
    outputs_bound();
    ina_meters();
    /* Past the time a part just set up has to answer. */
    (void)lim_meter_why();
    servo_screen_clock(5000u + 60000u);
    CHECK(lim_meter_why() == NULL);
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        servo_screen_source_why(k[i].why);
        CHECK_STR_EQ(lim_meter_why(), k[i].setup ? TR(SV_LIM_INA_SETUP)
                                                 : TR(SV_LIM_INA_OFFLINE));
    }
    servo_screen_source_why(SERVO_SOURCE_WHY_NONE);
    CHECK(lim_meter_why() == NULL);
    servo_screen_set_link(false);
    CHECK_STR_EQ(lim_meter_why(), TR(SV_LIM_INA_OFFLINE));
}

TEST_CASE(a_tap_on_rudder_autos_grey_hold_says_why)
{
    /* The band shows a notice on a screen that has one. */
    ui_router_init();
    for (int i = 0; i < SPLASH_STEP_COUNT; ++i) {
        splash_screen_set((splash_step_t)i, SPLASH_OK, "");
    }
    ui_router_tick(2.0f);
    ui_router_goto(SCREEN_SERVO_LIVE);
    start(SERVO_FN_RAUTO);              /* no output is read: grey */
    ui_router_set_alert(NULL);
    touch(rauto_rect(RA_C_START), TOUCH_EVENT_DOWN);
    CHECK(rauto_pressed() && !rauto_hold_is_down());
    touch(rauto_rect(RA_C_START), TOUCH_EVENT_UP);
    CHECK(!rauto_pressed());
    CHECK(ui_router_alert() != NULL);
    CHECK(!svs_seq_busy());
}

TEST_CASE(a_meter_that_dropped_out_ends_a_run_with_its_reason)
{
    /* The drop the panel named, else the meter's own. */
    for (int named = 0; named < 2; ++named) {
        const servo_test_abort_t want =
            named ? SERVO_TEST_AB_INA_SILENT : SERVO_TEST_AB_INA_METER;
        start(SERVO_FN_LIMRUN);
        servo_state_lim()->state = SERVO_LIMRUN_RUNNING;
        if (named) {
            servo_screen_source_dropped(SERVO_SOURCE_WHY_SILENT, 5u);
        }
        lim_meter_follow(SERVO_SOURCE_INA3221, 0u);     /* the same meter */
        CHECK(svs_lim_running());
        lim_meter_follow(SERVO_SOURCE_PDMINI, 6u);
        CHECK(!svs_lim_running());
        CHECK_EQ(svs_lim()->test_why, want);

        start(SERVO_FN_RAUTO);
        servo_state_rauto()->state = SERVO_RAUTO_RUNNING;
        if (named) {
            servo_screen_source_dropped(SERVO_SOURCE_WHY_SILENT, 5u);
        }
        rauto_meter_follow(SERVO_SOURCE_INA3221, 0u);
        CHECK(svs_rauto_running());
        rauto_meter_follow(SERVO_SOURCE_PDMINI, 6u);
        CHECK(!svs_rauto_running());
        CHECK_EQ(svs_rauto()->test_why, want);
    }
}

/** @brief One run RUNNING and no other.
 *  @param k 0 none, 1 TEST, 2 LIMIT RUN, 3 RUDDER AUTO */
static void only_run(int k)
{
    servo_state_test()->state = k == 1 ? SERVO_TEST_RUNNING : SERVO_TEST_IDLE;
    servo_state_lim()->state = k == 2 ? SERVO_LIMRUN_RUNNING
                                      : SERVO_LIMRUN_IDLE;
    servo_state_rauto()->state = k == 3 ? SERVO_RAUTO_RUNNING
                                        : SERVO_RAUTO_IDLE;
}

TEST_CASE(every_run_keeps_the_horn_from_the_dial_the_knob_and_the_settings)
{
    static const servo_fn_t k_fn[] = { SERVO_FN_LIVE, SERVO_FN_RUDDER };
    for (size_t f = 0u; f < sizeof(k_fn) / sizeof(k_fn[0]); ++f) {
        start(k_fn[f]);
        outputs_bound();
        settings_set(SET_SERVO_TARGET, 1.0f);
        settings_set(SET_SERVO_PORT_PWM, 1.0f);
        for (int k = 1; k < 5; ++k) {
            only_run(k % 4);                /* the last: none */
            const bool none = k == 4;
            CHECK_EQ(servo_screen_knob_shown(), none);
            CHECK_EQ(target_locked_by_bench(SET_SERVO_PORT_PWM), !none);
            CHECK_EQ(target_locked_by_bench(SET_SERVO_TARGET), !none);
            CHECK_EQ(servo_screen_start_under_way(), !none);
            CHECK_EQ(servo_screen_run_active(), !none);
            servo_screen_set_armed(true);
            (void)posted(SERVO_CMD_ARM);        /* none waits */
            CHECK_EQ(servo_screen_dial_press(), none);
            servo_screen_set_armed(false);
        }
    }
    /* Off the dial's functions the knob and its press move nothing. */
    start(SERVO_FN_TEST);
    outputs_bound();
    CHECK(!servo_screen_knob_shown());
    servo_screen_set_armed(true);
    CHECK(!servo_screen_dial_press());
    CHECK(servo_screen_run_active());
    /* A sweep keeps the knob out as a run does, paused as well. */
    sweeping(2);
    CHECK(!servo_screen_knob_shown());
    pause_sweep();
    CHECK(!servo_screen_knob_shown());
}

TEST_CASE(a_run_is_active_until_its_last_line_is_out)
{
    start(SERVO_FN_LIVE);
    CHECK(!servo_screen_run_active());
    servo_screen_test_logger_busy(true);
    CHECK(servo_screen_run_active());
    servo_screen_test_logger_busy(false);
    CHECK(!servo_screen_run_active());
    /* Over, its last lines not yet with the card's writer. */
    servo_state_lim()->state = SERVO_LIMRUN_DONE;
    servo_state_lim()->rows_n = 3u;
    CHECK(!svs_lim_running() && servo_screen_run_active());
    servo_state_lim()->out_done = true;
    start(SERVO_FN_LIVE);
    servo_state_rauto()->state = SERVO_RAUTO_DONE;
    CHECK(!svs_rauto_running() && servo_screen_run_active());
    /* The steps before a run. */
    start(SERVO_FN_TEST);
    outputs_bound();
    (void)svs_seq_begin();
    CHECK(svs_seq_busy() && servo_screen_run_active());
    CHECK(servo_screen_holds_surface_role());
    again(SERVO_FN_TEST);
}

TEST_CASE(servo_keeps_the_surfaces_from_its_arm_to_safe)
{
    start(SERVO_FN_LIVE);
    CHECK(!servo_screen_holds_surface_role());
    /* Armed by another screen, the surfaces stay its own. */
    servo_screen_set_armed(true);
    CHECK(!servo_screen_holds_surface_role());
    start(SERVO_FN_LIVE);
    (void)svs_arm_posted();
    CHECK(servo_screen_holds_surface_role());
    servo_screen_set_armed(true);
    CHECK(servo_screen_holds_surface_role());
    start(SERVO_FN_LIVE);
    for (int k = 2; k < 4; ++k) {
        only_run(k);
        CHECK(servo_screen_holds_surface_role());
    }
    only_run(0);
    CHECK(!servo_screen_holds_surface_role());
}

TEST_CASE(an_armed_bench_keeps_disarm_under_a_run)
{
    start(SERVO_FN_LIVE);
    outputs_bound();
    only_run(2);
    CHECK(svs_arm_locked());
    servo_screen_set_armed(true);
    CHECK(!svs_arm_locked());
    (void)posted(SERVO_CMD_DISARM);
    touch(svs_arm_rect(), TOUCH_EVENT_DOWN);
    CHECK_EQ(posted(SERVO_CMD_DISARM), 1);
    only_run(0);
}

TEST_CASE(graph_takes_one_finger)
{
    start(SERVO_FN_RAUTO);
    touch_event_t one = { .type = TOUCH_EVENT_DOWN, .point = { .id = 1 } };
    touch_event_t two = { .type = TOUCH_EVENT_DOWN, .point = { .id = 2 } };
    rauto_graph_press(&one);
    rauto_graph_press(&two);
    two.type = TOUCH_EVENT_UP;
    CHECK(!rauto_graph_rest(&two) && rauto_pressed());
    CHECK(!rauto_graph_rest(NULL) && !rauto_rest(NULL));
    CHECK(!rauto_rest(&two));
    one.type = TOUCH_EVENT_MOVE;
    CHECK(rauto_graph_rest(&one) && rauto_pressed());
    one.type = TOUCH_EVENT_UP;
    CHECK(rauto_graph_rest(&one) && !rauto_pressed());
    /* The box stays while its run goes. */
    only_run(3);
    rauto_view(false);
    CHECK(rauto_viewed());
    only_run(0);
    rauto_view(false);
    CHECK(!rauto_viewed());
}

/** @brief The box's APPLY as a buffer shows it.  @return its pixels' sum */
static uint64_t apply_sum(void)
{
    const gfx_rect_t r = warn_apply_rect();
    uint64_t sum = 0u;
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            sum = sum * 31u + g_fb[y * UI_PANEL_W + x];
        }
    }
    return sum;
}

TEST_CASE(the_hv_warnings_hold_is_drawn_in_both_buffers)
{
    for (int profile = 0; profile < 2; ++profile) {
        start(SERVO_FN_LIVE);
        outputs_bound();
        if (profile != 0) {
            ask_profile(3, 333u);       /* HELI CYCLIC */
        } else {
            ask_hv_on();
            s.ask.purpose = ASK_SET;            /* a set point past 6.0V */
        }
        CHECK(modal_open());
        scr->render(&g_cv, 0);
        scr->render(&g_cv, 1);
        touch(warn_apply_rect(), TOUCH_EVENT_DOWN);
        CHECK(profile != 0 ? s.warn.down : s.ask.down);
        scr->render(&g_cv, 0);
        scr->render(&g_cv, 1);
        const uint64_t was = apply_sum();
        for (int i = 0; i < 50; ++i) {
            scr->tick(0.02f);
        }
        CHECK(modal_open());
        CHECK((profile != 0 ? s.warn.hold.held_s : s.ask.hold.held_s) > 0.5f);
        for (int buf = 0; buf < 2; ++buf) {
            scr->render(&g_cv, buf);
            CHECK(apply_sum() != was);
        }
        touch(warn_apply_rect(), TOUCH_EVENT_UP);
        scr->leave();
        CHECK(!modal_open());
    }
}

int main(void)
{
    RUN(a_start_clears_arm_its_hold_and_the_benchs_arm);
    RUN(a_start_clears_what_the_panel_told);
    RUN(a_start_clears_the_cards_press_and_the_steps);
    RUN(a_start_clears_rudders_zero);
    RUN(a_start_clears_the_runs_files_and_graph);
    RUN(a_start_clears_tests_box_and_its_hold);
    RUN(a_start_clears_limit_runs_modes_and_its_hold);
    RUN(a_start_clears_rudder_autos_run_and_its_box);
    RUN(a_start_clears_the_sweep_and_its_clock);
    RUN(a_start_clears_the_dials_drag);
    RUN(a_start_clears_expert_modes_hold);
    RUN(a_start_clears_the_zero_taken_on_live);
    RUN(a_start_draws_every_card_again);
    RUN(a_stop_drops_every_start_hold);
    RUN(a_leave_drops_every_start_hold);
    RUN(a_lost_touch_drops_every_start_hold);
    RUN(a_leave_forgets_a_paused_sweep);
    RUN(a_finger_that_leaves_drops_its_hold);
    RUN(a_finger_that_moves_on_its_hold_keeps_it);
    RUN(a_touch_lost_on_arm_of_an_armed_bench_asks_safe);
    RUN(a_bench_disarmed_under_the_finger_ends_arms_hold);
    RUN(a_hold_of_arm_ends_as_a_run_takes_the_bench);
    RUN(each_reason_against_the_ina3221_has_its_text);
    RUN(a_tap_on_rudder_autos_grey_hold_says_why);
    RUN(a_meter_that_dropped_out_ends_a_run_with_its_reason);
    RUN(every_run_keeps_the_horn_from_the_dial_the_knob_and_the_settings);
    RUN(a_run_is_active_until_its_last_line_is_out);
    RUN(servo_keeps_the_surfaces_from_its_arm_to_safe);
    RUN(an_armed_bench_keeps_disarm_under_a_run);
    RUN(graph_takes_one_finger);
    RUN(the_hv_warnings_hold_is_drawn_in_both_buffers);
    return test_summary("servo_state_reset");
}
