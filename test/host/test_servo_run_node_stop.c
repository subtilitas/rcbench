/**
 * @file test_servo_run_node_stop.c
 * @brief The panel's STOP at any moment of a run of servo_run.h's on a
 *        servo node port (servo_run_node_rig.h).
 *
 * The failures this is about: a pulse left on the pin; the node's rail on;
 * a port the node does not give back; a start refused after it.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "servo_run_node_rig.h"

/* The panel's STOP, latched for 3s and lifted, on a grid over the run: the
 * node's port is given back and the pin stays quiet. */
TEST_CASE(the_panels_stop_anywhere_in_a_run_gives_the_node_port_back)
{
    for (int kind = 0; kind < 2; ++kind) {
        CHECK(started((servo_run_kind_t)kind, 6u));
        run_for(10u);
        uint32_t step;
        for (uint32_t at = 0u; at < 40000u; at += step) {
            step = at < 3600u ? 200u : 900u;
            if (hl_state() != SERVO_RUN_ST_RUNNING) {
                break;                      /* past the run's end */
            }
            if (!branch()) {
                run_for(step);
                continue;
            }
            run_stop(true);
            run_for(3000u);
            run_stop(false);
            run_for(10000u);
            if (kst_port_state(&run.page) != LINK_KST_PWM) {
                T_FAIL("kind %d stopped at %ums: port %d, model %d", kind,
                       (unsigned)at, (int)kst_port_state(&run.page),
                       (int)kst_prog_state(kst_panel_model()));
            }
            quiet(6u);
            given_back();
            CHECK(started((servo_run_kind_t)kind, 6u));
            branch_end();
        }
        (void)servo_run_stop();
        run_for(10000u);
        given_back();
    }
}

int main(void)
{
    RUN(the_panels_stop_anywhere_in_a_run_gives_the_node_port_back);
    return test_summary("servo_run_node_stop");
}
