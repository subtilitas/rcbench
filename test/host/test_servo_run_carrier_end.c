/**
 * @file test_servo_run_carrier_end.c
 * @brief STOP RUN at any moment of a run of servo_run.h's on the rbmod
 *        carrier's PROG PORT 1 (servo_run_carrier_rig.h).
 *
 * The failures this is about: a stop inside the programmer's session after
 * which the port switches the 5V on again and holds the port, so that the
 * configuration never comes back and every later ARM is refused.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "servo_run_carrier_rig.h"

/* STOP RUN on a 100ms grid over the read session, whose CONNECT cycles the
 * 5V: off for good each time. */
TEST_CASE(a_stop_anywhere_in_the_session_switches_the_5v_off_for_good)
{
    for (int kind = 0; kind < 2; ++kind) {
        CHECK(started((servo_run_kind_t)kind));
        p5_ms(1u);
        for (unsigned at = 0u; at <= 3500u; at += 100u) {
            if (!branch()) {
                p5_ms(100u);
                continue;
            }
            if (!servo_run_stop()) {
                T_FAIL("kind %d: over at %ums", kind, at);
            }
            CHECK(hl_state() != SERVO_RUN_ST_DONE || !prog_reg_servo_holds());
            off_for_good((servo_run_kind_t)kind, at);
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

/* The same over whole runs that write the servo, each phase of the
 * programmer's later sessions too: a write under way finishes. */
TEST_CASE(a_stop_anywhere_in_a_run_that_writes_switches_the_5v_off_for_good)
{
    CHECK(started(SERVO_RUN_RAUTO));
    p5_ms(3601u);
    unsigned step;
    for (unsigned at = 3600u; at < 90000u; at += step) {
        step = at < 40000u ? 700u : 1900u;
        if (hl_state() != SERVO_RUN_ST_RUNNING) {
            break;                          /* past the run's end */
        }
        if (!branch()) {
            p5_ms(step);
            continue;
        }
        CHECK(servo_run_stop());
        off_for_good(SERVO_RUN_RAUTO, at);
        p5_done();
        CHECK(started(SERVO_RUN_RAUTO));
        branch_end();
    }
    (void)servo_run_stop();
    p5_ms(10000u);
    servo_run_release();
    p5_ms(1000u);
    p5_done();
}

int main(void)
{
    ra_framed = true;
    RUN(a_stop_anywhere_in_the_session_switches_the_5v_off_for_good);
    RUN(a_stop_anywhere_in_a_run_that_writes_switches_the_5v_off_for_good);
    return test_summary("servo_run_carrier_end");
}
