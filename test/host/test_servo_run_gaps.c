/**
 * @file
 * @brief The SERVO screen's runs and the output encoder's gaps, as the panel
 * hands the readings over (servo_screen_encoder()).
 *
 * Cases:
 * - an_encoder_pulled_and_plugged_back_within_300ms_rides
 * - an_encoder_pulled_for_good_ends_the_test_as_an_error
 * - a_test_started_with_the_encoder_not_answering_runs_without_angles
 * - a_test_started_with_no_magnet_reads_the_encoder
 * - the_meter_lost_in_an_encoder_gap_ends_the_test_at_once
 * - the_limit_run_ends_on_an_encoder_gap_of_301ms
 * - a_limit_run_started_with_the_encoder_not_answering_runs_without_angles
 * - a_limit_run_with_the_encoder_off_names_no_silent_source
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_limrun.h"
#include "servo_screen_rig.h"

/* AS5600 on in SETUP and held by the IOmcu, its readings every 40ms. */
static void enc_on(void)
{
    settings_set(SET_ENC_EN, 1.0f);
    settings_set(SET_ENC_CENTER, 3000.0f);
    servo_screen_set_enc_held(true);
    bench.enc = true;
    bench.enc_next = bench.now;
    bench_frames(100u);                 /* an angle before the start */
}

/* The part stops answering: "none" once, stamped as the control task
 * found it, then nothing. */
static uint32_t enc_pull(void)
{
    bench.enc = false;
    const servo_test_enc_t gone = { .valid = false, .taken_ms = bench.now };
    servo_screen_encoder(&gone);
    return bench.now;
}

/* It answers at @p at and every 40ms after. */
static void enc_plug(uint32_t at)
{
    const servo_test_enc_t back = { .valid = true, .raw = 3000u,
                                    .taken_ms = at };
    servo_screen_encoder(&back);
    bench.enc = true;
    bench.enc_anchored = false;
    bench.enc_next = bench.now + 40u;
}

/* The run's start on card @p card held until the run starts, at most 3s,
 * then let go: the run's first frame is now.  TEST's and LIMIT RUN's start
 * is the footer's ARM + START; LIMIT RUN's read-back waits for an INA3221
 * window: the windows go on under the finger. */
