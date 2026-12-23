/**
 * @file test_servo_run_carrier.c
 * @brief servo_run.h on the rbmod carrier's PROG PORT 1 from SAFE with
 *        PORT PWM and the ports' 5V off, called without a SERVO screen
 *        (servo_run_carrier_rig.h): a SERVO screen
 *        entered, a release and a stop in the start's steps.
 *
 * The failures this is about: the 5V on or the port held after an end;
 * what the start's steps switch on kept as the person's own.  STOP RUN and
 * the panel's STOP: test_servo_run_carrier_end.c and
 * test_servo_run_carrier_stop.c.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "servo_run_carrier_rig.h"

/* STOP RUN on RUDDER AUTO's own screen and on LIMIT RUN's, and another
 * SERVO screen 100ms later: no screen of SERVO takes the OFF back. */
TEST_CASE(a_servo_screen_entered_after_stop_run_keeps_the_5v_off)
{
    for (int kind = 0; kind < 2; ++kind) {
        for (unsigned at = 0u; at <= 2600u; at += 200u) {
            p5_bench(kind == 0 ? SCREEN_SERVO_RAUTO : SCREEN_SERVO_LIMRUN);
            const int x = kind == 0 ? SV_RA_START_X : SV_HOLD_X;
            const int y = kind == 0 ? SV_RA_START_Y : SV_HOLD_Y;
            ev(x, y, TOUCH_EVENT_DOWN, 1);
            p5_ms(2060u);
            ev(x, y, TOUCH_EVENT_UP, 1);
            for (int i = 0; i < 200 && !servo_screen_rauto_running()
                            && !servo_screen_limit_running(); ++i) {
                p5_ms(20u);
            }
            CHECK(servo_screen_rauto_running()
                  || servo_screen_limit_running());
            p5_ms(at + 1u);
            ev(x, y, TOUCH_EVENT_DOWN, 1);
            CHECK(!servo_screen_rauto_running()
                  && !servo_screen_limit_running());
            ev(x, y, TOUCH_EVENT_UP, 1);
            p5_ms(100u);
            p5_goto(SCREEN_SERVO_LIVE);
            p5_ms(10000u);
            if (g_p5_page.drive
                || kst_port_state(&g_rig.port) != LINK_KST_PWM) {
                T_FAIL("kind %d stopped at %ums: 5V %d, port %d", kind, at,
                       g_p5_page.drive, (int)kst_port_state(&g_rig.port));
            }
            CHECK(!ra.armed);
            p5_done();
        }
    }
}

/* A SERVO screen entered in the caller's place, on a 100ms grid over the
 * read session and in the run after it: 10s later the ports' 5V off, the port in
 * PWM and the person's values back. */
TEST_CASE(a_servo_screen_entered_in_a_run_leaves_the_5v_off)
{
    for (int kind = 0; kind < 2; ++kind) {
        CHECK(started((servo_run_kind_t)kind));
        p5_ms(1u);
        uint32_t step;
        for (uint32_t at = 0u; at <= 9000u; at += step) {
            step = at < 4000u ? 100u : 500u;
            if (!branch()) {
                p5_ms(step);
                continue;
            }
            p5_goto(SCREEN_SERVO_LIVE);
            p5_ms(10000u);
            if (g_p5_page.drive || kst_prog_state(M) != KST_PROG_PWM
                || servo_run_own()) {
                T_FAIL("kind %d entered at %ums: supply %d, port %d, own %d",
                       kind, (unsigned)at, g_p5_page.drive,
                       (int)kst_prog_state(M), servo_run_own());
            }
            run_probe_t is;
            run_probe(&is);
            is.fn = person.fn;
            CHECK(run_probe_same(&person, &is));
            p5_done();
            CHECK(started((servo_run_kind_t)kind));
            branch_end();
        }
        (void)servo_run_stop();
        p5_ms(10000u);
        servo_run_release();
        p5_ms(1000u);
        p5_done();
    }
}

/* After a run that ended by itself, whose supply stays on for the next one:
 * the release switches the 5V off, by a SERVO screen entered too. */
TEST_CASE(a_release_after_a_finished_run_switches_the_5v_off)
{
    for (int i = 0; i < 2; ++i) {
        CHECK(started(SERVO_RUN_LIMIT));
        for (int k = 0; k < 6000 && hl_state() != SERVO_RUN_ST_DONE; ++k) {
            p5_ms(100u);
        }
        servo_run_result_t r;
        CHECK(servo_run_result(&r));
        CHECK(r.verdict == SERVO_RUN_V_FOUND || r.verdict == SERVO_RUN_V_FREE);
        CHECK(g_p5_page.drive);
        if (i == 0) {
            servo_run_release();
        } else {
            p5_goto(SCREEN_SERVO_LIVE);
        }
        p5_ms(1000u);
        CHECK(!servo_run_own());
        CHECK(!g_p5_page.drive);
        p5_done();
    }
}

/* STOP while the start's steps wait for the 5V's read-back: the steps are
 * over on the press, no ARM and no run follow, the 5V is off, and PORT PWM,
 * which the steps switched on, is as the person has it. */
TEST_CASE(a_stop_in_the_steps_ends_them_on_the_press)
{
    for (int kind = 0; kind < 2; ++kind) {
        in_force((servo_run_kind_t)kind);
        hl_press(false);
        for (int i = 0; i < 300 && hl_state() != SERVO_RUN_ST_STEPS; ++i) {
            p5_ms(10u);
        }
        hl_lift();
        CHECK_EQ(hl_state(), SERVO_RUN_ST_STEPS);
        CHECK(settings_get_bool(SET_SERVO_PORT_PWM));
        CHECK(servo_run_stop());
        CHECK(hl_state() != SERVO_RUN_ST_STEPS);
        servo_run_result_t r;
        CHECK(servo_run_result(&r));
        CHECK_EQ(r.verdict, SERVO_RUN_V_STOPPED);
        CHECK_EQ(r.code, SERVO_RUN_C_STOP);
        p5_ms(3000u);
        CHECK_EQ(ra.arms, 0u);
        CHECK(!g_p5_page.drive);
        servo_run_release();
        p5_ms(500u);
        CHECK(!settings_get_bool(SET_SERVO_PORT_PWM));
        run_probe_t is;
        run_probe(&is);
        CHECK(run_probe_same(&person, &is));
        p5_done();
    }
}

int main(void)
{
    RUN(a_servo_screen_entered_after_stop_run_keeps_the_5v_off);
    RUN(a_servo_screen_entered_in_a_run_leaves_the_5v_off);
    RUN(a_release_after_a_finished_run_switches_the_5v_off);
    RUN(a_stop_in_the_steps_ends_them_on_the_press);
    return test_summary("servo_run_carrier");
}
