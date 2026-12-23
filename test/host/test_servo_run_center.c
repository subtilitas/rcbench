/**
 * @file test_servo_run_center.c
 * @brief servo_run.h's CENTER on the bench's own port, and the warning of a
 *        TEST with ANGLE SOURCE NODE (servo_run_bench_rig.h).
 *
 * The failures this is about: a center without the 2s hold, by a jump, or
 * that leaves an output on; one that opens the programmer or writes a file;
 * its end shown as a LIMIT RUN's.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_run_bench_rig.h"

/** @brief CENTER on the rig's port. */
static servo_run_cfg_t center_cfg(void)
{
    servo_run_cfg_t c = cfg_of(SERVO_RUN_CENTER);
    c.angle = (servo_run_angle_t){ 0 };
    return c;
}

/** @brief The meter's steady current, A; negative for the servo's own. */
static float steady_a = -1.0f;

/** @brief CENTER in force, the hold completed, to its run. */
static void center_goes(void)
{
    caller_up();
    ra.fixed = steady_a >= 0.0f;
    ra.fixed_a = steady_a;
    const servo_run_cfg_t c = center_cfg();
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    ra_ms(200u);
    CHECK_EQ(hl_refusals(true), 0);
    CHECK_EQ(ra.arms, 0u);
    ra.sv.position_us = 1300.0f;            /* the servo stands elsewhere */
    hl_press(false);
    ra_ms(1900u);
    CHECK_EQ(ra.arms, 0u);
    ra_ms(200u);
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    for (int i = 0; i < 400 && hl_state() == SERVO_RUN_ST_STEPS; ++i) {
        ra_ms(20u);
    }
    CHECK_EQ(hl_state(), SERVO_RUN_ST_RUNNING);
    servo_run_status_t st;
    servo_run_status(&st);
    CHECK_EQ(st.kind, SERVO_RUN_CENTER);
    CHECK_STR_EQ(st.phase, ui_servo_str(SERVO_STR_PH_CENTER));
    CHECK(hl_lists(ui_servo_str(SERVO_STR_START_CENTER_RUNS)));
}

TEST_CASE(center_ends_at_rest_with_every_output_off)
{
    center_goes();
    to_done();
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    CHECK_EQ(r.verdict, SERVO_RUN_V_FOUND);
    CHECK_EQ(r.code, SERVO_RUN_C_NONE);
    CHECK_STR_EQ(r.why, "");
    CHECK_EQ(r.files, SERVO_RUN_F_NONE);
    CHECK(!r.ident.known);
    CHECK(r.values.rest);
    CHECK(r.values.hold_ma > 80u && r.values.hold_ma < 150u);
    CHECK(r.values.peak_ma >= r.values.hold_ma);
    CHECK_NEAR(ra.sv.position_us, 1500.0f, 5.0f);
    CHECK_EQ(ra.cmd_lo, ra.cmd_hi);         /* no pulse but the center */
    CHECK_EQ(ra.opens_csv + ra.opens_txt, 0u);
    CHECK_EQ(ra.arms, 1u);
    all_off();
    given_back();
    CHECK(run_probe_limit_idle());          /* the page shows no end of it */
}

TEST_CASE(an_empty_port_and_a_blocked_servo_have_reasons_of_their_own)
{
    static const struct {
        float            a;
        servo_run_code_t code;
        servo_str_t      why;
    } t[] = {
        { 0.002f, SERVO_RUN_C_NOT_SEEN, SERVO_STR_L_WHY_NOT_SEEN },
        { 0.950f, SERVO_RUN_C_LOADED, SERVO_STR_L_WHY_LOADED },
    };
    for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); ++i) {
        steady_a = t[i].a;
        center_goes();
        steady_a = -1.0f;
        to_done();
        all_off();
        servo_run_result_t r;
        CHECK(servo_run_result(&r));
        CHECK_EQ(r.verdict, SERVO_RUN_V_FAIL);
        CHECK_EQ(r.code, t[i].code);
        CHECK_STR_EQ(r.why, ui_servo_str(t[i].why));
        CHECK(r.values.rest);
        CHECK_NEAR(r.values.hold_ma, t[i].a * 1000.0f, 1.0f);
        CHECK_NEAR(r.values.peak_ma, t[i].a * 1000.0f, 1.0f);
        given_back();
    }
}

TEST_CASE(a_stop_ends_center_on_the_press)
{
    center_goes();
    CHECK(servo_run_stop());
    CHECK(!servo_screen_limit_running());
    to_done();
    all_off();
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    CHECK_EQ(r.verdict, SERVO_RUN_V_STOPPED);
    CHECK_EQ(r.code, SERVO_RUN_C_STOP);
    CHECK(!r.values.rest);
    given_back();
    /* The meter silent: an error's end. */
    center_goes();
    ra.win_end = g_rig.ms + 10000000u;
    to_done();
    all_off();
    CHECK(servo_run_result(&r));
    CHECK_EQ(r.verdict, SERVO_RUN_V_ABORTED);
    CHECK_EQ(r.code, SERVO_RUN_C_METER_STALE);
    given_back();
}

TEST_CASE(a_test_with_the_angle_node_as_source_warnings_and_starts)
{
    caller_up();
    servo_run_cfg_t c = cfg_of(SERVO_RUN_TEST);
    c.supply_mv = 6000u;
    for (int node = 0; node < 2; ++node) {
        c.angle.src = (uint8_t)(node ? SERVO_ANGLE_NODE : SERVO_ANGLE_AS5600);
        CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
        servo_run_why_t w[SERVO_RUN_WHY_MAX];
        const size_t n = servo_run_blocked(w, SERVO_RUN_WHY_MAX);
        unsigned warnings = 0u;
        for (size_t i = 0; i < n; ++i) {
            if (w[i].warn) {
                ++warnings;
                CHECK_STR_EQ(w[i].why, TR(SV_RUN_WARN_NODE));
                CHECK(!w[i].by_start);
                CHECK_EQ(i, n - 1u);
            }
        }
        CHECK_EQ(warnings, node ? 1u : 0u);
        given_back_from(true);
        caller_up();
    }
    /* RUDDER AUTO and LIMIT RUN go by the slow ramp: no warning. */
    c = cfg_of(SERVO_RUN_LIMIT);
    c.angle.src = (uint8_t)SERVO_ANGLE_NODE;
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    CHECK(!hl_lists(TR(SV_RUN_WARN_NODE)));
    given_back_from(true);
}

int main(void)
{
    RUN(center_ends_at_rest_with_every_output_off);
    RUN(an_empty_port_and_a_blocked_servo_have_reasons_of_their_own);
    RUN(a_stop_ends_center_on_the_press);
    RUN(a_test_with_the_angle_node_as_source_warnings_and_starts);
    return test_summary("servo_run_center");
}