static void hold_until_running(int card)
{
    if (card == 0) {
        open_test();
    } else {
        open_limrun();
    }
    const int x = (card == 0) ? START_X : LIM_START_X;
    const int y = (card == 0) ? START_Y : LIM_START_Y;
    ev(x, y, TOUCH_EVENT_DOWN, 1);
    for (int i = 0; i < 150; ++i) {
        if (servo_screen_testing() || servo_screen_limit_running()) {
            break;
        }
        if (bench.ina) {
            bench_frames(20u);
            continue;
        }
        bench.now += 20u;
        servo_screen_clock(bench.now);
        scr->tick(0.02f);
        bench_answer_arm();
    }
    ev(x, y, TOUCH_EVENT_UP, 1);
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

/*
 * A tester's case: the AS5600 plugged into the bus during a run drops out
 * for a moment.  Pulled and back after 300ms on the panel's clock, the run
 * goes on and ends PASS; the report and the CSV name the gap.
 */
TEST_CASE(an_encoder_pulled_and_plugged_back_within_300ms_rides)
{
    bench_fresh();
    short_runs();
    enc_on();
    hold_start(2.3f);
    CHECK(servo_screen_testing());
    bench_frames(3000u);
    const uint32_t t = enc_pull();
    bench_frames(300u);
    CHECK(servo_screen_testing());
    enc_plug(t + 300u);
    bench_frames(2000u);
    CHECK(servo_screen_testing());
    test_run_out();
    CHECK_EQ(bench.disarms, 1u);              /* SAFE at the run's end */
    CHECK(strstr(bench.report, "Result:         PASS") != NULL);
    CHECK(strstr(bench.report, "AS5600 gaps: 1, longest 300ms.") != NULL);
    CHECK(strstr(bench.csv_head, ";travel angle (ms);angle gap (ms);meter;")
          != NULL);
    servo_screen_test_files(21, true);
    open_test();
    char want[64];
    snprintf(want, sizeof(want), TR(SV_CARD_LAST),
             ui_servo_str(SERVO_STR_PASS), "ATEST021.CSV + .TXT");
    CHECK(card_line_reads(1, want, UI_C_TEXT_DIM));
}

/* Pulled for good: 320ms on, at the first frame past 300ms, the run ends
 * as an error -- the output off, the bench to SAFE -- and the card names
 * the AS5600, in each language. */
TEST_CASE(an_encoder_pulled_for_good_ends_the_test_as_an_error)
{
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        bench_fresh();
        short_runs();
        enc_on();
        hold_start(2.3f);
        CHECK(servo_screen_testing());
        bench_frames(3000u);
        CHECK(bench.out);
        (void)enc_pull();
        bench_frames(300u);
        CHECK(servo_screen_testing());
        bench_frames(20u);
        CHECK(!servo_screen_testing());
        bench_frames(1000u);
        CHECK(!bench.out);
        CHECK_EQ(bench.disarms, 1u);
        open_test();
        char want[96];
        snprintf(want, sizeof(want), TR(SV_CARD_LAST_WHY),
                 ui_servo_str(SERVO_STR_ABORTED),
                 ui_servo_str(SERVO_STR_AB_ENC_SILENT));
        CHECK(card_line_reads(1, want, UI_C_WARN));
        CHECK(strstr(bench.report, ui_servo_str(SERVO_STR_AB_ENC_SILENT))
              != NULL);
    }
    ui_text_set_language(UI_LANG_EN);
}

/* Whether LIMIT RUN's page has the state line @p text. */
static bool lim_page_says(const char *text)
{
    char b[96];
    for (int i = 0; i < 8; ++i) {
        const char *l = servo_screen_limit_line(i, b, sizeof(b));
        if (l != NULL && strcmp(l, text) == 0) {
            return true;
        }
    }
    return false;
}

/* The bytes in the angle cell, the 7th, of the last CSV line; 0 for none. */
static int angle_cell(void)
{
    const char *p = bench.csv_last;
    for (int i = 0; i < 6 && p != NULL; ++i) {
        p = strchr(p, ';');
        p = (p != NULL) ? p + 1 : NULL;
    }
    if (p == NULL || strstr(bench.csv_last, "angle") != NULL) {
        return 0;
    }
    return (int)strcspn(p, ";");
}

/* The report names the silent source @p name, no gap of it and no abort. */
static void went_without_angles(const char *name)
{
    char want[96];
    snprintf(want, sizeof(want), "Angle source:   %s not answering, "
                                 "started without angles", name);
    CHECK(strstr(bench.report, want) != NULL);
    CHECK(strstr(bench.report, "not fitted") == NULL);
    CHECK(strstr(bench.report, "AS5600 gaps") == NULL);
    CHECK(strstr(bench.report, "ABORTED") == NULL);
}

/* TEST started while the AS5600 is on and silent runs to its end without
 * angles; the READY row said so before, the card says it under the run and
 * after.  A part that answers during the run and falls silent again adds
 * nothing and ends nothing. */
