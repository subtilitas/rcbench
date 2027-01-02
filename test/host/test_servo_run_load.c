/**
 * @file
 * @brief servo_run.h's LOAD RUN on the bench's own port, with the modelled KST
 *        servo and its programmer (servo_run_bench_rig.h).
 *
 * The failures this is about: a sweep without the 2s hold; an end that leaves
 * the pulse or the supply on; a write to the servo; a curve the caller cannot
 * take, or one of another run; a file under LIMIT RUN's name; a configuration
 * taken that is no LOAD RUN.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_run_bench_rig.h"

#include "servo_load.h"

/** @brief A LOAD RUN on the rig's port; without the load between the
 *         surface's stops, which the rig always has.
 *  @param kind a servo_load_kind_t  @return it */
static servo_run_cfg_t load_cfg(servo_load_kind_t kind)
{
    servo_run_cfg_t c = cfg_of(SERVO_RUN_LOAD);
    c.angle = (servo_run_angle_t){ 0 };
    c.profile.min_us = 800u;
    c.profile.max_us = 2200u;
    c.load = (uint8_t)kind;
    if (kind == SERVO_LOAD_FREE) {
        c.load_us[0] = 1250u;
        c.load_us[1] = 1750u;
    }
    return c;
}

/** @brief In force, the hold completed, its steps under way.
 *  @param kind a servo_load_kind_t */
static void held(servo_load_kind_t kind)
{
    caller_up();
    const servo_run_cfg_t c = load_cfg(kind);
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    CHECK(servo_run_load() != NULL || !servo_screen_limit_running());
    ra_ms(200u);
    CHECK_EQ(hl_refusals(true), 0);
    hl_press(false);
    ra_ms(1900u);
    CHECK_EQ(ra.arms, 0u);              /* nothing before the 2s */
    ra_ms(200u);
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_GO);
}

/** @brief On to a phase of the run, 120s at most.
 *  @param ph it  @return whether it came */
static bool until(servo_limrun_phase_t ph)
{
    for (int i = 0; i < 12000; ++i) {
        if (servo_screen_limit_running()
            && servo_screen_limit_phase() == (int)ph) {
            return true;
        }
        ra_ms(10u);
    }
    return false;
}

TEST_CASE(both_runs_give_their_curves_and_switch_everything_off)
{
    static servo_load_curve_t curve[2];
    for (int k = 0; k < 2; ++k) {
        held(k == 0 ? SERVO_LOAD_FREE : SERVO_LOAD_LOADED);
        CHECK(until(SERVO_LIMRUN_PH_SWEEP));
        CHECK(!servo_run_load()->whole);
        ra_ms(6000u);
        servo_run_status_t st;
        servo_run_status(&st);
        CHECK_EQ(st.kind, SERVO_RUN_LOAD);
        CHECK_EQ(st.state, SERVO_RUN_ST_RUNNING);
        CHECK_STR_EQ(st.phase, ui_servo_str(SERVO_STR_L_PH_SWEEP));
        CHECK(st.step >= 1u && st.step <= 6u);
        CHECK_EQ(st.steps, 6);
        CHECK(!st.no_angles);
        to_done();
        all_off();
        CHECK_EQ(ra.opens_csv, 1u);
        CHECK_EQ(ra.opens_txt, 0u);
        CHECK_EQ(ra.ends, 1u);
        CHECK_EQ(ra.len, 0u);           /* no report */
        CHECK_EQ(ra.prefix, (int)LOG_PREFIX_LOADR);
        CHECK(strstr(ra.csv_last, k == 0 ? ";FREE;6;FALLING;"
                                         : ";LOADED;6;FALLING;") != NULL);
        log_test_files_t f;
        memset(&f, 0, sizeof(f));
        f.state = 1;
        snprintf(f.name, sizeof(f.name), "load run_004.csv");
        snprintf(f.dir, sizeof(f.dir), "Servos/KST_X10-0000A");
        servo_screen_test_files_at(&f, false);
        servo_run_result_t r;
        CHECK(servo_run_result(&r));
        CHECK_EQ(r.verdict, SERVO_RUN_V_FOUND);
        CHECK_EQ(r.code, SERVO_RUN_C_NONE);
        CHECK_STR_EQ(r.why, "");
        CHECK_EQ(r.files, SERVO_RUN_F_WRITTEN);
        CHECK_STR_EQ(r.csv, "load run_004.csv");
        CHECK_STR_EQ(r.txt, "");
        CHECK(r.ident.known);
        CHECK(!r.held.on);              /* nothing written */
        CHECK_EQ(r.values.ends, k == 1);
        REQUIRE_ALLOC(servo_run_load());
        curve[k] = *servo_run_load();
        CHECK(curve[k].whole && curve[k].key.read);
        CHECK_EQ(curve[k].key.port, 1);
        CHECK_EQ(curve[k].key.frame_hz, 50);
        given_back();
        CHECK(servo_run_load() == NULL);
        CHECK(run_probe_limit_idle());  /* LIMIT RUN's page shows no end */
    }
    servo_load_result_t r;
    servo_load_compare(&curve[1], &curve[0], &r);
    CHECK_EQ(r.is, SERVO_LOAD_IS_SMALL);    /* the rig's servo has no load */
    CHECK_EQ(r.from_us, 1350);
    CHECK_EQ(r.to_us, 1650);
}

