/**
 * @file
 * @brief One bench state across the local IOmcu and the servo node
 *         (shared/safety/bench_pair.c): the ARM's order and its refusals, the
 *         card's wait at its limits and across the clock's wrap, the additive
 *         ARM in one direction only, every SAFE taking both, the node's reports
 *         as errors once each, the run's power after the hold and its RUN
 *         deadline, the channel stream's late gaps, the accept card, the band's
 *         chip.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <string.h>

#include "greatest.h"
#include "link_pages_control.h"

#include "bench_pair_rig.h"

/* Whether the actions write nothing to either IOmcu. */
static bool no_writes(const pair_act_t *a)
{
    return !a->srv_safe && !a->srv_arm && !a->srv_accept && !a->power_on
           && !a->power_off && !a->local_arm && !a->local_disarm;
}

TEST_CASE(one_srv_arm_a_hold_and_none_while_the_card_waits)
{
    setup(1000u);
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
    CHECK(A.srv_arm);
    CHECK_EQ(A.arm_roles, LINK_ARM_ALL);
    CHECK(!A.local_arm && !A.power_on && !A.srv_safe);
    CHECK_EQ(bench_pair_state(&p), PAIR_CARD);
    for (uint32_t t = 5u; t < 3000u; t += 5u) {
        step(t);
        CHECK(!A.srv_arm);
    }
    /* A second hold while the card waits: nothing written. */
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0 + 3000u, &A),
             PAIR_WAITING);
    CHECK(no_writes(&A));
    CHECK(!A.refused);
    CHECK_EQ(p.arms, 1u);
    /* The node held ARMED for every role: a run of fewer roles writes no
     * SRV_ARM. */
    frame(PAIR_NARM_ASK, 3100u);
    frame(PAIR_NARM_ARMED, 3200u);
    const pair_need_t surf = { .node_roles = LINK_ARM_SURFACE };
    CHECK_EQ(bench_pair_arm(&p, &surf, &L, &N, T0 + 3300u, &A), PAIR_OK);
    CHECK(no_writes(&A));
    CHECK_EQ(p.arms, 1u);
}

TEST_CASE(the_card_taken_at_9999ms_and_given_up_at_11000ms)
{
    setup(1000u);
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 100u);
    step(9998u);
    CHECK_EQ(bench_pair_state(&p), PAIR_CARD);
    frame(PAIR_NARM_ARMED, 9999u);
    CHECK_EQ(bench_pair_state(&p), PAIR_ARMED);
    CHECK(!A.refused && !A.error);

    setup(1000u);
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 100u);
    step(10999u);
    CHECK_EQ(bench_pair_state(&p), PAIR_CARD);
    CHECK(!A.srv_safe);
    step(11000u);
    CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
    CHECK(A.refused && A.srv_safe);
    CHECK_EQ(p.why, PAIR_CARD_TIMEOUT);
    /* The node ARMED after the wait was given up: SRV_SAFE and an error,
     * no settle. */
    frame(PAIR_NARM_ARMED, 11050u);
    CHECK(A.srv_safe && A.error);
    CHECK_EQ(p.err, PAIR_ERR_UNASKED);
}

TEST_CASE(the_card_s_wait_across_the_clock_s_wrap)
{
    setup(UINT32_MAX - 5000u);
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 100u);
    step(10999u);    /* past the wrap */
    CHECK_EQ(bench_pair_state(&p), PAIR_CARD);
    step(11000u);
    CHECK_EQ(p.why, PAIR_CARD_TIMEOUT);
    setup(UINT32_MAX - 5000u);
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 100u);
    frame(PAIR_NARM_ARMED, 9999u);
    CHECK_EQ(bench_pair_state(&p), PAIR_ARMED);
}

TEST_CASE(ask_end_and_arm_failed_end_the_card)
{
    const uint8_t evs[] = { PAIR_EV_ASK_END, PAIR_EV_ARM_FAILED };
    for (size_t i = 0; i < 2u; ++i) {
        setup(1000u);
        CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
        frame(PAIR_NARM_ASK, 100u);
        N.events = evs[i];
        frame(PAIR_NARM_SAFE, 2000u);
        N.events = 0u;
        CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
        CHECK(A.refused && A.srv_safe && !A.error);
        CHECK_EQ(p.why, PAIR_CARD_END);
    }
}

TEST_CASE(a_card_ended_by_arm_failed_keeps_the_nodes_reason)
{
    /* The initial ARM refused: the node never showed the card (code 3), and
     * the ARM wait that ran out (code 7), both while the pair is in CARD. */
    const uint8_t codes[] = { 3u, 7u };
    for (size_t i = 0; i < 2u; ++i) {
        setup(1000u);
        CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
        CHECK_EQ(bench_pair_state(&p), PAIR_CARD);
        if (i == 1u) {
            frame(PAIR_NARM_ASK, 100u);
        }
        N.events = PAIR_EV_ARM_FAILED;
        N.arm_why = codes[i];
        frame(PAIR_NARM_SAFE, 400u);
        N.events = 0u;
        CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
        CHECK(A.refused && !A.error);
        CHECK_EQ(p.why, PAIR_CARD_END);
        CHECK_EQ(p.why_arm, codes[i]);
    }
    /* ASK END alone: no reason, even with the node's last one still sent. */
    setup(1000u);
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 100u);
    N.events = PAIR_EV_ASK_END;
    N.arm_why = 7u;
    frame(PAIR_NARM_SAFE, 400u);
    N.events = 0u;
    CHECK_EQ(p.why, PAIR_CARD_END);
    CHECK_EQ(p.why_arm, 0u);
    /* An older node: ARM failed with no reason. */
    setup(1000u);
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
    N.events = PAIR_EV_ARM_FAILED;
    frame(PAIR_NARM_SAFE, 400u);
    N.events = 0u;
    CHECK_EQ(p.why_arm, 0u);
    /* The next refusal clears it. */
    N.arm_why = 5u;
    N.events = PAIR_EV_ARM_FAILED;
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0 + 500u, &A), PAIR_OK);
    frame(PAIR_NARM_SAFE, 900u);
    CHECK_EQ(p.why_arm, 5u);
    N.events = 0u;
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0 + 1000u, &A), PAIR_OK);
    step(1000u + 11000u);
    CHECK_EQ(p.why, PAIR_CARD_TIMEOUT);
    CHECK_EQ(p.why_arm, 0u);
}

