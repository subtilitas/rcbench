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

/** @brief RAIL OFF or PORT OFF pressed on the node's own screen: the output
 *         off there, and the count its next frame brings. */
static void node_off(bool rail)
{
    if (rail) {
        v.f.flags &= (uint16_t)~RCNODE_SF_RAIL;
        v.f.port_on = 0u;
    } else {
        v.f.port_on &= (uint16_t)~K_BIT;
    }
    ++v.node_offs;
}

/** @brief Whether the port of the run has its supply. */
static bool node_fed(void)
{
    return (v.f.flags & RCNODE_SF_RAIL) != 0u && (v.f.port_on & K_BIT) != 0u;
}

/** @brief Whether the OFF ended the run, or came as it had its result.
 *  @param r the result */
static bool ended_by_it(const servo_run_result_t *r)
{
    return r->code == SERVO_RUN_C_SUPPLY_OFF
           || (r->code == SERVO_RUN_C_NONE
               && r->verdict != SERVO_RUN_V_ABORTED);
}

/* The same grid with an OFF on the node: the run ends by it, in its
 * session's CONNECT too, and the port has no supply again after it. */
TEST_CASE(the_nodes_own_off_anywhere_in_a_run_ends_it_and_lasts)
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
            node_off(((at / 100u) & 2u) != 0u);
            uint32_t fed = 0u;
            for (unsigned i = 0u; i < 1000u; ++i) {
                run_for(10u);
                fed += node_fed() ? 10u : 0u;
            }
            servo_run_result_t r;
            memset(&r, 0, sizeof(r));
            const bool have = servo_run_result(&r);
            if (fed != 0u || hl_state() != SERVO_RUN_ST_DONE || !have
                || !ended_by_it(&r)
                || kst_port_state(&run.page) != LINK_KST_PWM) {
                T_FAIL("kind %d OFF at %ums: fed %ums, state %d, code %d, "
                       "port %d", kind, (unsigned)at, (unsigned)fed,
                       (int)hl_state(), (int)r.code,
                       (int)kst_port_state(&run.page));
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
    RUN(the_nodes_own_off_anywhere_in_a_run_ends_it_and_lasts);
    RUN(the_panels_stop_anywhere_in_a_run_gives_the_node_port_back);
    return test_summary("servo_run_node_stop");
}
