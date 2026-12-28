/**
 * @file
 * @brief The SERVO screen's runs with ANGLE SOURCE NODE: the angle node's
 * angle handed in as AS5600 counts (servo_angle_enc()), as the panel does
 * it (panel_ang_angle()), named after the node with its own AXIS and SIGN.
 *
 * Cases:
 * - the_csv_and_the_reports_name_the_node_with_its_axis
 * - a_node_run_ended_on_a_gap_names_the_node_on_the_card_and_report
 * - a_node_silent_at_the_start_gives_no_angles_when_it_answers
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_angle.h"
#include "servo_screen_rig.h"

/* ANGLE SOURCE NODE on @p axis with @p neg, the AS5600 off in SETUP and
 * not held by the IOmcu, the IMU's AXIS another, the readings every 40ms. */
static void node_on(uint8_t axis, bool neg)
{
    settings_set(SET_ENC_EN, 0.0f);
    settings_set(SET_ENC_CENTER, 3000.0f);
    settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_NODE);
    servo_screen_set_enc_held(false);
    servo_screen_set_imu_axis(2u, !neg);
    servo_screen_set_node_axis(axis, neg);
    bench.enc = true;
    bench.imu = true;
    bench.enc_next = bench.now;
    bench_frames(100u);                 /* an angle before the start */
}

/* The node's reading of @p deg at @p at, as the panel hands it in. */
static servo_test_enc_t node_reading(bool valid, float deg, uint32_t at)
{
    const servo_angle_in_t in = { .valid = valid, .deg = deg,
                                  .still_ms = 200u, .taken_ms = at };
    servo_test_enc_t e;
    (void)servo_angle_enc(&in, &e);
    return e;
}

/* The node goes stale: one reading not valid, then nothing. */
static uint32_t node_pull(void)
{
    bench.enc = false;
    const servo_test_enc_t gone = node_reading(false, 0.0f, bench.now);
    servo_screen_encoder(&gone);
    return bench.now;
}

/* Readings again from @p at, every 40ms after. */
static void node_plug(uint32_t at)
{
    const servo_test_enc_t back =
        node_reading(true, (bench.sv.position_us - 1500.0f) * 0.09f, at);
    servo_screen_encoder(&back);
    bench.enc = true;
    bench.enc_anchored = false;
    bench.enc_next = bench.now + 40u;
}

/* The automatic test to its end, 120s at most. */
static void test_run_out(void)
{
    for (int i = 0; i < 240 && servo_screen_testing(); ++i) {
        bench_frames(500u);
    }
    CHECK(!servo_screen_testing());
    bench_frames(1000u);
}

/* A limit run's bench on the PWM pin GP2, as test_servo_source_angle.c's. */
static void lim_bench(void)
{
    bench_on_ina();
    servo_sim_cfg_t sc;
    servo_sim_defaults(&sc);
    servo_sim_init(&bench.sv, &sc);
    bench.sv.position_us = 1500.0f;
    bench.out = true;
    servo_screen_set_pins(PIN(2), true);
    bench_frames(200u);
}

/* Whether @p line ends in @p tail. */
static bool ends_in(const char *line, const char *tail)
{
    const size_t n = strlen(line), k = strlen(tail);
    return n >= k && strcmp(line + n - k, tail) == 0;
}

/* The test's CSV names the node with its AXIS and SIGN in every row, the
 * report's angle source too, never the IMU's axis; the limit run's
 * report alike. */
TEST_CASE(the_csv_and_the_reports_name_the_node_with_its_axis)
{
    bench_fresh();
    short_runs();
    node_on(1u, true);
    hold_start(2.3f);
    test_run_out();
    CHECK(ends_in(bench.csv_head, ";clipped;angle source;info"));
    CHECK(ends_in(bench.csv_last, ";NODE Y-;"));
    CHECK(bench.csv > 40u);
    CHECK(strstr(bench.report, "Angle source:   NODE Y-") != NULL);
    CHECK(strstr(bench.report, "IMU") == NULL);

    lim_bench();
    node_on(0u, false);
    bench_frames(200u);
    hold_start_on(1, 2.3f);
    CHECK(servo_screen_limit_running());
    for (int i = 0; i < 240 && servo_screen_limit_running(); ++i) {
        bench_frames(500u);
    }
    CHECK(!servo_screen_limit_running());
    bench_frames(500u);
    CHECK(strstr(bench.report, "Angle source:   NODE X+\n") != NULL);
    CHECK(strstr(bench.report, "AS5600") == NULL);
    CHECK(strstr(bench.report, "IMU") == NULL);

    /* Stale at the start: no angles, and the report says why. */
    bench_fresh();
    short_runs();
    node_on(0u, false);
    (void)node_pull();
    bench_frames(400u);
    hold_start(2.3f);
    CHECK(servo_screen_testing());
    test_run_out();
    CHECK(ends_in(bench.csv_head, ";clipped;info"));
    CHECK(strstr(bench.report, "Angle source:   NODE X+ not answering, "
                               "started without angles")
          != NULL);
}

