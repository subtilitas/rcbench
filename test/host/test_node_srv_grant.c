/*
 * The servo node's run grant (firmware/node/main/node_srv_grant.c) with
 * its card (node_srv_ask.c) and policy (node_srv_policy.c): one 2s hold on
 * the RUN card arms a LIMIT RUN or RUDDER AUTO on a node port for its
 * whole run.
 *
 * The failures this is about: a run's second ARM that asks the card again;
 * a grant that outlives the run's end, a STOP, a latch, the link, the
 * IOmcu or 30000ms of SAFE; a grant another central, other roles or an ARM
 * outside the run can use; a grant that ends a latch.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "link_pages.h"
#include "node_srv_ask.h"
#include "node_srv_grant.h"
#include "node_srv_policy.h"

#include <string.h>

/** @brief The panel's address, and another central's. */
static const uint8_t k_addr[6] = { 0x20, 0x5B, 0x4F, 0x3B, 0x01, 0x5C };
static const uint8_t k_other[6] = { 0x21, 0x5B, 0x4F, 0x3B, 0x01, 0x5C };

static node_srv_pol_t p;
static nsa_t a;
static nsg_t g;

/** @brief A node at @p t0: the IOmcu taken (board 4, 4.47), the all-off
 *         writes done, the panel connected and its first KEEPALIVE. */
static void linked_at(uint32_t t0)
{
    node_srv_out_t o;
    node_srv_pol_init(&p, t0);
    nsa_init(&a);
    nsg_init(&g);
    node_srv_pol_answer(&p, t0);
    CHECK(node_srv_pol_identity(&p, 4u, 47u, 4u));
    node_srv_pol_step(&p, t0, &o);
    node_srv_pol_off_done(&p, o.off_gen);
    node_srv_pol_ble(&p, t0, true);
    node_srv_pol_keepalive(&p, t0, false);
    (void)node_srv_pol_events(&p);
}

/** @brief KEEPALIVEs and answers every 50ms from @p from to @p to, the
 *         policy, the card and the grant stepped at each.
 *  @return The grant's last end in the span. */
static nsg_end_t run(uint32_t from, uint32_t to)
{
    nsg_end_t last = NSG_END_NONE;
    for (uint32_t t = from; (int32_t)(to - t) >= 0; t += 50u) {
        node_srv_out_t o;
        node_srv_pol_keepalive(&p, t, false);
        node_srv_pol_answer(&p, t);
        node_srv_pol_step(&p, t, &o);
        if (o.off) {
            node_srv_pol_off_done(&p, o.off_gen);
        }
        (void)nsa_step(&a, &p, t);
        const nsg_end_t e = nsg_step(&g, &p, t);
        if (e != NSG_END_NONE) {
            last = e;
        }
    }
    return last;
}

/** @brief The run's first ARM at @p t: the RUN card and its 2s hold. */
static void granted_at(uint32_t t)
{
    bool carded = false;
    CHECK_EQ(nsg_run(&g, &a, &p, LINK_ARM_SURFACE, k_addr, t, &carded),
             NODE_SRV_ARM_OK);
    CHECK(carded);
    CHECK(a.open);
    CHECK(a.run);
    CHECK(!g.on);
    (void)run(t, t + 2000u);
    CHECK_EQ(nsg_hold(&g, &a, &p, a.seq, t + 2000u), NODE_SRV_ARM_OK);
    CHECK(g.on);
    CHECK_EQ(g.roles, LINK_ARM_SURFACE);
    CHECK(p.arm != NODE_SRV_SAFE);
}

/** @brief A programmer session: SAFE from the panel, 5000ms of it. */
static void session(uint32_t t)
{
    node_srv_pol_safe(&p);
    (void)nsa_close(&a, NSA_END_SAFE);
    (void)run(t, t + 5000u);
}

TEST_CASE(a_second_arm_inside_the_run_takes_no_card)
{
    linked_at(0u);
    granted_at(0u);
    const uint8_t seq = a.seq;
    /* Six sessions, each an ARM again: no card opens, each arms. */
    uint32_t t = 3000u;
    for (int i = 0; i < 6; ++i) {
        session(t);
        t += 5050u;
        CHECK_EQ(p.arm, NODE_SRV_SAFE);
        bool carded = true;
        CHECK_EQ(nsg_run(&g, &a, &p, LINK_ARM_SURFACE, k_addr, t, &carded),
                 NODE_SRV_ARM_OK);
        CHECK(!carded);
        CHECK(!a.open);
        CHECK_EQ(a.seq, seq);
        CHECK(p.arm != NODE_SRV_SAFE);
        (void)run(t, t + 1000u);
        t += 1050u;
    }
    CHECK_EQ(g.arms, 6u);
    CHECK(g.on);
}

TEST_CASE(an_arm_after_the_runs_end_needs_the_card)
{
    linked_at(0u);
    granted_at(0u);
    session(3000u);
    CHECK(nsg_end(&g, NSG_END_RUN));
    CHECK_EQ(g.last, NSG_END_RUN);
    CHECK(!nsg_end(&g, NSG_END_RUN));       /* once */
    bool carded = false;
    CHECK_EQ(nsg_run(&g, &a, &p, LINK_ARM_SURFACE, k_addr, 8100u, &carded),
             NODE_SRV_ARM_OK);
    CHECK(carded);
    CHECK(a.open);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
}