/** @brief The run over by a person: every output off, no whole curve.
 *  @param rows it had begun to sweep */
static void stopped(bool rows)
{
    to_done();
    all_off();
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    CHECK_EQ(r.verdict, SERVO_RUN_V_STOPPED);
    CHECK_EQ(r.code, SERVO_RUN_C_STOP);
    CHECK_EQ(ra.opens_csv, rows ? 1u : 0u);
    CHECK_EQ(ra.opens_txt, 0u);
    if (!rows) {
        CHECK_EQ(r.files, SERVO_RUN_F_NONE);
    }
    CHECK(servo_run_load() != NULL && !servo_run_load()->whole);
    given_back();
}

TEST_CASE(a_stop_ends_it_on_the_press_in_every_phase)
{
    static const servo_limrun_phase_t k_ph[] = {
        SERVO_LIMRUN_PH_SAFE, SERVO_LIMRUN_PH_CONNECT, SERVO_LIMRUN_PH_LEAVE,
        SERVO_LIMRUN_PH_ARM, SERVO_LIMRUN_PH_SEARCH, SERVO_LIMRUN_PH_SWEEP,
    };
    for (size_t i = 0; i < sizeof(k_ph) / sizeof(k_ph[0]); ++i) {
        held(SERVO_LOAD_LOADED);
        CHECK(until(k_ph[i]));
        CHECK(servo_run_stop());
        CHECK(!servo_screen_limit_running());
        stopped(false);
    }
    held(SERVO_LOAD_LOADED);
    CHECK(until(SERVO_LIMRUN_PH_SWEEP));
    ra_ms(5000u);
    CHECK(servo_run_stop());
    CHECK(!servo_screen_limit_running());
    stopped(true);
    /* In the steps of its start no run begins. */
    held(SERVO_LOAD_FREE);
    CHECK_EQ(hl_state(), SERVO_RUN_ST_STEPS);
    CHECK(servo_run_stop());
    ra_ms(3000u);
    CHECK(!servo_screen_limit_running());
    all_off();
    given_back();
}

TEST_CASE(an_error_in_the_sweep_switches_everything_off)
{
    for (int k = 0; k < 3; ++k) {
        held(SERVO_LOAD_FREE);
        CHECK(until(SERVO_LIMRUN_PH_SWEEP));
        ra_ms(4000u);
        servo_run_code_t want = SERVO_RUN_C_METER_STALE;
        if (k == 0) {
            ra.win_end = g_rig.ms + 10000000u;
        } else if (k == 1) {
            ra.fixed = true;
            ra.fixed_a = 3.1f;
            want = SERVO_RUN_C_CURRENT;
        } else {
            ra.fixed = true;
            ra.fixed_a = 1.2f;
            want = SERVO_RUN_C_STALL;
        }
        to_done();
        all_off();
        servo_run_result_t r;
        CHECK(servo_run_result(&r));
        CHECK_EQ(r.verdict, SERVO_RUN_V_ABORTED);
        CHECK_EQ(r.code, want);
        CHECK(!servo_run_load()->whole);
        ra.fixed = false;
        given_back();
    }
}

