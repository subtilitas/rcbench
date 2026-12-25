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

/* PROG 5V OFF pressed at any time of a run in which no port holds the 5V,
 * the 1 to 2s before a session's CONNECT among them: the run ends by it and
 * its CONNECT does not switch the 5V on again.  While a port holds it the
 * button is locked. */
TEST_CASE(a_5v_off_pressed_before_a_runs_connect_ends_the_run)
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
            prog5v_box_t box;
            prog5v_box_init(&box, (gfx_rect_t){ 0, 0, 300, 120 },
                            PROG5V_BY_SUPPLY);
            if (prog5v_box_stops() && prog5v_box_press(&box)) {
                p5_ms(1000u);
                CHECK(!g_p5_page.drive);
                servo_run_result_t r;
                CHECK(servo_run_result(&r));
                /* Or the run had its result as it was pressed. */
                CHECK(r.code == SERVO_RUN_C_SUPPLY_OFF
                      || (r.code == SERVO_RUN_C_NONE
                          && r.verdict != SERVO_RUN_V_ABORTED));
                off_for_good((servo_run_kind_t)kind, at);
                p5_done();
                CHECK(started((servo_run_kind_t)kind));
            }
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
    RUN(a_5v_off_pressed_before_a_runs_connect_ends_the_run);
    RUN(the_panels_stop_anywhere_in_a_run_gives_the_port_back);
    return test_summary("servo_run_carrier_stop");
}
