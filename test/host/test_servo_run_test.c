/**
 * @file test_servo_run_test.c
 * @brief servo_run.h with TEST on the bench's own outputs, called without a
 *        SERVO screen (servo_bench_rig.h, servo_run_rig.h).
 *
 * The failures this is about: a step past 6.0V without the hold on a
 * warning that names it; a TEST that goes on, or leaves the supply on,
 * after a STOP, SAFE, an error or a lost link in any of its phases; the
 * person's steps and limits changed.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_bench_rig.h"
#include "servo_run_rig.h"

#include "servo_active.h"

/** @brief The person's values before the configuration. */
static run_probe_t person;

/** @brief The bench SAFE on the INA3221, the person's values marked, the
 *         caller in front. */
static void caller_up(void)
{
    bench_on_ina();
    servo_screen_set_link(true);
    settings_set(SET_LOG_USER, 1.0f);
    settings_set(SET_SERVO_BROWNOUT, 1.0f);
    go(SERVO_FN_HUB);
    run_probe_mark();
    CHECK(servo_active_set("OWN_ONE-00001", SERVO_ACTIVE_PICK, false));
    servo_screen_set_armed(false);
    bench_frames(200u);
    scr->leave();
    bench_frames(200u);
    hl_fresh();
    scr = &hl_screen;
    bench.disarms = bench.arms = bench.ends = 0u;
    bench.set_v_max = 0.0f;
    run_probe(&person);
}

/** @brief A TEST of one step at @p mv. */
static servo_run_cfg_t cfg_at(uint16_t mv)
{
    servo_run_cfg_t c;
    memset(&c, 0, sizeof(c));
    c.kind = SERVO_RUN_TEST;
    snprintf(c.servo_id, sizeof(c.servo_id), "DS3218-0000B");
    c.supply_mv = mv;
    c.hv = mv > 6000u;
    c.profile = (servo_run_profile_t){ true, 0u, 1050u, 1500u, 1950u, 50u };
    return c;
}

/** @brief A TEST at @p mv in force.  */
static void in_force(uint16_t mv)
{
    caller_up();
    const servo_run_cfg_t c = cfg_at(mv);
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    bench_frames(300u);
    CHECK_EQ(hl_refusals(true), 0);
}

/** @brief The caller's whole hold.  @param hv it stands on a warning */
static void hold_it(bool hv)
{
    hl_press(hv);
    bench_frames(2100u);
    hl_lift();
}

/** @brief A TEST at @p mv started; whether it goes. */
static bool started(uint16_t mv)
{
    in_force(mv);
    hold_it(mv > 6000u);
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    for (int i = 0; i < 100 && hl_state() == SERVO_RUN_ST_STEPS; ++i) {
        bench_frames(20u);
    }
    return hl_state() == SERVO_RUN_ST_RUNNING;
}

/** @brief Everything off, the person's values back. */
static void given_back(void)
{
    servo_run_release();
    for (int i = 0; i < 200 && servo_run_own(); ++i) {
        bench_frames(40u);
    }
    CHECK(!servo_run_own());
    run_probe_t is;
    run_probe(&is);
    CHECK(run_probe_same(&person, &is));
    CHECK(!bench.out);
    CHECK(!servo_screen_testing());
    CHECK(!run_probe_armed());
}

/* TEST at one step without the brown-out walk, the person having two steps
 * and the walk on: to its verdict and its files, one ARM and one step's
 * voltage. */
TEST_CASE(a_caller_without_a_screen_runs_test_to_its_files)
{
    CHECK(started(4800u));
    servo_run_status_t st;
    servo_run_status(&st);
    CHECK_EQ(st.kind, SERVO_RUN_TEST);
    CHECK_EQ(st.steps, 1u);
    CHECK(st.phase[0] != '\0');
    CHECK(!settings_get_bool(SET_SERVO_BROWNOUT));
    for (int i = 0; i < 6000 && hl_state() != SERVO_RUN_ST_DONE; ++i) {
        bench_frames(100u);
    }
    CHECK_EQ(hl_state(), SERVO_RUN_ST_DONE);
    servo_screen_test_files(7, true);
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    CHECK_EQ(r.verdict, SERVO_RUN_V_PASS);
    CHECK_STR_EQ(r.why, "");
    CHECK_EQ(r.files, SERVO_RUN_F_WRITTEN);
    CHECK_STR_EQ(r.csv, "ATEST007.CSV");
    CHECK_STR_EQ(r.txt, "ATEST007.TXT");
    CHECK(r.dir[0] != '\0');
    CHECK_EQ(bench.arms, 1u);
    CHECK_EQ(bench.ends, 1u);
    CHECK(bench.set_v_max < 4.9f);
    CHECK(strstr(bench.report, "DS3218-0000B") != NULL);
    given_back();
}