TEST_CASE(a_stale_node_during_the_card_ends_it_at_its_limit)
{
    /* SRV_WIN at 299ms waits, at 300ms ends the wait. */
    setup(1000u);
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
    N.win_age_ms = 299u;
    step(400u);
    CHECK_EQ(bench_pair_state(&p), PAIR_CARD);
    N.win_age_ms = 300u;
    step(405u);
    CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
    CHECK(A.srv_safe && A.refused);
    CHECK_EQ(p.why, PAIR_CARD_LOST);
    /* The frame stale (500ms) or the link's end: the node is not up. */
    setup(1000u);
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
    N.up = false;
    step(500u);
    CHECK_EQ(p.why, PAIR_CARD_LOST);
    CHECK(A.srv_safe);
}

TEST_CASE(a_stop_or_disarm_during_the_card_wins)
{
    /* STOP: the count moves; the SRV_STOP is the controller's, the pair
     * ends the wait with no line. */
    setup(1000u);
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
    L.stops = 1u;
    L.stopped = true;
    step(500u);
    CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
    CHECK(A.srv_safe && !A.refused && !A.error);
    /* Touch dead with no count: the same. */
    setup(1000u);
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
    L.stopped = true;
    step(500u);
    CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
    CHECK(A.srv_safe);
    /* DISARM: SRV_SAFE closes the card. */
    setup(1000u);
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
    bench_pair_disarm(&p, &L, &N, T0 + 500u, &A);
    CHECK(A.srv_safe && !A.local_disarm);
    CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
    /* The next ARM opens the card again. */
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0 + 2000u, &A), PAIR_OK);
    CHECK(A.srv_arm);
}

TEST_CASE(local_armed_and_the_node_needed_is_refused_with_no_write)
{
    setup(1000u);
    L.armed = true;
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_LOCAL_FIRST);
    CHECK(no_writes(&A));
    CHECK(A.refused);
    L.armed = false;
    L.arming = true;
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_LOCAL_FIRST);
    CHECK(no_writes(&A));
    /* A local arm that starts while the card waits ends the card. */
    L.arming = false;
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0 + 10u, &A), PAIR_OK);
    L.arming = true;
    step(20u);
    CHECK(A.srv_safe && A.refused);
    CHECK_EQ(p.why, PAIR_LOCAL_FIRST);
}

TEST_CASE(node_then_local_is_additive)
{
    setup(1000u);
    arm_node(0u);
    /* A local run on local outputs: the local arm as always, the node
     * stays ARMED, nothing written to it. */
    const pair_need_t motor = { .local_roles = 0x01u };
    CHECK_EQ(bench_pair_arm(&p, &motor, &L, &N, T0 + 3000u, &A), PAIR_OK);
    CHECK(A.local_arm);
    CHECK_EQ(A.local_roles, 0x01u);
    CHECK(!A.srv_arm && !A.srv_safe && !A.power_on);
    CHECK_EQ(bench_pair_state(&p), PAIR_ARMED);
    L.armed = true;
    frame(PAIR_NARM_ARMED, 3100u);
    CHECK(!A.error);
    CHECK_EQ(bench_pair_chip(&p, &L, &N), PAIR_CHIP_NODE);
    /* A local arm that was refused without a write leaves the node
     * ARMED. */
    L.armed = false;
    frame(PAIR_NARM_ARMED, 3200u);
    CHECK_EQ(bench_pair_state(&p), PAIR_ARMED);
    CHECK(!A.srv_safe && !A.error);
    /* One that ended as a stop is a stop: the node to SAFE by its STOP. */
    L.stops = 1u;
    step(3300u);
    CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
    CHECK(!A.error);
}