/* The node silent 301ms, or gone twice within 10s, ends the test and the
 * limit run as an error, every output off, named after the node on the
 * card and in the report, in either language. */
TEST_CASE(a_node_run_ended_on_a_gap_names_the_node_on_the_card_and_report)
{
    static const char *const k_silent[UI_LANG_COUNT] = {
        "NODE not answering", "NODE antwortet nicht" };
    static const char *const k_gaps[UI_LANG_COUNT] = {
        "NODE dropped out twice in 10s", "NODE 2x in 10s ausgefallen" };
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        bench_fresh();
        short_runs();
        node_on(0u, false);
        hold_start(2.3f);
        bench_frames(3000u);
        (void)node_pull();
        bench_frames(320u);
        CHECK(!servo_screen_testing());
        bench_frames(1000u);
        CHECK(!bench.out);
        CHECK(strstr(bench.report, k_silent[lang]) != NULL);
        CHECK(strstr(bench.report,
                     servo_str_in(ui_servo_table(), SERVO_STR_AB_IMU_SILENT))
              == NULL);
        open_test();
        char want[96];
        snprintf(want, sizeof(want), TR(SV_CARD_LAST_WHY),
                 ui_servo_str(SERVO_STR_ABORTED), k_silent[lang]);
        CHECK(card_line_reads(1, want, UI_C_WARN));
        /* Two gaps 2.3s apart. */
        bench_fresh();
        short_runs();
        node_on(0u, false);
        hold_start(2.3f);
        bench_frames(3000u);
        uint32_t t = node_pull();
        bench_frames(100u);
        node_plug(t + 100u);
        bench_frames(2200u);
        CHECK(servo_screen_testing());
        t = node_pull();
        bench_frames(100u);
        node_plug(t + 100u);
        bench_frames(1000u);
        CHECK(!servo_screen_testing());
        CHECK(!bench.out);
        CHECK(strstr(bench.report, k_gaps[lang]) != NULL);
        /* The limit run, silent 301ms. */
        lim_bench();
        node_on(0u, false);
        bench_frames(200u);
        hold_start_on(1, 2.3f);
        CHECK(servo_screen_limit_running());
        bench_frames(2000u);
        (void)node_pull();
        bench_frames(320u);
        CHECK(!servo_screen_limit_running());
        bench_frames(1000u);
        CHECK(strstr(bench.report, k_silent[lang]) != NULL);
    }
    ui_text_set_language(UI_LANG_EN);
}

/* The angle node silent at the start of TEST and of LIMIT RUN, answering 400ms in and
 * silent again: the run goes on without angles to its end. */
TEST_CASE(a_node_silent_at_the_start_gives_no_angles_when_it_answers)
{
    char want[96];
    snprintf(want, sizeof(want), TR(SV_RUN_NO_ANGLES), "NODE X+");
    for (int card = 0; card < 2; ++card) {
        if (card == 0) {
            bench_fresh();
            short_runs();
        } else {
            lim_bench();
        }
        node_on(0u, false);
        (void)node_pull();
        bench_frames(400u);
        hold_start_on(card, 2.3f);
        bench_frames(400u);
        node_plug(bench.now);
        bench_frames(500u);
        (void)node_pull();
        bench_frames(1000u);
        CHECK(card == 0 ? servo_screen_testing()
                        : servo_screen_limit_running());
        if (card == 0) {
            CHECK(card_line_reads(2, want, UI_C_WARN));
        }
        node_plug(bench.now);
        for (int i = 0; i < 240 && (servo_screen_testing()
                                    || servo_screen_limit_running()); ++i) {
            bench_frames(500u);
        }
        bench_frames(500u);
        CHECK(!bench.out);
        CHECK(strstr(bench.report, "Angle source:   NODE X+ not answering, "
                                   "started without angles") != NULL);
        CHECK(strstr(bench.report, "ABORTED") == NULL);
        CHECK(strstr(bench.report, "gaps:") == NULL);
    }
}

int main(void)
{
    RUN(the_csv_and_the_reports_name_the_node_with_its_axis);
    RUN(a_node_run_ended_on_a_gap_names_the_node_on_the_card_and_report);
    RUN(a_node_silent_at_the_start_gives_no_angles_when_it_answers);
    return test_summary("servo_source_node");
}