TEST_CASE(a_range_too_narrow_has_a_reason_of_its_own)
{
    caller_up();
    servo_run_cfg_t c = load_cfg(SERVO_LOAD_FREE);
    c.load_us[0] = 1450u;
    c.load_us[1] = 1550u;
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    ra_ms(200u);
    hl_press(false);
    ra_ms(2100u);
    hl_lift();
    to_done();
    all_off();
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    CHECK_EQ(r.verdict, SERVO_RUN_V_FAIL);
    CHECK_EQ(r.code, SERVO_RUN_C_NARROW);
    CHECK_STR_EQ(r.why, ui_servo_str(SERVO_STR_L_WHY_NARROW));
    CHECK_EQ(r.files, SERVO_RUN_F_NONE);
    given_back();
}

/** @brief @p e for load_cfg(@p kind) with @p edit done to it, and no run
 *         begun. */
#define REFUSED(kind, edit, e)                                              \
    do {                                                                    \
        servo_run_cfg_t c = load_cfg(kind);                                 \
        edit;                                                               \
        CHECK_EQ(servo_run_configure(&c), (e));                             \
        CHECK(!servo_run_own());                                            \
    } while (0)

TEST_CASE(what_is_no_load_run_is_refused)
{
    caller_up();
    const servo_load_kind_t F = SERVO_LOAD_FREE, L = SERVO_LOAD_LOADED;
    REFUSED(F, c.load = 0u, SERVO_RUN_CFG_LOAD);
    REFUSED(F, c.load = (uint8_t)SERVO_LOAD_KINDS, SERVO_RUN_CFG_LOAD);
    REFUSED(F, c.load_us[0] = 1750u, SERVO_RUN_CFG_LOAD);
    REFUSED(F, c.load_us[1] = 0u, SERVO_RUN_CFG_LOAD);
    REFUSED(L, c.load_us[1] = 1700u, SERVO_RUN_CFG_LOAD);
    REFUSED(L, (c.profile.min_us = 700u, c.profile.max_us = 2201u),
            SERVO_RUN_CFG_LOAD);
    /* LIMIT RUN takes none of it. */
    REFUSED(L, c.kind = SERVO_RUN_LIMIT, SERVO_RUN_CFG_LOAD);
    REFUSED(F, (c.kind = SERVO_RUN_LIMIT, c.load = 0u), SERVO_RUN_CFG_LOAD);
    /* And a LOAD RUN nothing of LIMIT RUN's. */
    REFUSED(L, c.program = true, SERVO_RUN_CFG_MODE);
    REFUSED(L, c.set_pulses = true, SERVO_RUN_CFG_MODE);
    REFUSED(L, c.ask_move = true, SERVO_RUN_CFG_ASK);
    REFUSED(L, c.compare = true, SERVO_RUN_CFG_ASK);
    REFUSED(L, c.supply_mv = 6000u, SERVO_RUN_CFG_SUPPLY);
    REFUSED(L, c.angle = cfg_of(SERVO_RUN_LIMIT).angle, SERVO_RUN_CFG_ANGLE);
    REFUSED(L, c.fine_sign = (uint8_t)SERVO_FINE_SIGN_PULSE,
            SERVO_RUN_CFG_FINE);
    /* The bench's own range counts where the run brings none. */
    servo_run_cfg_t c = load_cfg(L);
    c.profile = (servo_run_profile_t){ 0 };
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    CHECK_EQ(ra.arms, 0u);
    given_back_from(true);
}

int main(void)
{
    RUN(both_runs_give_their_curves_and_switch_everything_off);
    RUN(a_stop_ends_it_on_the_press_in_every_phase);
    RUN(an_error_in_the_sweep_switches_everything_off);
    RUN(a_range_too_narrow_has_a_reason_of_its_own);
    RUN(what_is_no_load_run_is_refused);
    return test_summary("servo_run_load");
}