TEST_CASE(a_run_of_both_arms_the_node_first_and_the_local_bench_after)
{
    setup(1000u);
    const pair_need_t both = { .local_roles = 0x02u,
                               .node_roles = LINK_ARM_SURFACE };
    CHECK_EQ(bench_pair_arm(&p, &both, &L, &N, T0, &A), PAIR_OK);
    CHECK(A.srv_arm && !A.local_arm);
    frame(PAIR_NARM_ASK, 100u);
    CHECK(!A.local_arm);
    frame(PAIR_NARM_ARMED, 2500u);
    CHECK(A.local_arm);
    CHECK_EQ(A.local_roles, 0x02u);
    CHECK_EQ(bench_pair_state(&p), PAIR_LOCAL);
    L.arming = true;
    step(2505u);
    step(2600u);
    CHECK_EQ(bench_pair_state(&p), PAIR_LOCAL);
    L.arming = false;
    L.armed = true;
    step(2700u);
    CHECK_EQ(bench_pair_state(&p), PAIR_ARMED);

    /* A STOP while the local arm waits (step 4): both to SAFE by the
     * stop, nothing armed after it. */
    setup(1000u);
    CHECK_EQ(bench_pair_arm(&p, &both, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 100u);
    frame(PAIR_NARM_ARMED, 2500u);
    L.arming = true;
    step(2505u);
    L.arming = false;
    L.stops = 1u;
    L.stopped = true;
    step(2510u);
    CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
    CHECK(!A.local_arm && !A.power_on && !A.error);

    /* The local arm refused after the node's ARMED: SRV_SAFE in the pass
     * that finds it, both SAFE. */
    setup(1000u);
    CHECK_EQ(bench_pair_arm(&p, &both, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 100u);
    frame(PAIR_NARM_ARMED, 2500u);
    CHECK(A.local_arm);
    step(2505u);   /* the pass after the ask: not arming, not armed */
    CHECK(A.srv_safe && A.refused);
    CHECK_EQ(p.why, PAIR_LOCAL_REFUSED);
    CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
}

TEST_CASE(other_node_roles_take_both_to_safe_and_open_the_card_again)
{
    setup(1000u);
    const pair_need_t surf = { .node_roles = LINK_ARM_SURFACE };
    CHECK_EQ(bench_pair_arm(&p, &surf, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 100u);
    frame(PAIR_NARM_ARMED, 2500u);
    const pair_need_t thr = { .node_roles = LINK_ARM_THROTTLE };
    CHECK_EQ(bench_pair_arm(&p, &thr, &L, &N, T0 + 3000u, &A), PAIR_OK);
    CHECK(A.srv_safe && A.srv_arm);
    CHECK_EQ(A.arm_roles, (uint16_t)(LINK_ARM_SURFACE | LINK_ARM_THROTTLE));
    CHECK_EQ(bench_pair_state(&p), PAIR_CARD);
    /* The node still reads ARMED for the old roles: not this card's. */
    frame(PAIR_NARM_ARMED, 3100u);
    CHECK_EQ(bench_pair_state(&p), PAIR_CARD);
    frame(PAIR_NARM_SAFE, 3200u);
    frame(PAIR_NARM_ASK, 3300u);
    frame(PAIR_NARM_ARMED, 5000u);
    CHECK_EQ(bench_pair_state(&p), PAIR_ARMED);
    /* A role change with the local bench ARMED is refused. */
    L.armed = true;
    const pair_need_t all = { .node_roles = LINK_ARM_ALL };
    CHECK_EQ(bench_pair_arm(&p, &all, &L, &N, T0 + 6000u, &A),
             PAIR_LOCAL_FIRST);
    CHECK(no_writes(&A));
}

TEST_CASE(every_switch_to_safe_takes_both)
{
    setup(1000u);
    arm_node(0u);
    L.armed = true;
    CHECK(bench_pair_local_safe(&p, &L));
    bench_pair_disarm(&p, &L, &N, T0 + 3000u, &A);
    CHECK(A.srv_safe && A.local_disarm);
    CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
    /* The node catches up within the settle: no error. */
    frame(PAIR_NARM_ARMED, 3100u);
    CHECK(!A.error);
    frame(PAIR_NARM_SAFE, 3300u);
    CHECK(!A.error);

    /* ARM NODE alone, the local bench SAFE: a leave of a SAFE screen
     * does not take the node; the node's SAFE takes both. */
    setup(1000u);
    arm_node(0u);
    L.armed = false;
    CHECK(!bench_pair_local_safe(&p, &L));
    bench_pair_disarm(&p, &L, &N, T0 + 3000u, &A);
    CHECK(A.srv_safe && !A.local_disarm);
}

TEST_CASE(a_failed_arm_keeps_the_nodes_reason_and_other_errors_none)
{
    setup(1000u);
    arm_node(0u);
    N.events = PAIR_EV_ARM_FAILED;
    N.arm_why = 8u;
    frame(PAIR_NARM_ARMED, 3000u);
    CHECK(A.error);
    CHECK_EQ(p.err, PAIR_ERR_ARM_FAILED);
    CHECK_EQ(p.err_why, 8u);
    /* Another error's reason is 0 even with a stale arm_why on the node. */
    setup(1000u);
    arm_node(0u);
    N.arm_why = 7u;
    N.events = PAIR_EV_IOMCU_LOST;
    frame(PAIR_NARM_ARMED, 3000u);
    CHECK_EQ(p.err, PAIR_ERR_IOMCU);
    CHECK_EQ(p.err_why, 0u);
    /* An older node sends none. */
    setup(1000u);
    arm_node(0u);
    N.events = PAIR_EV_ARM_FAILED;
    frame(PAIR_NARM_ARMED, 3000u);
    CHECK_EQ(p.err, PAIR_ERR_ARM_FAILED);
    CHECK_EQ(p.err_why, 0u);
}

TEST_CASE(the_node_s_reports_are_one_error_each)
{
    struct { uint8_t ev; uint8_t panel; pair_err_t err; } k[] = {
        { PAIR_EV_STOP, PAIR_NPANEL_LINKED, PAIR_ERR_NODE_STOP },
        { 0u, PAIR_NPANEL_STOPPED, PAIR_ERR_NODE_STOP },
        { PAIR_EV_KA_LOST, PAIR_NPANEL_LINKED, PAIR_ERR_NODE_LOST },
        { 0u, PAIR_NPANEL_LOST, PAIR_ERR_NODE_LOST },
        { PAIR_EV_IOMCU_LOST, PAIR_NPANEL_LINKED, PAIR_ERR_IOMCU },
        { PAIR_EV_ARM_FAILED, PAIR_NPANEL_LINKED, PAIR_ERR_ARM_FAILED },
    };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        setup(1000u);
        arm_node(0u);
        N.events = k[i].ev;
        N.panel = k[i].panel;
        frame(PAIR_NARM_ARMED, 3000u);
        CHECK(A.error);
        CHECK_EQ(p.err, k[i].err);
        CHECK_EQ(bench_pair_errors(&p), 1u);
        CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
        /* Once: the frames after add none. */
        frame(PAIR_NARM_ARMED, 3100u);
        N.events = 0u;
        frame(PAIR_NARM_SAFE, 3200u);
        CHECK_EQ(bench_pair_errors(&p), 1u);
    }
    /* ARMED left without the panel's SAFE. */
    setup(1000u);
    arm_node(0u);
    frame(PAIR_NARM_SAFE, 3000u);
    CHECK_EQ(p.err, PAIR_ERR_LEFT);
    CHECK_EQ(bench_pair_errors(&p), 1u);
    /* A new TRIPPED bit; FAULTS 0 to 1; STATE FAULT. */
    setup(1000u);
    arm_node(0u);
    N.tripped = 0x0004u;
    frame(PAIR_NARM_ARMED, 3000u);
    CHECK_EQ(p.err, PAIR_ERR_TRIP);
    setup(1000u);
    arm_node(0u);
    N.faults = 0x0001u;
    frame(PAIR_NARM_ARMED, 3000u);
    CHECK_EQ(p.err, PAIR_ERR_FAULT);
    CHECK_EQ(bench_pair_errors(&p), 1u);
    setup(1000u);
    arm_node(0u);
    N.pw_state = PAIR_PW_STATE_FAULT;
    frame(PAIR_NARM_ARMED, 3000u);
    CHECK_EQ(p.err, PAIR_ERR_FAULT);
}

TEST_CASE(the_panel_s_own_stop_on_the_node_is_no_error)
{
    setup(1000u);
    arm_node(0u);
    /* The panel's STOP: its count moves, the node takes it. */
    L.stops = 1u;
    step(3000u);
    N.events = PAIR_EV_STOP;
    N.panel = PAIR_NPANEL_STOPPED;
    frame(PAIR_NARM_SAFE, 3100u);
    CHECK_EQ(bench_pair_errors(&p), 0u);
    /* The KEEPALIVE's STOP flag. */
    setup(1000u);
    arm_node(0u);
    N.ka_stop = true;
    N.events = PAIR_EV_STOP;
    frame(PAIR_NARM_SAFE, 3000u);
    CHECK_EQ(p.err, PAIR_ERR_LEFT);   /* no NODE_STOP: the ARMED left */
    /* A STOP on the node while only the local bench is ARMED: one error. */
    setup(1000u);
    L.armed = true;
    N.events = PAIR_EV_STOP;
    frame(PAIR_NARM_SAFE, 100u);
    CHECK_EQ(p.err, PAIR_ERR_NODE_STOP);
    /* A KEEPALIVE loss of a node with nothing live, the local bench
     * ARMED: no error. */
    setup(1000u);
    L.armed = true;
    N.events = PAIR_EV_KA_LOST;
    N.panel = PAIR_NPANEL_LOST;
    frame(PAIR_NARM_SAFE, 100u);
    CHECK_EQ(bench_pair_errors(&p), 0u);
}

TEST_CASE(a_node_armed_unasked_is_safe_and_an_error)
{
    setup(1000u);
    frame(PAIR_NARM_ARMED, 100u);
    CHECK(A.srv_safe && A.error);
    CHECK_EQ(p.err, PAIR_ERR_UNASKED);
    /* Switching counts as driving. */
    setup(1000u);
    frame(PAIR_NARM_SWITCHING, 100u);
    CHECK_EQ(p.err, PAIR_ERR_UNASKED);
    /* After the panel's SAFE: 999ms settle, at 1000ms an error. */
    setup(1000u);
    arm_node(0u);
    bench_pair_disarm(&p, &L, &N, T0 + 3000u, &A);
    frame(PAIR_NARM_ARMED, 3999u);
    CHECK_EQ(bench_pair_errors(&p), 0u);
    frame(PAIR_NARM_ARMED, 4000u);
    CHECK_EQ(bench_pair_errors(&p), 1u);
    CHECK_EQ(p.err, PAIR_ERR_UNASKED);
}

TEST_CASE(the_arm_switches_the_run_s_power_after_its_hold_and_no_more)
{
    setup(1000u);
    pair_need_t run = { .node_roles = LINK_ARM_SURFACE, .board4 = true,
                        .rail_mv = 6001u, .ports = 0x0004u };
    CHECK_EQ(bench_pair_arm(&p, &run, &L, &N, T0, &A), PAIR_RAIL_MV);
    CHECK(no_writes(&A));
    run.rail_mv = 6000u;
    CHECK_EQ(bench_pair_arm(&p, &run, &L, &N, T0, &A), PAIR_OK);
    CHECK(!A.power_on);
    frame(PAIR_NARM_ASK, 100u);
    CHECK(!A.power_on);
    frame(PAIR_NARM_ARMED, 2500u);
    /* After the node's ARMED: the rail and S3, no other port. */
    CHECK(A.power_on);
    CHECK_EQ(A.pw_on, (uint16_t)(PAIR_PW_RAIL | 0x0004u));
    CHECK_EQ(bench_pair_state(&p), PAIR_POWER);
    /* DISARM switches off what the ARM switched on. */
    bench_pair_disarm(&p, &L, &N, T0 + 2600u, &A);
    CHECK(A.power_off);
    CHECK_EQ(A.pw_off, (uint16_t)(PAIR_PW_RAIL | 0x0004u));
    /* A STOP forgets it: the node switches everything off itself. */
    setup(1000u);
    CHECK_EQ(bench_pair_arm(&p, &run, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 100u);
    frame(PAIR_NARM_ARMED, 2500u);
    L.stops = 1u;
    step(2600u);
    bench_pair_disarm(&p, &L, &N, T0 + 2700u, &A);
    CHECK(!A.power_off);
    /* A run of both: no power before the local ARMED (step 5). */
    setup(1000u);
    run.local_roles = 0x02u;
    CHECK_EQ(bench_pair_arm(&p, &run, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 100u);
    frame(PAIR_NARM_ARMED, 2500u);
    CHECK(A.local_arm && !A.power_on);
    L.arming = true;
    step(2505u);
    CHECK(!A.power_on);
    L.arming = false;
    L.armed = true;
    step(2600u);
    CHECK(A.power_on);
}

/* A node-only run with the rail and S3 to POWER, acknowledged at T0 +
 * 2600. */
static void to_power(void)
{
    setup(1000u);
    const pair_need_t run = { .node_roles = LINK_ARM_SURFACE, .board4 = true,
                              .rail_mv = 6000u, .ports = 0x0004u };
    CHECK_EQ(bench_pair_arm(&p, &run, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 100u);
    frame(PAIR_NARM_ARMED, 2500u);
    ++N.pw_acks;
    step(2600u);
}

TEST_CASE(the_rail_reads_run_within_3000ms_of_the_acknowledged_on)
{
    to_power();
    step(5599u);
    CHECK_EQ(bench_pair_state(&p), PAIR_POWER);
    N.rail = true;
    N.pw_state = PAIR_PW_STATE_RUN;
    N.port_on = 0x0004u;
    frame(PAIR_NARM_ARMED, 5599u);   /* 2999ms */
    CHECK_EQ(bench_pair_state(&p), PAIR_ARMED);
    CHECK(!A.error);
    /* The run's port goes off: an error. */
    N.port_on = 0u;
    frame(PAIR_NARM_ARMED, 6000u);
    CHECK_EQ(p.err, PAIR_ERR_POWER_OFF);

    to_power();
    N.rail = true;
    N.pw_state = PAIR_PW_STATE_RUN;
    N.port_on = 0x0004u;
    step(5600u);                     /* 3000ms */
    CHECK(A.error);
    CHECK_EQ(p.err, PAIR_ERR_RUN_LATE);
    /* RUN not read: STATE still a start. */
    to_power();
    N.rail = true;
    N.pw_state = 3u;
    N.port_on = 0x0004u;
    frame(PAIR_NARM_ARMED, 3000u);
    CHECK_EQ(bench_pair_state(&p), PAIR_POWER);
    /* The ON never acknowledged: an error at 1000ms. */
    setup(1000u);
    const pair_need_t run = { .node_roles = LINK_ARM_SURFACE, .board4 = true,
                              .ports = 0x0001u };
    CHECK_EQ(bench_pair_arm(&p, &run, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 100u);
    frame(PAIR_NARM_ARMED, 2500u);
    step(3499u);
    CHECK(!A.error);
    step(3500u);
    CHECK_EQ(p.err, PAIR_ERR_RUN_LATE);
}

/* A measuring node-only run, ARMED at T0 + 2200. */
static void measuring(uint8_t steps)
{
    setup(1000u);
    N.win_steps = steps;
    const pair_need_t run = { .node_roles = LINK_ARM_SURFACE,
                              .measure = true };
    CHECK_EQ(bench_pair_arm(&p, &run, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 100u);
    frame(PAIR_NARM_ARMED, 2200u);
}

TEST_CASE(one_late_window_rides_in_10s_and_a_second_is_an_error)
{
    for (uint8_t s = 1u; s <= 2u; ++s) {
        const uint32_t late = s == 1u ? 150u : 250u;
        measuring(s);
        N.win_age_ms = late - 1u;
        step(3000u);
        CHECK_EQ(bench_pair_lates(&p), 0u);
        N.win_age_ms = late;
        step(3005u);
        CHECK_EQ(bench_pair_lates(&p), 1u);
        N.win_age_ms = 10u;
        step(3010u);
        /* A second late gap at 9999ms: an error. */
        N.win_age_ms = late;
        step(3005u + 9999u);
        CHECK(A.error);
        CHECK_EQ(p.err, PAIR_ERR_WIN_LATE);

        measuring(s);
        N.win_age_ms = late;
        step(3005u);
        N.win_age_ms = 10u;
        step(3010u);
        /* At 10000ms it rides. */
        N.win_age_ms = late;
        step(3005u + 10000u);
        CHECK(!A.error);
        CHECK_EQ(bench_pair_lates(&p), 2u);
    }
    /* ARM NODE does not measure: no late gaps counted. */
    setup(1000u);
    arm_node(0u);
    N.win_age_ms = 200u;
    step(3000u);
    CHECK_EQ(bench_pair_lates(&p), 0u);
}

TEST_CASE(a_node_absent_or_on_another_board_refuses_with_no_fall_back)
{
    const pair_need_t run = { .local_roles = 0x02u,
                              .node_roles = LINK_ARM_SURFACE,
                              .board4 = true };
    setup(1000u);
    N.up = false;
    CHECK_EQ(bench_pair_arm(&p, &run, &L, &N, T0, &A), PAIR_NO_NODE);
    CHECK(no_writes(&A));       /* no local output instead */
    setup(1000u);
    N.board = 3u;
    CHECK_EQ(bench_pair_arm(&p, &run, &L, &N, T0, &A), PAIR_BOARD);
    CHECK(no_writes(&A));
    /* ARM NODE takes board 3. */
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
    setup(1000u);
    N.board = 0u;
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_BOARD);
    setup(1000u);
    N.iomcu = false;
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_NO_IOMCU);
    setup(1000u);
    N.win_on = false;
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_NO_STREAM);
    setup(1000u);
    N.win_age_ms = 299u;
    CHECK_EQ(bench_pair_ready(&k_node, &L, &N), PAIR_OK);
    N.win_age_ms = 300u;
    CHECK_EQ(bench_pair_ready(&k_node, &L, &N), PAIR_NO_STREAM);
    setup(1000u);
    L.stopped = true;
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_STOPPED);
    CHECK(no_writes(&A));
    const pair_need_t none = { 0 };
    CHECK_EQ(bench_pair_arm(&p, &none, &L, &N, T0, &A), PAIR_NONE);
}

TEST_CASE(the_accept_card_accepts_without_arming)
{
    setup(1000u);
    N.accepted = false;
    N.panel = PAIR_NPANEL_STOPPED;
    CHECK_EQ(bench_pair_accept(&p, &L, &N, T0, &A), PAIR_OK);
    CHECK(A.srv_accept && !A.srv_arm && !A.local_arm && !A.power_on);
    CHECK_EQ(bench_pair_state(&p), PAIR_ACCEPT);
    CHECK_EQ(bench_pair_accept(&p, &L, &N, T0 + 10u, &A), PAIR_WAITING);
    CHECK(no_writes(&A));
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0 + 10u, &A), PAIR_BUSY);
    N.accept_ask = true;
    frame(PAIR_NARM_SAFE, 100u);
    CHECK_EQ(bench_pair_chip(&p, &L, &N), PAIR_CHIP_CONFIRM);
    N.accept_ask = false;
    N.accepted = true;
    N.panel = PAIR_NPANEL_LINKED;
    frame(PAIR_NARM_SAFE, 2300u);
    CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
    CHECK(!A.refused && !A.error);
    /* Accepted and unlatched: nothing to write. */
    CHECK_EQ(bench_pair_accept(&p, &L, &N, T0 + 2400u, &A), PAIR_OK);
    CHECK(no_writes(&A));
    /* Refused while the panel stands stopped. */
    N.accepted = false;
    L.stopped = true;
    CHECK_EQ(bench_pair_accept(&p, &L, &N, T0 + 2500u, &A), PAIR_STOPPED);
    CHECK(no_writes(&A));
    /* The card closed without its hold; 11000ms. */
    setup(1000u);
    N.accepted = false;
    CHECK_EQ(bench_pair_accept(&p, &L, &N, T0, &A), PAIR_OK);
    N.events = PAIR_EV_ASK_END;
    frame(PAIR_NARM_SAFE, 10000u);
    CHECK_EQ(p.why, PAIR_CARD_END);
    N.events = 0u;
    setup(1000u);
    N.accepted = false;
    CHECK_EQ(bench_pair_accept(&p, &L, &N, T0, &A), PAIR_OK);
    step(10999u);
    CHECK_EQ(bench_pair_state(&p), PAIR_ACCEPT);
    step(11000u);
    CHECK(A.srv_safe);
    CHECK_EQ(p.why, PAIR_CARD_TIMEOUT);
    /* A node that ARMS on the accept card: an error. */
    setup(1000u);
    N.accepted = false;
    CHECK_EQ(bench_pair_accept(&p, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ARMED, 2000u);
    CHECK_EQ(p.err, PAIR_ERR_UNASKED);
}

TEST_CASE(the_chip_follows_each_iomcu_s_reported_state)
{
    setup(1000u);
    CHECK_EQ(bench_pair_chip(&p, &L, &N), PAIR_CHIP_NONE);
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
    CHECK_EQ(bench_pair_chip(&p, &L, &N), PAIR_CHIP_CONFIRM);
    /* The pass-through drives from the switch: the chip says so before
     * the pair's ARMED. */
    frame(PAIR_NARM_ASK, 100u);
    frame(PAIR_NARM_SWITCHING, 2100u);
    CHECK_EQ(bench_pair_state(&p), PAIR_CARD);
    CHECK_EQ(bench_pair_chip(&p, &L, &N), PAIR_CHIP_NODE);
    frame(PAIR_NARM_ARMED, 2200u);
    CHECK_EQ(bench_pair_chip(&p, &L, &N), PAIR_CHIP_NODE);
    /* The node controller's loss: NODE LOST while the stop stands. */
    bench_pair_lost(&p, T0 + 3000u);
    L.stopped = true;
    CHECK_EQ(bench_pair_chip(&p, &L, &N), PAIR_CHIP_LOST);
    CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
    L.stops = 5u;
    step(4000u);
    CHECK_EQ(bench_pair_chip(&p, &L, &N), PAIR_CHIP_LOST);
    /* The stop reset: the loss is no longer the band's word. */
    L.stopped = false;
    N.up = false;
    step(5000u);
    CHECK(!p.lost);
    CHECK_EQ(bench_pair_chip(&p, &L, &N), PAIR_CHIP_NONE);
}

TEST_CASE(a_batch_keeps_the_order_of_safe_and_arm)
{
    pair_act_t b;
    memset(&b, 0, sizeof b);
    pair_act_t a;
    memset(&a, 0, sizeof a);
    a.srv_arm = true;
    a.arm_roles = LINK_ARM_ALL;
    a.power_on = true;
    a.pw_on = 0x0003u;
    bench_pair_merge(&b, &a);
    memset(&a, 0, sizeof a);
    a.srv_safe = true;
    bench_pair_merge(&b, &a);
    /* A SAFE after the ARM: the ARM and the ON go. */
    CHECK(b.srv_safe && !b.srv_arm && !b.power_on);
    CHECK_EQ(b.pw_on, 0u);
    /* An ARM after a SAFE: both, SAFE first by the order of the batch. */
    memset(&a, 0, sizeof a);
    a.srv_arm = true;
    a.arm_roles = LINK_ARM_SURFACE;
    bench_pair_merge(&b, &a);
    CHECK(b.srv_safe && b.srv_arm);
    CHECK_EQ(b.arm_roles, LINK_ARM_SURFACE);
    /* An OFF after an ON of the same port. */
    memset(&b, 0, sizeof b);
    memset(&a, 0, sizeof a);
    a.power_on = true;
    a.pw_on = 0x0005u;
    bench_pair_merge(&b, &a);
    memset(&a, 0, sizeof a);
    a.power_off = true;
    a.pw_off = 0x0001u;
    bench_pair_merge(&b, &a);
    CHECK(b.power_on && b.power_off);
    CHECK_EQ(b.pw_on, 0x0004u);
    CHECK_EQ(b.pw_off, 0x0001u);
    bench_pair_merge(NULL, &a);
    bench_pair_merge(&b, NULL);
}

TEST_CASE(null_arguments_do_nothing)
{
    bench_pair_init(NULL);
    bench_pair_step(NULL, &L, &N, 0u, &A);
    CHECK(no_writes(&A));
    bench_pair_step(&p, &L, &N, 0u, NULL);
    bench_pair_disarm(NULL, &L, &N, 0u, &A);
    CHECK(no_writes(&A));
    CHECK_EQ(bench_pair_arm(NULL, &k_node, &L, &N, 0u, &A), PAIR_NO_NODE);
    CHECK_EQ(bench_pair_accept(NULL, &L, &N, 0u, &A), PAIR_NO_NODE);
    CHECK_EQ(bench_pair_ready(NULL, &L, &N), PAIR_NO_NODE);
    CHECK_EQ(bench_pair_chip(NULL, &L, &N), PAIR_CHIP_NONE);
    CHECK_EQ(bench_pair_state(NULL), PAIR_IDLE);
    CHECK_EQ(bench_pair_errors(NULL), 0u);
    CHECK_EQ(bench_pair_lates(NULL), 0u);
    CHECK(!bench_pair_local_safe(NULL, &L));
    bench_pair_lost(NULL, 0u);
}

TEST_CASE(an_armed_read_at_the_card_s_deadline_is_late_not_taken)
{
    setup(1000u);
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 100u);
    step(10999u);
    CHECK_EQ(bench_pair_state(&p), PAIR_CARD);
    /* The pass that first sees ARMED comes at 11000ms: given up. */
    frame(PAIR_NARM_ARMED, 11000u);
    CHECK(A.srv_safe && A.refused);
    CHECK_EQ(p.why, PAIR_CARD_TIMEOUT);
    CHECK(bench_pair_state(&p) != PAIR_ARMED);
    frame(PAIR_NARM_ARMED, 11100u);
    CHECK_EQ(p.err, PAIR_ERR_UNASKED);
}

TEST_CASE(the_arm_s_power_judges_the_node_s_own_set_point)
{
    const pair_need_t ports = { .node_roles = LINK_ARM_SURFACE,
                                .board4 = true, .ports = 0x0001u };
    const pair_need_t rail = { .node_roles = LINK_ARM_SURFACE,
                               .board4 = true, .rail_mv = 5000u };
    setup(1000u);
    N.set_mv = 6000u;
    CHECK_EQ(bench_pair_ready(&ports, &L, &N), PAIR_OK);
    N.set_mv = 6001u;
    CHECK_EQ(bench_pair_arm(&p, &ports, &L, &N, T0, &A), PAIR_RAIL_MV);
    CHECK(no_writes(&A));
    N.set_mv = 0u;   /* unread */
    CHECK_EQ(bench_pair_ready(&ports, &L, &N), PAIR_RAIL_MV);
    N.set_mv = 6000u;  /* not the run's 5000mV */
    CHECK_EQ(bench_pair_ready(&rail, &L, &N), PAIR_RAIL_MV);
    N.set_mv = 5000u;
    CHECK_EQ(bench_pair_ready(&rail, &L, &N), PAIR_OK);
    /* A run that switches no power does not read it. */
    N.set_mv = 0u;
    CHECK_EQ(bench_pair_ready(&k_node, &L, &N), PAIR_OK);
}

TEST_CASE(a_fault_after_the_stop_s_reset_is_a_new_error)
{
    setup(1000u);
    arm_node(0u);
    N.events = PAIR_EV_IOMCU_LOST;
    frame(PAIR_NARM_ARMED, 3000u);
    N.events = 0u;
    CHECK_EQ(bench_pair_errors(&p), 1u);
    L.stops = 1u;
    L.stopped = true;
    frame(PAIR_NARM_ARMED, 3100u);   /* the node still ARMED: settling */
    L.stopped = false;               /* the reset */
    step(3200u);
    /* The node still drives after the reset: a second, distinct error. */
    frame(PAIR_NARM_ARMED, 4300u);
    CHECK_EQ(bench_pair_errors(&p), 2u);
    CHECK_EQ(p.err, PAIR_ERR_UNASKED);
}

TEST_CASE(the_current_frame_s_live_output_makes_the_node_involved)
{
    setup(1000u);
    N.rail = true;
    N.events = PAIR_EV_IOMCU_LOST;
    frame(PAIR_NARM_SAFE, 100u);
    CHECK_EQ(bench_pair_errors(&p), 1u);
    CHECK_EQ(p.err, PAIR_ERR_IOMCU);
}

TEST_CASE(a_stop_or_panel_lost_on_the_node_ends_the_card)
{
    setup(1000u);
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 100u);
    N.events = PAIR_EV_STOP;
    N.panel = PAIR_NPANEL_STOPPED;
    frame(PAIR_NARM_SAFE, 200u);
    N.events = 0u;
    CHECK(A.srv_safe && A.refused);
    CHECK_EQ(p.why, PAIR_CARD_END);
    /* PANEL LOST by its field alone, the event's frame lost. */
    setup(1000u);
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 100u);
    N.panel = PAIR_NPANEL_LOST;
    frame(PAIR_NARM_SAFE, 200u);
    CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
    CHECK_EQ(p.why, PAIR_CARD_END);
}