TEST_CASE(a_stop_between_sessions_ends_the_grant)
{
    /* STOP taken by the pump. */
    linked_at(0u);
    granted_at(0u);
    session(3000u);
    node_srv_pol_stop(&p, 8100u);
    CHECK_EQ(nsg_step(&g, &p, 8100u), NSG_END_STOP);
    CHECK(!g.on);
    bool carded = false;
    (void)nsg_run(&g, &a, &p, LINK_ARM_SURFACE, k_addr, 8150u, &carded);
    CHECK(carded);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    CHECK_EQ(p.panel, NODE_SRV_STOPPED);      /* the latch stands */
    /* The STOP flag on a KEEPALIVE, before any step: the RUN ARM itself
     * sees it. */
    linked_at(0u);
    granted_at(0u);
    session(3000u);
    node_srv_pol_keepalive(&p, 8100u, true);
    carded = false;
    (void)nsg_run(&g, &a, &p, LINK_ARM_SURFACE, k_addr, 8100u, &carded);
    CHECK(carded);
    CHECK_EQ(g.last, NSG_END_STOP);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
}

TEST_CASE(the_link_the_iomcu_and_30000ms_of_safe_end_the_grant)
{
    /* The link's end. */
    linked_at(0u);
    granted_at(0u);
    node_srv_pol_ble(&p, 2500u, false);
    node_srv_pol_card_lost(&p);
    CHECK_EQ(nsg_step(&g, &p, 2500u), NSG_END_LINK);
    /* PANEL LOST: no KEEPALIVE for 300ms. */
    linked_at(0u);
    granted_at(0u);
    node_srv_out_t o;
    node_srv_pol_step(&p, 2400u, &o);
    CHECK_EQ(nsg_step(&g, &p, 2400u), NSG_END_LINK);
    /* The IOmcu silent 1000ms. */
    linked_at(0u);
    granted_at(0u);
    for (uint32_t t = 2050u; t <= 3100u; t += 50u) {
        node_srv_pol_keepalive(&p, t, false);
        node_srv_pol_step(&p, t, &o);
    }
    CHECK(p.iomcu_lost);
    CHECK_EQ(nsg_step(&g, &p, 3100u), NSG_END_IOMCU);
    /* SAFE 29999ms rides, 30000ms ends it. */
    linked_at(0u);
    granted_at(0u);
    node_srv_pol_safe(&p);
    (void)run(2050u, 2050u);
    CHECK_EQ(g.safe_ms, 2050u);
    CHECK_EQ(run(2100u, 2050u + NSG_SAFE_MS - 50u), NSG_END_NONE);
    CHECK_EQ(nsg_step(&g, &p, 2050u + NSG_SAFE_MS - 1u), NSG_END_NONE);
    CHECK(g.on);
    CHECK_EQ(nsg_step(&g, &p, 2050u + NSG_SAFE_MS), NSG_END_SAFE);
}

TEST_CASE(nothing_outside_the_run_uses_the_grant)
{
    /* Another central's RUN: the grant ends, its card opens. */
    linked_at(0u);
    granted_at(0u);
    session(3000u);
    bool carded = false;
    (void)nsg_run(&g, &a, &p, LINK_ARM_SURFACE, k_other, 8100u, &carded);
    CHECK(carded);
    CHECK_EQ(g.last, NSG_END_OTHER);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    /* Other roles: the same. */
    linked_at(0u);
    granted_at(0u);
    session(3000u);
    (void)nsg_run(&g, &a, &p, LINK_ARM_ALL, k_addr, 8100u, &carded);
    CHECK(carded);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    /* A plain ARM card's hold grants nothing. */
    linked_at(0u);
    nsa_request(&a, LINK_ARM_SURFACE, k_addr, 0u);
    (void)run(0u, 2000u);
    CHECK_EQ(nsg_hold(&g, &a, &p, a.seq, 2000u), NODE_SRV_ARM_OK);
    CHECK(!g.on);
    session(2050u);
    (void)nsg_run(&g, &a, &p, LINK_ARM_SURFACE, k_addr, 7100u, &carded);
    CHECK(carded);
    /* A hold on a stale card number grants nothing. */
    linked_at(0u);
    (void)nsg_run(&g, &a, &p, LINK_ARM_SURFACE, k_addr, 0u, &carded);
    CHECK(nsg_hold(&g, &a, &p, (uint8_t)(a.seq + 1u), 2000u) != NODE_SRV_ARM_OK);
    CHECK(!g.on);
}

TEST_CASE(a_refused_granted_arm_ends_the_grant)
{
    linked_at(0u);
    granted_at(0u);
    /* The all-off writes owed: the policy refuses the granted ARM. */
    session(3000u);
    p.off_owed = true;
    bool carded = true;
    CHECK(nsg_run(&g, &a, &p, LINK_ARM_SURFACE, k_addr, 8100u, &carded)
          != NODE_SRV_ARM_OK);
    CHECK(!carded);
    CHECK(!g.on);
    CHECK_EQ(g.last, NSG_END_REFUSED);
}

int main(void)
{
    RUN(a_second_arm_inside_the_run_takes_no_card);
    RUN(an_arm_after_the_runs_end_needs_the_card);
    RUN(a_stop_between_sessions_ends_the_grant);
    RUN(the_link_the_iomcu_and_30000ms_of_safe_end_the_grant);
    RUN(nothing_outside_the_run_uses_the_grant);
    RUN(a_refused_granted_arm_ends_the_grant);
    return test_summary("node_srv_grant");
}
