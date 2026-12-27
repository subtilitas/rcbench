/**
 * @file test_servo_run_node_end.c
 * @brief STOP RUN and another SERVO screen at any moment of a run of
 *        servo_run.h's on a servo node port (servo_run_node_rig.h).
 *
 * The failures this is about: a pulse left on the pin; the node's rail on;
 * a port the node does not give back; a start refused after it.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "link_pages_kst.h"
#include "servo_run_node_rig.h"

/* STOP RUN on a 100ms grid over the read session: 10s later the pin is
 * quiet, the node's port back in PWM, and the next configuration is
 * taken. */
TEST_CASE(a_stop_anywhere_in_the_session_gives_the_node_port_back)
{
    for (int kind = 0; kind < 2; ++kind) {
        CHECK(started((servo_run_kind_t)kind, 6u));
        run_for(10u);
        for (uint32_t at = 0u; at <= 3500u; at += 100u) {
            if (!branch()) {
                run_for(100u);
                continue;
            }
            CHECK(servo_run_stop());
            run_for(10000u);
            if (kst_port_state(&run.page) != LINK_KST_PWM
                || (v.f.flags & RCNODE_SF_RAIL) != 0u
                || hl_state() != SERVO_RUN_ST_DONE) {
                T_FAIL("kind %d stopped at %ums: port %d, rail %d, state %d",
                       kind, (unsigned)at, (int)kst_port_state(&run.page),
                       (v.f.flags & RCNODE_SF_RAIL) != 0u, (int)hl_state());
            }
            quiet(6u);
            given_back();
            const servo_run_cfg_t c = cfg_of((servo_run_kind_t)kind, 6u);
            CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
            given_back();
            CHECK(started((servo_run_kind_t)kind, 6u));
            branch_end();
        }
        (void)servo_run_stop();
        run_for(10000u);
        given_back();
    }
}

/* A SERVO screen entered in the caller's place, on a 100ms grid over the
 * read session and in the run after it: 10s later the node's rail off, the port in
 * PWM and the person's values back. */
TEST_CASE(a_servo_screen_entered_in_a_run_gives_the_node_port_back)
{
    for (int kind = 0; kind < 2; ++kind) {
        CHECK(started((servo_run_kind_t)kind, 6u));
        run_for(10u);
        uint32_t step;
        for (uint32_t at = 0u; at <= 9000u; at += step) {
            step = at < 4000u ? 100u : 500u;
            if (!branch()) {
                run_for(step);
                continue;
            }
            scr = servo_fn_screen(SERVO_FN_LIVE);
            scr->enter();
            run_for(10000u);
            if ((v.f.flags & RCNODE_SF_RAIL) != 0u
                || kst_port_state(&run.page) != LINK_KST_PWM
                || servo_run_own()) {
                T_FAIL("kind %d entered at %ums: supply %d, port %d, own %d",
                       kind, (unsigned)at, (v.f.flags & RCNODE_SF_RAIL) != 0u,
                       (int)kst_prog_state(kst_panel_model()), servo_run_own());
            }
            run_probe_t is;
            run_probe(&is);
            is.fn = person.fn;
            CHECK(run_probe_same(&person, &is));
            quiet(6u);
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
    RUN(a_stop_anywhere_in_the_session_gives_the_node_port_back);
    RUN(a_servo_screen_entered_in_a_run_gives_the_node_port_back);
    return test_summary("servo_run_node_end");
}