TEST_CASE(a_held_node_that_goes_down_ends_the_hold)
{
    setup(1000u);
    arm_node(0u);
    N.up = false;
    step(3000u);
    CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
    CHECK_EQ(bench_pair_errors(&p), 0u);   /* srv_node_errors() counts it */
}

TEST_CASE(the_chip_shows_the_node_s_power_on_a_safe_bench)
{
    setup(1000u);
    N.rail = true;
    CHECK_EQ(bench_pair_chip(&p, &L, &N), PAIR_CHIP_RAIL);
    N.rail = false;
    N.port_on = 0x0100u;
    CHECK_EQ(bench_pair_chip(&p, &L, &N), PAIR_CHIP_PORT);
    /* A card that waits: over a port without its rail, under a rail that is
     * on. */
    N.arm = PAIR_NARM_ASK;
    CHECK_EQ(bench_pair_chip(&p, &L, &N), PAIR_CHIP_CONFIRM);
    N.rail = true;
    CHECK_EQ(bench_pair_chip(&p, &L, &N), PAIR_CHIP_RAIL);
    N.arm = PAIR_NARM_ARMED;
    CHECK_EQ(bench_pair_chip(&p, &L, &N), PAIR_CHIP_NODE);
}

/* The card's wait and the node's ARM are read past the band's word: with the
 * node's rail on the chip says NODE RAIL ON for the whole wait, and the card
 * still waits. */