TEST_CASE(a_test_started_with_the_encoder_not_answering_runs_without_angles)
{
    char want[96];
    snprintf(want, sizeof(want), TR(SV_RUN_NO_ANGLES), "AS5600");
    for (int answers = 0; answers < 2; ++answers) {
        bench_fresh();
        short_runs();
        enc_on();
        bench_frames(200u);
        (void)enc_pull();
        hold_until_running(0);
        CHECK(servo_screen_testing());
        bench_frames(400u);
        CHECK(servo_screen_testing());
        CHECK(card_line_reads(2, want, UI_C_WARN));
        if (answers) {
            enc_plug(bench.now);
            bench_frames(1000u);
            (void)enc_pull();
            bench_frames(1000u);
            CHECK(servo_screen_testing());
            enc_plug(bench.now);
        }
        test_run_out();
        CHECK_EQ(bench.disarms, 1u);
        CHECK(!bench.out);
        CHECK(strstr(bench.report, "Result:         PASS") != NULL);
        CHECK(strstr(bench.csv_head, "angle") == NULL);
        went_without_angles("AS5600");
        open_test();
        CHECK(card_line_reads(2, want, UI_C_WARN));
    }
}

/* With a Stall threshold no reading can pass, the card says both while the
 * run goes; after it the angles keep their line, and the report names the
 * threshold. */
TEST_CASE(a_stall_note_leaves_the_line_of_a_run_without_angles)
{
    char want[96];
    static const char note[] =
        "Stall threshold 2.00A must be below current limit 2.00A";
    snprintf(want, sizeof(want), TR(SV_RUN_NO_ANGLES), "AS5600");
    bench_fresh();
    short_runs();
    settings_set(SET_SERVO_STALL_A, 2.0f);
    CHECK_NEAR(supply_screen_set_i(), 2.0f, 1e-6f);
    enc_on();
    bench_frames(200u);
    (void)enc_pull();
    hold_until_running(0);
    CHECK(servo_screen_testing());
    bench_frames(400u);
    CHECK(card_line_reads(2, want, UI_C_WARN));
    CHECK(card_line_reads(1, note, UI_C_WARN));
    test_run_out();
    CHECK(strstr(bench.report, note) != NULL);
    went_without_angles("AS5600");
    open_test();
    CHECK(card_line_reads(2, want, UI_C_WARN));
    CHECK(!card_line_reads(1, note, UI_C_WARN));
}

/* The magnet gone is an answer: the run counts it as before, and rides. */
TEST_CASE(a_test_started_with_no_magnet_reads_the_encoder)
{
    bench_fresh();
    short_runs();
    enc_on();
    bench.enc = false;
    const servo_test_enc_t none = { .valid = false, .no_magnet = true,
                                    .taken_ms = bench.now };
    servo_screen_encoder(&none);
    hold_until_running(0);
    CHECK(servo_screen_testing());
    test_run_out();
    CHECK(strstr(bench.csv_head, ";angle gap (ms);") != NULL);
    CHECK(strstr(bench.report, "started without angles") == NULL);
}

/*
 * The INA3221 feeds the stall stop: it has no allowance.  An encoder gap
 * open when the meter stops answering changes nothing of that -- the run
 * ends at once with the meter's reason, not after 300ms and not with the
 * encoder's.
 */
TEST_CASE(the_meter_lost_in_an_encoder_gap_ends_the_test_at_once)
{
    bench_on_ina();
    enc_on();
    hold_start(2.3f);
    CHECK(servo_screen_testing());
    bench_frames(3000u);
    (void)enc_pull();
    bench_frames(100u);
    CHECK(servo_screen_testing());
    bench.ina = false;
    servo_screen_source_dropped(SERVO_SOURCE_WHY_SILENT, meter_changes + 1u);
    meter(SERVO_SOURCE_PDMINI);
    CHECK(!servo_screen_testing());
    bench_frames(1000u);
    CHECK(!bench.out);
    CHECK_EQ(bench.disarms, 1u);
    CHECK(strstr(bench.report, "Result:         ABORTED - INA3221 not "
                               "answering") != NULL);
}

/* bench_on_ina() with the output on and servo_sim's own stops, as
 * test_servo_limit_panel.c sets up a limit run on the PWM pin GP2. */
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

/* A limit run with the encoder in use: a gap of 300ms rides, one of 301ms
 * ends it as an error, the output off and the bench to SAFE. */