/* A step past 6.0V: the hold on the caller's plain button starts nothing,
 * the one on its warning does. */
TEST_CASE(a_step_past_6v_needs_the_hold_on_the_warning)
{
    in_force(7400u);
    hold_it(false);
    CHECK_EQ(hl_got, SERVO_RUN_NO_HV);
    bench_frames(1000u);
    CHECK_EQ(bench.arms, 0u);
    CHECK(!bench.out);
    CHECK_EQ(hl_state(), SERVO_RUN_ST_IDLE);
    hold_it(true);
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    bench_frames(1000u);
    CHECK_EQ(hl_state(), SERVO_RUN_ST_RUNNING);
    given_back();
    /* HV SERVO off again: the person's own hold is not past 6.0V. */
    CHECK_EQ(bench.arms, 1u);
}

/* No start without the hold, and none refused halfway: the bench stays
 * SAFE. */
TEST_CASE(no_test_starts_without_a_completed_hold)
{
    in_force(6000u);
    bench_frames(3000u);
    CHECK_EQ(servo_run_start(&hl_hold), SERVO_RUN_NO_HOLD);
    hl_press(false);
    bench_frames(1900u);
    CHECK_EQ(servo_run_start(&hl_hold), SERVO_RUN_NO_HOLD);
    hl_lift();
    bench_frames(500u);
    CHECK_EQ(bench.arms, 0u);
    CHECK(!bench.out);
    /* The supply gone: refused with its reason. */
    bench.online = false;
    bench_frames(1000u);
    CHECK(hl_refusals(false) >= 1);
    hold_it(false);
    CHECK_EQ(hl_got, SERVO_RUN_REFUSED);
    CHECK_EQ(bench.arms, 0u);
    given_back();
}

/* A second start and a second configuration while TEST runs: refused, and
 * the run goes on. */
TEST_CASE(a_second_start_while_test_runs_is_refused)
{
    CHECK(started(6000u));
    servo_run_cfg_t c = cfg_at(4800u);
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_BUSY);
    servo_run_why_t w;
    CHECK_EQ(servo_run_blocked(&w, 1u), 1u);
    CHECK_STR_EQ(w.why, ui_servo_str(SERVO_STR_START_TEST_RUNS));
    hold_it(false);
    CHECK_EQ(hl_got, SERVO_RUN_BUSY);
    CHECK(servo_screen_testing());
    CHECK_EQ(bench.arms, 1u);
    given_back();
}

/* TEST's own hold on its screen, its start refused as the hold noted is
 * another one: the press is spent and nothing is switched. */
TEST_CASE(a_hold_whose_start_is_refused_leaves_no_press)
{
    bench_on_ina();
    servo_screen_set_link(true);
    servo_screen_set_armed(false);
    open_test();
    bench_frames(100u);
    bench.arms = 0u;
    ev(START_X, START_Y, TOUCH_EVENT_DOWN, 1);
    bench_frames(500u);
    CHECK(run_probe_pressed());
    ui_hold_t other;
    memset(&other, 0, sizeof(other));
    servo_run_press(&other, TX_HOLD_HINT_TEST, false);
    bench_frames(1700u);
    CHECK(!servo_screen_testing());
    CHECK(!run_probe_pressed());
    CHECK_EQ(bench.arms, 0u);
    ev(START_X, START_Y, TOUCH_EVENT_UP, 1);
}

/** @brief What goes wrong. */
typedef enum { F_STOP, F_SAFE, F_SUPPLY, F_METER, F_LINK, F_TAP, F_CANCEL,
               F_RELEASE, F_ASLEEP, F_ANGLE, F_COUNT } fault_t;
