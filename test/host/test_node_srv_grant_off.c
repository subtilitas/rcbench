/**
 * @file test_node_srv_grant_off.c
 * @brief An OFF pressed on the servo node against what a central sends after
 *        it (nsg_off_here() of node_srv_grant.c, node_srv_grant_rig.h).
 *
 * The failures this is about: an ON of a hold from before the press; a run
 * that switches its port on again later; the row's next port; a raise under
 * the run; a throttle that goes up; and a new hold that is refused.
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_pages_control.h"
#include "node_srv_grant_rig.h"

/** @brief The nsg_step() of @p t.  @return Whether S3's ON is refused. */
static bool s3_kept(uint32_t t)
{
    (void)nsg_step(&g, &p, t);
    return nsg_off_keeps(&g, 1u << 2);
}

/* RAIL OFF stands for every port, PORT OFF for its own.  Without a grant the
 * ON of a hold from before is refused until 2500ms after the press, each
 * output by its own press, across the clock's wrap. */
TEST_CASE(an_off_here_holds_for_the_time_of_a_new_hold)
{
    CHECK_EQ(NSG_OFF_MS, 2500u);            /* a hold, and 500ms of its way */
    const uint32_t t0 = 0xFFFFFC00u;
    linked_at(t0);
    nsg_off_here(&g, &p, 1u << 2, 0u, t0);
    CHECK(!nsg_off_keeps(&g, 1u << 1) && !nsg_off_keeps(&g, RCNODE_SPT_RAIL));
    nsg_off_here(&g, &p, 1u << 1, 0u, t0 + 700u);
    CHECK(s3_kept(t0 + NSG_OFF_MS - 1u));
    CHECK(!s3_kept(t0 + NSG_OFF_MS));
    CHECK(nsg_off_keeps(&g, 1u << 1));
    (void)nsg_step(&g, &p, t0 + 700u + NSG_OFF_MS);
    CHECK(!nsg_off_keeps(&g, 0xFFFFu));
    nsg_off_here(&g, &p, RCNODE_SPT_RAIL, 0u, t0 + 4000u);
    for (unsigned k = 0u; k < RCNODE_SRV_CH; ++k) {
        CHECK(nsg_off_keeps(&g, (uint16_t)(1u << k)));
    }
    CHECK(nsg_off_keeps(&g, RCNODE_SPT_RAIL));
    CHECK(nsg_mv_ok(&g, 8400u));            /* a port given back */
    CHECK(s3_kept(t0 + 4000u + NSG_OFF_MS - 1u));
    CHECK(!s3_kept(t0 + 4000u + NSG_OFF_MS));
    CHECK(!nsg_off_keeps(&g, 0xFFFFu));
}

/* Under a standing grant of either kind the OFF holds for the rest of that
 * run; the grant and ARMED stay, and only the next grant ends it. */
TEST_CASE(an_off_here_holds_until_the_next_grant)
{
    for (unsigned i = 0u; i < 2u; ++i) {
        panel_granted();
        CHECK_EQ(arm_go(7u, 2000u), NODE_SRV_ARM_OK);
        p.arm = NODE_SRV_ARMED;
        nsg_off_here(&g, &p, i == 0u ? RCNODE_SPT_RAIL : 1u << 2, 0u, 2000u);
        CHECK(g.on);
        CHECK_EQ(p.arm, NODE_SRV_ARMED);
        CHECK(!nsg_take_off(&g, &p));
        const nsg_go_t was = go_of(7u);
        CHECK_EQ(gone(&was, 20000u), NSG_GO_KEPT);  /* the run's word */
        CHECK(s3_kept(20000u));
        CHECK_EQ(nsg_off_keeps(&g, RCNODE_SPT_RAIL), i == 0u);
        CHECK_EQ(nsg_mv_ok(&g, 5000u), i == 1u);    /* the rail's set point */
        CHECK(nsg_run_end(&g, true, 20000u));
        CHECK(!s3_kept(20000u));
        node_srv_pol_safe(&p);
        (void)run(20000u, 20100u);
        const nsg_go_t next = go_of(8u);
        CHECK_EQ(gone(&next, 20100u), NSG_GO_TAKEN);
        CHECK(!s3_kept(20100u));
        CHECK(nsg_mv_ok(&g, 5000u));
    }
    linked_at(0u);                          /* the RUN card's */
    granted_at(0u);
    nsg_off_here(&g, &p, 1u << 2, 0u, 2000u);
    session(2000u);
    CHECK(s3_kept(7000u));
}

/* The row's next GRANT, by the hold of before: refused on the way to the port
 * pressed OFF, taken for another port and 2500ms after the press. */
