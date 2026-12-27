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
#include "link_pages_kst.h"
#include "off_press.h"
#include "servo_run_node_rig.h"

#include "servo_run_int.h"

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

/* An OFF on the node anywhere inside the hold that would start a run: the
 * hold ends and starts nothing, and a new one does. */
TEST_CASE(the_nodes_own_off_inside_a_hold_starts_nothing)
{
    for (int kind = 0; kind < 2; ++kind) {
        CHECK(started((servo_run_kind_t)kind, 6u));
        (void)servo_run_stop();
        run_for(10000u);
        given_back();
        caller_up(6u, true);
        const servo_run_cfg_t c = cfg_of((servo_run_kind_t)kind, 6u);
        CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
        run_for(300u);
        if (kind == (int)SERVO_RUN_RAUTO) {
            CHECK(servo_run_zero());
        }
        hl_got = SERVO_RUN_NO_HOLD;
        hl_press(false);
        for (uint32_t at = 0u; at < 1900u; at += 100u) {
            if (branch()) {
                ++v.node_offs;      /* of an output that was off already */
                run_for(2300u);
                if (hl_got == SERVO_RUN_GO
                    || hl_state() == SERVO_RUN_ST_STEPS
                    || hl_state() == SERVO_RUN_ST_RUNNING) {
                    T_FAIL("kind %d OFF at %ums of the hold: got %d, state %d",
                           kind, (unsigned)at, (int)hl_got, (int)hl_state());
                }
                hl_lift();
                CHECK(started((servo_run_kind_t)kind, 6u));
                branch_end();
            }
            run_for(100u);
        }
        hl_lift();
        (void)servo_run_stop();
        run_for(10000u);
    }
}

/** @brief PORT OFFs of the run's port the panel asked. */
static unsigned g_port_offs;

/** @brief Counts them (run_req).  @param q the request  @return true */
static bool off_seen(const srvn_req_t *q)
{
    if (q->kind == SRVN_REQ_PORT) {
        g_port_offs += q->on == 0u && (q->a & K_BIT) != 0u ? 1u : 0u;
        v.f.port_on = q->on != 0u ? (uint16_t)(v.f.port_on | q->a)
                                  : (uint16_t)(v.f.port_on & ~q->a);
    }
    return true;
}

/* An OFF on the node 100ms before its frame names it, at any time of a KST
 * CONNECT on its port: the node's IOmcu may have taken the start in between,
 * so the panel asks the port's OFF too, which the IOmcu holds against the
 * session's ON.  A session that has read, and none, get no OFF. */
TEST_CASE(an_off_on_the_node_in_a_connect_is_asked_again_by_the_panel)
{
    run_fresh(6u);
    CHECK_EQ(run_bind_port(6u), OUTPUTS_OK);
    run_up(SERVO_FN_KST);
    v.f.flags |= RCNODE_SF_RAIL;
    v.f.port_on |= K_BIT;
    run_for(2000u);
    run_req = off_seen;
    ++v.node_offs;
    run_for(200u);
    CHECK_EQ(g_port_offs, 0u);              /* no session */
    CHECK_EQ(kst_prog_connect(kst_panel_model(), run.pub.pport),
             KST_PROG_MSG_NONE);
    unsigned during = 0u;
    for (uint32_t at = 0u; at < 6000u; at += 100u) {
        if (branch()) {
            run_for(100u);                  /* the node's frame */
            const bool connecting = kst_prog_connecting(kst_panel_model());
            g_port_offs = 0u;
            ++v.node_offs;
            run_for(60u);
            CHECK_EQ(g_port_offs, connecting ? 1u : 0u);
            branch_end();
        }
        during += kst_prog_connecting(kst_panel_model()) ? 1u : 0u;
        run_for(100u);
    }
    CHECK(during >= 5u);
    CHECK_EQ(kst_prog_state(kst_panel_model()), KST_PROG_PROGRAMMING);
    run_req = NULL;
}

/* An OFF is judged once: the end it brings goes on over several frames. */
TEST_CASE(an_off_ends_a_run_once)
{
    (void)svs_watch_off(false);             /* no run: the count now */
    CHECK_EQ(svs_watch_off(true), SERVO_RUN_C_NONE);
    off_press_note();
    CHECK_EQ(svs_watch_off(true), SERVO_RUN_C_SUPPLY_OFF);
    CHECK_EQ(svs_watch_off(true), SERVO_RUN_C_NONE);
    off_press_note();
    (void)svs_watch_off(false);             /* one before the next run */
    CHECK_EQ(svs_watch_off(true), SERVO_RUN_C_NONE);
}

/* The node refuses a CONNECT's command on its way after an OFF pressed there
 * (ntun_powers()) before its frame tells the panel: no error of the bench, no
 * STOP, and the CONNECT is over. */
TEST_CASE(a_connect_the_node_refuses_after_an_off_is_no_error)
{
    run_fresh(6u);
    CHECK_EQ(run_bind_port(6u), OUTPUTS_OK);
    run_up(SERVO_FN_KST);
    v.f.flags |= RCNODE_SF_RAIL;
    v.f.port_on |= K_BIT;
    run_for(2000u);
    const unsigned stops = run.stops;
    const unsigned errors = run.offs;
    CHECK_EQ(kst_prog_connect(kst_panel_model(), run.pub.pport),
             KST_PROG_MSG_NONE);
    for (uint32_t at = 0u; at < 1500u; at += 20u) {
        if (branch()) {
            nio_end = RCNODE_TUN_CLOSED;
            run_for(100u);
            CHECK_EQ(nio_end, -1);          /* a job of the session met it */
            ++v.node_offs;                  /* the node's next frame */
            run_for(4000u);
            if (run.stops != stops || run.offs != errors || run.stopped) {
                T_FAIL("refused at %u: %u STOPs, %u errors", (unsigned)at,
                       run.stops - stops, run.offs - errors);
            }
            CHECK(!kst_prog_connecting(kst_panel_model()));
            branch_end();
        }
        run_for(20u);
    }
}

int main(void)
{
    RUN(a_connect_the_node_refuses_after_an_off_is_no_error);
    RUN(an_off_ends_a_run_once);
    RUN(the_nodes_own_off_inside_a_hold_starts_nothing);
    RUN(an_off_on_the_node_in_a_connect_is_asked_again_by_the_panel);
    RUN(the_nodes_own_off_anywhere_in_a_run_ends_it_and_lasts);
    RUN(the_panels_stop_anywhere_in_a_run_gives_the_node_port_back);
    return test_summary("servo_run_node_stop");
}