TEST_CASE(a_card_waits_whatever_the_chip_says)
{
    setup(1000u);
    CHECK_EQ(bench_pair_waits(&p, &L, &N), PAIR_WAITS_NONE);
    CHECK(bench_pair_quiet(&p, &L, &N));
    N.rail = true;
    CHECK_EQ(bench_pair_waits(&p, &L, &N), PAIR_WAITS_NONE);
    CHECK(!bench_pair_quiet(&p, &L, &N));
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ASK, 100u);
    for (uint32_t t = 200u; t < PAIR_CARD_MS - 100u; t += 100u) {
        frame(PAIR_NARM_ASK, t);
        CHECK_EQ(bench_pair_state(&p), PAIR_CARD);
        CHECK_EQ(bench_pair_chip(&p, &L, &N), PAIR_CHIP_RAIL);
        CHECK_EQ(bench_pair_waits(&p, &L, &N), PAIR_WAITS_CARD);
    }
    frame(PAIR_NARM_ARMED, PAIR_CARD_MS - 100u);
    CHECK_EQ(bench_pair_waits(&p, &L, &N), PAIR_WAITS_ARMED);
    CHECK(!bench_pair_quiet(&p, &L, &N));
    /* A port alone is not quiet; the STOP of a node's error neither. */
    setup(1000u);
    N.port_on = 0x0100u;
    CHECK(!bench_pair_quiet(&p, &L, &N));
    N.port_on = 0u;
    N.arm = PAIR_NARM_ASK;
    CHECK(!bench_pair_quiet(&p, &L, &N));
    N.arm = PAIR_NARM_SAFE;
    p.lost = true;
    L.stopped = true;
    CHECK_EQ(bench_pair_waits(&p, &L, &N), PAIR_WAITS_NONE);
    CHECK(!bench_pair_quiet(&p, &L, &N));
    CHECK_EQ(bench_pair_waits(NULL, &L, &N), PAIR_WAITS_NONE);
    CHECK(bench_pair_quiet(NULL, &L, &N));
}