TEST_CASE(a_grant_on_its_way_is_refused_after_an_off_here)
{
    for (unsigned i = 0u; i < 4u; ++i) {
        panel_granted();
        CHECK(nsg_run_end(&g, true, 2000u));
        nsg_off_here(&g, &p, i == 0u   ? RCNODE_SPT_RAIL
                             : i == 1u ? 1u << 0 : 1u << 2, 0u, 2000u);
        const uint32_t t = 2000u + (i == 3u ? NSG_OFF_MS : NSG_OFF_MS - 1u);
        (void)run(2000u, 4450u);
        p.ka_ms = t;
        p.answer_ms = t;
        const nsg_go_t o = go_of(8u);
        CHECK_EQ(gone(&o, t), i == 1u || i == 3u ? NSG_GO_TAKEN
                                                 : NSG_GO_REFUSED);
        CHECK(!nsg_take_off(&g, &p) || p.arm == NODE_SRV_SAFE);
    }
}

/* The THROTTLE goes to 0 with an OFF that covers it and stays there, over an
 * ARM of a hold that ran at the press too; a new hold's ARM frees it. */
TEST_CASE(an_off_here_takes_the_throttle_to_0)
{
    linked_at(0u);
    node_srv_arm_why_t why = NODE_SRV_ARM_OK;
    CHECK_EQ(nsg_arm(&g, &a, &p, LINK_ARM_ALL, k_addr, true, true, 0u, &why),
             NSG_ARM_TAKEN);
    p.arm = NODE_SRV_ARMED;
    node_srv_pol_throttle(&p, 0u, 0u);
    node_srv_pol_throttle(&p, 10u, 3000u);
    nsg_off_here(&g, &p, 1u << 4, 1u << 5, 20u);    /* no throttle there */
    node_srv_pol_throttle(&p, 30u, 4000u);
    CHECK_EQ(p.thr, 4000u);
    nsg_off_here(&g, &p, 1u << 5, 1u << 5, 40u);
    CHECK_EQ(p.thr, 0u);                            /* at the press */
    node_srv_out_t out;
    node_srv_pol_step(&p, 45u, &out);
    CHECK_EQ(out.throttle, 0u);
    node_srv_pol_throttle(&p, 50u, 4000u);
    CHECK_EQ(p.thr, 0u);
    CHECK_EQ(p.thr_ms, 50u);                        /* and does not age */
    for (uint32_t t = 140u; t <= 2540u; t += 1200u) {
        node_srv_pol_safe(&p);
        (void)run(t, t);
        CHECK_EQ(nsg_arm(&g, &a, &p, LINK_ARM_ALL, k_addr, true, true, t, &why),
                 NSG_ARM_TAKEN);
        p.arm = NODE_SRV_ARMED;
        node_srv_pol_throttle(&p, t, 0u);
        node_srv_pol_throttle(&p, t, 2000u);
        CHECK_EQ(p.thr, t < 2540u ? 0u : 2000u);
    }
}

/* The panel says 4000 all along and ARMs the roles that stand: the node stays
 * at 0 until it said 0, by an ARM of a bond and by a card's hold. */
TEST_CASE(a_throttle_freed_by_an_arm_starts_with_a_0)
{
    for (unsigned i = 0u; i < 2u; ++i) {
        linked_at(0u);
        node_srv_arm_why_t why = NODE_SRV_ARM_OK;
        CHECK_EQ(nsg_arm(&g, &a, &p, LINK_ARM_ALL, k_addr, true, true, 0u,
                         &why), NSG_ARM_TAKEN);
        p.arm = NODE_SRV_ARMED;
        node_srv_pol_throttle(&p, 0u, 0u);
        node_srv_pol_throttle(&p, 10u, 4000u);
        nsg_off_here(&g, &p, 1u << 5, 1u << 5, 20u);
        const uint32_t t = 3000u;
        p.ka_ms = t;
        p.answer_ms = t;
        node_srv_pol_throttle(&p, t, 4000u);
        const nsg_arm_t r = nsg_arm(&g, &a, &p, LINK_ARM_ALL, k_addr, true,
                                    i == 0u, t, &why);
        CHECK_EQ(r, i == 0u ? NSG_ARM_TAKEN : NSG_ARM_CARD);
        if (i == 1u) {
            CHECK_EQ(nsg_hold(&g, &a, &p, a.seq, t), NODE_SRV_ARM_OK);
        }
        CHECK_EQ(p.arm, NODE_SRV_ARMED);
        node_srv_pol_throttle(&p, t, 4000u);
        CHECK_EQ(p.thr, 0u);
        node_srv_pol_throttle(&p, t, 0u);
        node_srv_pol_throttle(&p, t, 4000u);
        CHECK_EQ(p.thr, 4000u);
    }
}

int main(void)
{
    RUN(an_off_here_holds_for_the_time_of_a_new_hold);
    RUN(an_off_here_holds_until_the_next_grant);
    RUN(a_grant_on_its_way_is_refused_after_an_off_here);
    RUN(an_off_here_takes_the_throttle_to_0);
    RUN(a_throttle_freed_by_an_arm_starts_with_a_0);
    return test_summary("node_srv_grant_off");
}
