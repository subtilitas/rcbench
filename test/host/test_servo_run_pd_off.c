/**
 * @file test_servo_run_pd_off.c
 * @brief servo_run.h with RUDDER AUTO and LIMIT RUN on the bench's own
 *        port: STOP RUN and another SERVO screen at any moment of the read
 *        session, whose CONNECT cycles the PD mini (servo_run_bench_rig.h).
 *
 * The failures this is about: the PD mini's output on again after the end;
 * a port held; a person's settings changed; a start refused after it.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "servo_run_bench_rig.h"

/* STOP RUN on a 100ms grid over the read session, whose CONNECT cycles the
 * PD mini's output: 10s later it is off, and the next configuration is
 * taken. */
TEST_CASE(a_stop_anywhere_in_the_session_switches_the_pd_mini_off_for_good)
{
    for (int kind = 0; kind < 2; ++kind) {
        CHECK(started((servo_run_kind_t)kind));
        ra_ms(1u);
        for (uint32_t at = 0u; at <= 3500u; at += 100u) {
            if (!branch()) {
                ra_ms(100u);
                continue;
            }
            CHECK(servo_run_stop());
            ra_ms(1000u);
            const unsigned ons = ra.pd_ons;
            ra_ms(9000u);
            if (g_rig.sup_on || ra.pd_ons != ons || ra.armed
                || kst_prog_state(M) != KST_PROG_PWM) {
                T_FAIL("kind %d stopped at %ums: supply %d, armed %d, "
                       "programmer %d", kind, (unsigned)at, g_rig.sup_on,
                       ra.armed, (int)kst_prog_state(M));
            }
            CHECK_EQ(hl_state(), SERVO_RUN_ST_DONE);
            given_back();
            const servo_run_cfg_t c = cfg_of((servo_run_kind_t)kind);
            CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
            given_back();
            CHECK(started((servo_run_kind_t)kind));
            branch_end();
        }
        CHECK(servo_run_stop());
        ra_ms(10000u);
        given_back();
    }
}

/* A SERVO screen entered in the caller's place, on a 100ms grid over the
 * read session and in the run after it: 10s later the PD mini off, the port in
 * PWM and the person's values back. */
TEST_CASE(a_servo_screen_entered_in_a_run_leaves_the_pd_mini_off)
{
    for (int kind = 0; kind < 2; ++kind) {
        CHECK(started((servo_run_kind_t)kind));
        ra_ms(1u);
        uint32_t step;
        for (uint32_t at = 0u; at <= 9000u; at += step) {
            step = at < 4000u ? 100u : 500u;
            if (!branch()) {
                ra_ms(step);
                continue;
            }
            scr = servo_fn_screen(SERVO_FN_LIVE);
            scr->enter();
            ra_ms(10000u);
            if (g_rig.sup_on || kst_prog_state(M) != KST_PROG_PWM
                || servo_run_own()) {
                T_FAIL("kind %d entered at %ums: supply %d, port %d, own %d",
                       kind, (unsigned)at, g_rig.sup_on,
                       (int)kst_prog_state(M), servo_run_own());
            }
            run_probe_t is;
            run_probe(&is);
            is.fn = person.fn;
            CHECK(run_probe_same(&person, &is));
            CHECK(started((servo_run_kind_t)kind));
            branch_end();
        }
        (void)servo_run_stop();
        ra_ms(10000u);
        given_back();
    }
}

int main(void)
{
    RUN(a_stop_anywhere_in_the_session_switches_the_pd_mini_off_for_good);
    RUN(a_servo_screen_entered_in_a_run_leaves_the_pd_mini_off);
    return test_summary("servo_run_pd_off");
}
