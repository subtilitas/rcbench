/**
 * @file test_servo_run_carrier_stop.c
 * @brief The panel's STOP at any moment of a run of servo_run.h's on the
 *        rbmod carrier's PROG PORT 1 (servo_run_carrier_rig.h).
 *
 * The failures this is about: a stop inside the programmer's session after
 * which the port switches the 5V on again and holds the port, so that the
 * configuration never comes back and every later ARM is refused.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "servo_run_carrier_rig.h"

/* The panel's STOP, latched for 3s and lifted, on the same grid and in a
 * run that writes, where it refuses the run's LEAVE: the port is given back
 * once it is lifted, and nothing comes on. */
TEST_CASE(the_panels_stop_anywhere_in_a_run_gives_the_port_back)
{
    for (int kind = 0; kind < 2; ++kind) {
        CHECK(started((servo_run_kind_t)kind));
        p5_ms(1u);
        unsigned step;
        for (unsigned at = 0u; at < 60000u; at += step) {
            step = at < 3600u ? 100u : 700u;
            if (hl_state() != SERVO_RUN_ST_RUNNING) {
                break;                      /* past the run's end */
            }
            if (!branch()) {
                p5_ms(step);
                continue;
            }
            p5_stop(true);
            p5_ms(3000u);
            CHECK(!g_p5_page.drive);
            CHECK(!ra.armed);
            p5_stop(false);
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

int main(void)
{
    ra_framed = true;
    RUN(the_panels_stop_anywhere_in_a_run_gives_the_port_back);
    return test_summary("servo_run_carrier_stop");
}