TEST_CASE(the_safe_frame_the_arm_was_judged_on_opens_the_card)
{
    /* The SAFE frame taken by the pass before the ARM; the next look sees
     * ARMED after a hidden ASK: the card was confirmed. */
    setup(1000u);
    frame(PAIR_NARM_SAFE, 0u);
    CHECK_EQ(bench_pair_arm(&p, &k_node, &L, &N, T0 + 5u, &A), PAIR_OK);
    frame(PAIR_NARM_ARMED, 3000u);
    CHECK_EQ(bench_pair_state(&p), PAIR_ARMED);
    CHECK(!A.srv_safe && !A.refused && !A.error);
    /* A role change from a held ARM: the ARMED frame of the old roles is
     * no evidence; the card waits for a SAFE first, and gives up at its
     * deadline. */
    const pair_need_t surf = { .node_roles = LINK_ARM_SURFACE };
    const pair_need_t thr = { .node_roles = LINK_ARM_THROTTLE };
    setup(1000u);
    CHECK_EQ(bench_pair_arm(&p, &surf, &L, &N, T0, &A), PAIR_OK);
    frame(PAIR_NARM_ARMED, 2000u);
    CHECK_EQ(bench_pair_state(&p), PAIR_ARMED);
    CHECK_EQ(bench_pair_arm(&p, &thr, &L, &N, T0 + 2005u, &A), PAIR_OK);
    frame(PAIR_NARM_ARMED, 2100u);
    CHECK_EQ(bench_pair_state(&p), PAIR_CARD);
    frame(PAIR_NARM_ARMED, 2005u + PAIR_CARD_MS);
    CHECK(A.srv_safe && A.refused);
    CHECK_EQ(p.why, PAIR_CARD_TIMEOUT);
}