TEST_CASE(the_limit_run_ends_on_an_encoder_gap_of_301ms)
{
    for (uint32_t len = 300u; len <= 301u; ++len) {
        lim_bench();
        enc_on();
        bench_frames(200u);
        hold_start_on(1, 2.3f);
        CHECK(servo_screen_limit_running());
        bench_frames(2000u);
        const uint32_t t = enc_pull();
        bench_frames(300u);
        CHECK(servo_screen_limit_running());
        enc_plug(t + len);
        bench_frames(40u);
        CHECK_EQ(servo_screen_limit_running(), len <= SERVO_GAP_MAX_MS);
        if (len > SERVO_GAP_MAX_MS) {
            bench_frames(1000u);
            CHECK(!bench.out);
            CHECK_EQ(bench.disarms, 1u);
            CHECK(strstr(bench.report, "AS5600 not answering") != NULL);
            CHECK(strstr(bench.report, "AS5600 gaps: 1, longest 301ms.")
                  != NULL);
        }
    }
}

/* LIMIT RUN the same: no angle in the CSV, of a part that answers later
 * neither. */
TEST_CASE(a_limit_run_started_with_the_encoder_not_answering_runs_without_angles)
{
    char want[96];
    snprintf(want, sizeof(want), TR(SV_RUN_NO_ANGLES), "AS5600");
    for (int answers = 0; answers < 2; ++answers) {
        lim_bench();
        enc_on();
        bench_frames(200u);
        (void)enc_pull();
        hold_until_running(1);
        CHECK(servo_screen_limit_running());
        bench_frames(400u);
        CHECK(servo_screen_limit_running());
        CHECK(lim_page_says(want));
        if (answers) {
            enc_plug(bench.now);
            bench_frames(1000u);
            CHECK_EQ(angle_cell(), 0);
            (void)enc_pull();
            bench_frames(1000u);
            CHECK(servo_screen_limit_running());
            enc_plug(bench.now);
        }
        for (int i = 0; i < 240 && servo_screen_limit_running(); ++i) {
            bench_frames(500u);
            CHECK_EQ(angle_cell(), 0);
        }
        CHECK(!servo_screen_limit_running());
        bench_frames(1000u);
        CHECK(!bench.out);
        CHECK_EQ(bench.disarms, 1u);
        went_without_angles("AS5600");
        CHECK(strstr(bench.report, "at the last free position") == NULL);
        CHECK(lim_page_says(want));
    }
}

/* A source that is off is not a silent one: neither the report nor the page
 * says it did not answer. */
TEST_CASE(a_limit_run_with_the_encoder_off_names_no_silent_source)
{
    lim_bench();
    hold_until_running(1);
    CHECK(servo_screen_limit_running());
    char want[96];
    snprintf(want, sizeof(want), TR(SV_RUN_NO_ANGLES), "AS5600");
    CHECK(!lim_page_says(want));
    for (int i = 0; i < 240 && servo_screen_limit_running(); ++i) {
        bench_frames(500u);
    }
    bench_frames(1000u);
    CHECK(strstr(bench.report, "AS5600:         not fitted, no angles")
          != NULL);
}

int main(void)
{
    RUN(an_encoder_pulled_and_plugged_back_within_300ms_rides);
    RUN(an_encoder_pulled_for_good_ends_the_test_as_an_error);
    RUN(a_test_started_with_the_encoder_not_answering_runs_without_angles);
    RUN(a_stall_note_leaves_the_line_of_a_run_without_angles);
    RUN(a_test_started_with_no_magnet_reads_the_encoder);
    RUN(the_meter_lost_in_an_encoder_gap_ends_the_test_at_once);
    RUN(the_limit_run_ends_on_an_encoder_gap_of_301ms);
    RUN(a_limit_run_started_with_the_encoder_not_answering_runs_without_angles);
    RUN(a_limit_run_with_the_encoder_off_names_no_silent_source);
    return test_summary("servo_run_gaps");
}
