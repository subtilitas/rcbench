/**
 * @file test_servo_run_stop.c
 * @brief servo_run.h with RUDDER AUTO and LIMIT RUN on the bench's own
 *        port: the panel's STOP at any moment of a run that writes the
 *        servo (servo_run_bench_rig.h).
 *
 * The failures this is about: an output on under STOP; a port the programmer
 * holds after it is lifted; a start refused after it.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "servo_run_bench_rig.h"

/* The panel's STOP, latched for 3s or 15s and lifted, on a grid over a run
 * that writes: the PD mini off, the port given back once it is lifted, the
 * next configuration taken. */
TEST_CASE(the_panels_stop_anywhere_in_a_run_gives_the_port_back)
{
    to_program = true;
    for (int kind = 0; kind < 2; ++kind) {
        CHECK(started((servo_run_kind_t)kind));
        ra_ms(1u);
        uint32_t step;
        for (uint32_t at = 0u; at < 60000u; at += step) {
            step = at < 3600u ? 100u : 700u;
            if (hl_state() != SERVO_RUN_ST_RUNNING) {
                break;                      /* past the run's end */
            }
            if (!branch()) {
                ra_ms(step);
                continue;
            }
            rig_stop(true);
            servo_screen_cancel_arm();
            ra_ms((at / 100u) % 2u == 0u ? 3000u : 15000u);
            CHECK(!g_rig.sup_on);
            CHECK(!ra.armed);
            rig_stop(false);
            ra_ms(8000u);
            if (kst_prog_state(M) != KST_PROG_PWM || g_rig.sup_on) {
                T_FAIL("kind %d stopped at %ums: programmer %d, supply %d",
                       kind, (unsigned)at, (int)kst_prog_state(M),
                       g_rig.sup_on);
            }
            CHECK_EQ(hl_state(), SERVO_RUN_ST_DONE);
            given_back();
            CHECK(started((servo_run_kind_t)kind));
            branch_end();
        }
        (void)servo_run_stop();
        ra_ms(10000u);
        given_back();
    }
    to_program = false;
}

int main(void)
{
    ra_framed = true;
    RUN(the_panels_stop_anywhere_in_a_run_gives_the_port_back);
    return test_summary("servo_run_stop");
}