int main(void)
{
    RUN(a_card_waits_whatever_the_chip_says);
    RUN(the_safe_frame_the_arm_was_judged_on_opens_the_card);
    RUN(an_armed_read_at_the_card_s_deadline_is_late_not_taken);
    RUN(the_arm_s_power_judges_the_node_s_own_set_point);
    RUN(a_fault_after_the_stop_s_reset_is_a_new_error);
    RUN(the_current_frame_s_live_output_makes_the_node_involved);
    RUN(a_stop_or_panel_lost_on_the_node_ends_the_card);
    RUN(a_held_node_that_goes_down_ends_the_hold);
    RUN(the_chip_shows_the_node_s_power_on_a_safe_bench);
    RUN(one_srv_arm_a_hold_and_none_while_the_card_waits);
    RUN(the_card_taken_at_9999ms_and_given_up_at_11000ms);
    RUN(the_card_s_wait_across_the_clock_s_wrap);
    RUN(ask_end_and_arm_failed_end_the_card);
    RUN(a_card_ended_by_arm_failed_keeps_the_nodes_reason);
    RUN(a_stale_node_during_the_card_ends_it_at_its_limit);
    RUN(a_stop_or_disarm_during_the_card_wins);
    RUN(local_armed_and_the_node_needed_is_refused_with_no_write);
    RUN(node_then_local_is_additive);
    RUN(a_run_of_both_arms_the_node_first_and_the_local_bench_after);
    RUN(other_node_roles_take_both_to_safe_and_open_the_card_again);
    RUN(every_switch_to_safe_takes_both);
    RUN(a_failed_arm_keeps_the_nodes_reason_and_other_errors_none);
    RUN(the_node_s_reports_are_one_error_each);
    RUN(the_panel_s_own_stop_on_the_node_is_no_error);
    RUN(a_node_armed_unasked_is_safe_and_an_error);
    RUN(the_arm_switches_the_run_s_power_after_its_hold_and_no_more);
    RUN(the_rail_reads_run_within_3000ms_of_the_acknowledged_on);
    RUN(one_late_window_rides_in_10s_and_a_second_is_an_error);
    RUN(a_node_absent_or_on_another_board_refuses_with_no_fall_back);
    RUN(the_accept_card_accepts_without_arming);
    RUN(the_chip_follows_each_iomcu_s_reported_state);
    RUN(a_batch_keeps_the_order_of_safe_and_arm);
    RUN(null_arguments_do_nothing);
    return test_summary("bench_pair");
}