/** @brief The faults' names. */
static const char *const k_fault[F_COUNT] = {
    "STOP", "SAFE", "supply", "meter", "link", "stop()", "cancel()",
    "release()", "no tick", "angle" };

/** @brief Fault @p f now. */
static void strike(fault_t f)
{
    switch (f) {
    case F_STOP:    servo_screen_cancel_arm(); break;
    case F_SAFE:    servo_screen_set_armed(false); break;
    case F_SUPPLY:  bench.online = false; break;
    case F_METER:   bench.ina = false; break;
    case F_LINK:    servo_screen_set_link(false); break;
    case F_TAP:     CHECK(servo_run_stop()); break;
    case F_CANCEL:  servo_run_cancel(); break;
    case F_RELEASE: servo_run_release(); break;
    case F_ASLEEP:  hl_asleep = true; break;
    default: {
        const servo_test_enc_t none = { .valid = false,
                                        .taken_ms = bench.now };
        bench.enc = false;
        servo_screen_encoder(&none);
        break;
    }
    }
}

/** @brief The phases of a TEST by name, each once.  @return how many */
static int phases(char (*ph)[48], int max)
{
    int n = 0;
    CHECK(started(6000u));
    while (hl_state() == SERVO_RUN_ST_RUNNING) {
        char b[48];
        hl_phase(b, sizeof(b));
        int i = 0;
        while (i < n && strcmp(ph[i], b) != 0) {
            ++i;
        }
        if (i == n && n < max) {
            memcpy(ph[n++], b, sizeof(b));
        }
        bench_frames(20u);
    }
    given_back();
    return n;
}

/* Every fault in every phase: the run over within 2s, the supply off, the
 * bench SAFE, no ARM after it.  A lost angle ends no TEST: it measures
 * without one, to its verdict. */
TEST_CASE(test_ends_safe_from_every_phase)
{
    static char ph[16][48];
    const int n = phases(ph, 16);
    CHECK(n >= 3);
    for (int i = 0; i < n; ++i) {
        for (int f = 0; f < (int)F_COUNT; ++f) {
            CHECK(started(6000u));
            bench.enc = true;
            bench.enc_next = bench.now;
            char b[48] = "";
            for (int k = 0; k < 30000 && hl_state() == SERVO_RUN_ST_RUNNING;
                 ++k) {
                hl_phase(b, sizeof(b));
                if (strcmp(b, ph[i]) == 0) {
                    break;
                }
                bench_frames(20u);
            }
            CHECK_STR_EQ(b, ph[i]);
            strike((fault_t)f);
            if (f == F_ANGLE) {
                for (int k = 0; k < 6000 && servo_screen_testing(); ++k) {
                    bench_frames(100u);
                }
                bench_frames(200u);     /* its OFF taken */
            } else {
                bench_frames(2000u);
            }
            if (servo_screen_testing() || bench.out || bench.arms != 1u) {
                T_FAIL("%s in %s: running %d, supply %d, %u ARMs",
                       k_fault[f], ph[i], servo_screen_testing(), bench.out,
                       bench.arms);
            }
            servo_run_result_t r;
            if (f != F_RELEASE && f != F_ASLEEP && f != F_ANGLE) {
                CHECK(servo_run_result(&r));
                CHECK_EQ(r.verdict, f == F_TAP ? SERVO_RUN_V_STOPPED
                                               : SERVO_RUN_V_ABORTED);
                CHECK(f == F_TAP ? r.code == SERVO_RUN_C_STOP
                                 : r.code >= SERVO_RUN_C_FAULTS);
                CHECK(r.why[0] != '\0');
            }
            hl_asleep = false;
            servo_screen_set_link(true);
            bench.online = true;
            given_back();
        }
    }
}

int main(void)
{
    RUN(a_caller_without_a_screen_runs_test_to_its_files);
    RUN(a_step_past_6v_needs_the_hold_on_the_warning);
    RUN(no_test_starts_without_a_completed_hold);
    RUN(a_second_start_while_test_runs_is_refused);
    RUN(a_hold_whose_start_is_refused_leaves_no_press);
    RUN(test_ends_safe_from_every_phase);
    return test_summary("servo_run_test");
}
