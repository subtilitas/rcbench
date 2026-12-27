/**
 * @file node_srv_grant_rig.h
 * @brief The servo node's run grant (node_srv_grant.c) with its card and
 *        policy, for test_node_srv_grant.c and test_node_srv_grant_off.c: a
 *        node with a taken IOmcu, its panel, the RUN card's grant and the
 *        panel's.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "greatest.h"

#include "link_pages_control.h"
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
static inline void linked_at(uint32_t t0)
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
static inline nsg_end_t run(uint32_t from, uint32_t to)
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
static inline void granted_at(uint32_t t)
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
static inline void session(uint32_t t)
{
    node_srv_pol_safe(&p);
    (void)nsa_close(&a, NSA_END_SAFE);
    (void)run(t, t + 5000u);
}

/** @brief The grant of run @p n: S3 at 5.00V and 4.80V. */
static inline nsg_go_t go_of(uint16_t n)
{
    const nsg_go_t o = { .run = n, .roles = LINK_ARM_SURFACE,
                         .mv = { 4800u, 5000u }, .port = 3u };
    return o;
}

/** @brief The node linked, accepted by a card once, SAFE at @p t0 + 2000. */
static inline void accepted_at(uint32_t t0)
{
    linked_at(t0);
    nsa_request_accept(&a, k_addr, t0);
    (void)run(t0, t0 + 2000u);
    CHECK_EQ(nsg_hold(&g, &a, &p, a.seq, t0 + 2000u), NODE_SRV_ARM_OK);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
}

/** @brief A GRANT with everything in order.  @return How it went. */
static inline nsg_gone_t gone(const nsg_go_t *o, uint32_t t)
{
    return nsg_go(&g, &p, o, k_addr, true, true, t);
}

/** @brief Run 7 granted at 2000ms on a fresh node. */
static inline void panel_granted(void)
{
    accepted_at(0u);
    const nsg_go_t o = go_of(7u);
    CHECK_EQ(gone(&o, 2000u), NSG_GO_TAKEN);
    CHECK(g.on && g.by_panel && !a.open);
}

/** @brief Run @p n's ARM: nothing else on, 5.00V. */
static inline node_srv_arm_why_t arm_go(uint16_t n, uint32_t t)
{
    return nsg_run_go(&g, &p, n, k_addr, 0u, 5000u, t);
}
