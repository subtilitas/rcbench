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
 * And an ARM outside a run (nsg_arm()): a bonded central in APP MODE that
 * still gets the card, or any other central that gets none; a link
 * encrypted without a stored bond, an authenticated one with a short key,
 * or APP MODE off that arms without the card; a direct ARM that passes
 * the STOP flag, a stale KEEPALIVE or a silent IOmcu; a latch a KEEPALIVE
 * alone ends.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "link_pages.h"
#include "node_srv_ask.h"
#include "node_srv_bond.h"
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

/* ------------------------------------------- the panel's own 2s hold */

/** @brief The grant of run @p n: S3 at 5.00V and 4.80V. */
static nsg_go_t go_of(uint16_t n)
{
    const nsg_go_t o = { .run = n, .roles = LINK_ARM_SURFACE,
                         .mv = { 4800u, 5000u }, .port = 3u };
    return o;
}

/** @brief The node linked, accepted by a card once, SAFE at @p t0 + 2000. */
static void accepted_at(uint32_t t0)
{
    linked_at(t0);
    nsa_request_accept(&a, k_addr, t0);
    (void)run(t0, t0 + 2000u);
    CHECK_EQ(nsg_hold(&g, &a, &p, a.seq, t0 + 2000u), NODE_SRV_ARM_OK);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
}

/** @brief A GRANT with everything in order.  @return How it went. */
static nsg_gone_t gone(const nsg_go_t *o, uint32_t t)
{
    return nsg_go(&g, &p, o, k_addr, true, true, t);
}

/** @brief Run 7 granted at 2000ms on a fresh node. */
static void panel_granted(void)
{
    accepted_at(0u);
    const nsg_go_t o = go_of(7u);
    CHECK_EQ(gone(&o, 2000u), NSG_GO_TAKEN);
    CHECK(g.on && g.by_panel && !a.open);
}

/** @brief Run @p n's ARM: nothing else on, 5.00V. */
static node_srv_arm_why_t arm_go(uint16_t n, uint32_t t)
{
    return nsg_run_go(&g, &p, n, k_addr, 0u, 5000u, t);
}

TEST_CASE(a_panels_grant_arms_its_run_and_never_opens_a_card)
{
    panel_granted();
    CHECK_EQ(p.arm, NODE_SRV_SAFE);                 /* it arms nothing */
    CHECK_EQ(arm_go(7u, 2000u), NODE_SRV_ARM_OK);
    CHECK(p.arm != NODE_SRV_SAFE);
    session(2050u);
    CHECK_EQ(arm_go(7u, 7050u), NODE_SRV_ARM_OK);   /* after a session too */
    CHECK_EQ(g.arms, 2u);
    CHECK(!a.open);
    /* The run's end: its number is used up, no card either. */
    session(7100u);
    CHECK(nsg_end(&g, NSG_END_RUN));
    CHECK(!nsg_take_off(&g, &p));                   /* SAFE already */
    CHECK_EQ(arm_go(7u, 12100u), NODE_SRV_ARM_NO_GRANT);
    CHECK_EQ(p.arm_why, (uint8_t)NODE_SRV_ARM_NO_GRANT);
    const nsg_go_t again = go_of(7u);
    CHECK_EQ(gone(&again, 12100u), NSG_GO_REFUSED);
    CHECK(!a.open && !g.on);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    const nsg_go_t next = go_of(8u);                /* a new hold */
    CHECK_EQ(gone(&next, 12100u), NSG_GO_TAKEN);
}

TEST_CASE(a_grant_is_refused_as_a_whole_short_of_any_condition)
{
    for (unsigned i = 0u; i < 11u; ++i) {
        accepted_at(0u);
        const nsg_go_t o = go_of(7u);
        const bool free_ok = i != 0u;       /* no bond, or APP MODE off */
        const bool mv_ok = i != 1u;         /* a set point past the node's */
        switch (i) {
        case 2u: p.card = false; break;     /* the link not accepted */
        case 3u: p.ka_stop = true; break;
        case 4u: p.panel = NODE_SRV_STOPPED; break;
        case 5u: p.panel = NODE_SRV_PANEL_LOST; break;
        case 6u: p.iomcu_lost = true; break;
        case 7u: p.off_owed = true; break;
        case 8u: CHECK_EQ(node_srv_pol_arm(&p, 2000u, LINK_ARM_SURFACE),
                          NODE_SRV_ARM_OK); break;
        case 9u: p.ble = false; break;
        default: break;
        }
        const bool all = i == 10u;
        CHECK_EQ(nsg_go(&g, &p, &o, k_addr, free_ok, mv_ok, 2000u),
                 all ? NSG_GO_TAKEN : NSG_GO_REFUSED);
        CHECK_EQ(g.on, all);
        CHECK(!a.open);
        if (!all) {                         /* its number is gone with it */
            CHECK_EQ(gone(&o, 2000u), NSG_GO_REFUSED);
            CHECK_EQ(arm_go(7u, 2000u), NODE_SRV_ARM_NO_GRANT);
        }
    }
}

TEST_CASE(a_grant_binds_the_port_and_every_raise)
{
    panel_granted();
    CHECK(nsg_on_ok(&g, RCNODE_SPT_RAIL, 5000u));
    CHECK(nsg_on_ok(&g, 1u << 2, 4000u));           /* lower is taken */
    CHECK(!nsg_on_ok(&g, 1u << 1, 5000u));
    CHECK(!nsg_on_ok(&g, RCNODE_SPT_RAIL | (1u << 8), 5000u));
    CHECK(!nsg_on_ok(&g, RCNODE_SPT_RAIL, 5001u));
    CHECK(!nsg_on_ok(&g, RCNODE_SPT_RAIL, 0u));    /* not known */
    CHECK(nsg_mv_ok(&g, 4800u) && nsg_mv_ok(&g, 5000u));
    CHECK(!nsg_mv_ok(&g, 4900u) && !nsg_mv_ok(&g, 6000u) && !nsg_mv_ok(&g, 0u));
    /* The run's ARM with another port on, over 5.00V, or by another
     * central: refused, and the grant is over with every output off. */
    for (unsigned i = 0u; i < 4u; ++i) {
        panel_granted();
        CHECK_EQ(nsg_run_go(&g, &p, i == 3u ? 8u : 7u, i == 2u ? k_other : k_addr,
                            i == 0u ? (1u << 2) | 1u : 1u << 2,
                            i == 1u ? 6000u : 5000u, 2000u),
                 NODE_SRV_ARM_NO_GRANT);
        CHECK(!g.on);
        CHECK_EQ(p.arm, NODE_SRV_SAFE);
        CHECK(nsg_take_off(&g, &p));
        CHECK(!nsg_take_off(&g, &p));               /* once */
    }
    /* No grant of this kind binds nothing. */
    nsg_init(&g);
    CHECK(nsg_on_ok(&g, 1u << 1, 8400u) && nsg_mv_ok(&g, 8400u));
}

/* A run may stay SAFE for minutes: a question waits up to 5min.  Its word
 * every 5000ms keeps the grant; 30000ms without it end it, ARMED too. */
TEST_CASE(the_runs_word_keeps_the_grant_through_5min_of_safe)
{
    panel_granted();
    const nsg_go_t o = go_of(7u);
    uint32_t t = 2000u;
    for (; t < 2000u + 300000u; t += 5000u) {
        CHECK_EQ(gone(&o, t), NSG_GO_KEPT);
        CHECK_EQ(run(t, t + 4950u), NSG_END_NONE);
    }
    CHECK_EQ(arm_go(7u, t), NODE_SRV_ARM_OK);       /* 5min later */
    p.arm = NODE_SRV_ARMED;
    CHECK_EQ(gone(&o, t), NSG_GO_KEPT);
    CHECK_EQ(run(t, t + NSG_WORD_MS - 50u), NSG_END_NONE);
    CHECK(p.arm != NODE_SRV_SAFE);
    CHECK_EQ(run(t + NSG_WORD_MS, t + NSG_WORD_MS), NSG_END_WORD);
    CHECK(nsg_take_off(&g, &p));
    CHECK_EQ(gone(&o, t + NSG_WORD_MS), NSG_GO_REFUSED);    /* too late */
}

TEST_CASE(a_word_that_differs_is_refused_and_ends_the_grant)
{
    for (unsigned i = 0u; i < 6u; ++i) {
        panel_granted();
        CHECK_EQ(arm_go(7u, 2000u), NODE_SRV_ARM_OK);
        nsg_go_t o = go_of(7u);
        switch (i) {
        case 0u: o.port = 4u; break;
        case 1u: o.mv[1] = 6000u; break;
        case 2u: o.mv[2] = 6000u; break;
        case 3u: o.roles = LINK_ARM_THROTTLE; break;
        case 4u: o.run = 8u; break;                 /* another run, ARMED */
        default: break;
        }
        CHECK_EQ(nsg_go(&g, &p, &o, i == 5u ? k_other : k_addr, true, true, 2050u),
                 NSG_GO_REFUSED);
        CHECK(!g.on);
        CHECK(nsg_take_off(&g, &p));
        node_srv_pol_off(&p);
        CHECK_EQ(p.arm, NODE_SRV_SAFE);
        CHECK(p.off_owed);
    }
}

TEST_CASE(a_panels_grant_ends_with_everything_that_ends_a_run)
{
    for (unsigned i = 0u; i < 8u; ++i) {
        panel_granted();
        CHECK_EQ(arm_go(7u, 2000u), NODE_SRV_ARM_OK);
        switch (i) {
        case 0u: node_srv_pol_stop(&p, 2050u); break;       /* either side */
        case 1u: node_srv_pol_keepalive(&p, 2050u, true); break;
        case 2u: node_srv_pol_ble(&p, 2050u, false); break; /* the link */
        case 3u: p.iomcu_lost = true; break;
        case 4u: CHECK(nsg_bond(&g, &p, true, false)); break;   /* APP MODE off */
        case 5u: CHECK(nsg_bond(&g, &p, false, true)); break;   /* forgotten */
        case 6u: (void)nsg_arm(&g, &a, &p, LINK_ARM_SURFACE, k_addr, true, true,
                               2050u, NULL); break;
        default: nsg_init(&g); break;       /* the node restarted: RAM */
        }
        (void)nsg_step(&g, &p, 2050u);
        CHECK(!g.on);
        if (i == 4u || i == 5u) {
            CHECK(nsg_take_off(&g, &p));
        }
        if (i != 7u) {
            const nsg_go_t o = go_of(7u);
            CHECK_EQ(gone(&o, 2100u), NSG_GO_REFUSED);
        }
        CHECK_EQ(arm_go(7u, 2100u), NODE_SRV_ARM_NO_GRANT);
        CHECK(!a.open);
    }
    panel_granted();
    CHECK(!nsg_bond(&g, &p, true, true));
    CHECK(g.on);
}

/* --------------------------------------- ACCEPT without the node's card */

/* A new link and a STOP: the bond in APP MODE is accepted with no hold on
 * the node, nothing armed and nothing granted; without either the card. */
TEST_CASE(a_paired_panel_is_accepted_without_the_card_and_arms_nothing)
{
    linked_at(0u);
    CHECK(!p.card && !p.accepted);
    CHECK_EQ(nsg_accept(&g, &a, &p, k_addr, true, 0u), NSG_ACC_TAKEN);
    CHECK(p.card && p.accepted && !a.open);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    CHECK(!g.on);
    CHECK_EQ(node_srv_pol_power_on(&p, 0u), NODE_SRV_PW_OK);
    /* A run stands; a STOP ends it and the acceptance's latch.  The next
     * ACCEPT ends the latch, never the grant's end. */
    const nsg_go_t o = go_of(7u);
    CHECK_EQ(gone(&o, 0u), NSG_GO_TAKEN);
    node_srv_pol_stop(&p, 50u);
    CHECK(nsg_stop(&g));
    (void)run(50u, 100u);
    CHECK_EQ(p.panel, NODE_SRV_STOPPED);
    CHECK_EQ(nsg_accept(&g, &a, &p, k_addr, true, 100u), NSG_ACC_TAKEN);
    CHECK_EQ(p.panel, NODE_SRV_LINKED);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    CHECK_EQ(arm_go(7u, 100u), NODE_SRV_ARM_NO_GRANT);
    CHECK_EQ(gone(&o, 100u), NSG_GO_REFUSED);
    /* Not a bond, APP MODE off, or a node without GRANT: the card. */
    linked_at(0u);
    CHECK_EQ(nsg_accept(&g, &a, &p, k_addr, false, 0u), NSG_ACC_CARD);
    CHECK(a.open && a.accept && !p.card && !p.accepted);
    CHECK_EQ(nsg_accept_step(&g, &a, &p, 50u), NSG_ACC_NONE);
}

TEST_CASE(an_accept_waits_2000ms_for_the_off_writes_and_no_stop_passes_it)
{
    linked_at(0u);
    p.off_owed = true;
    CHECK_EQ(nsg_accept(&g, &a, &p, k_addr, true, 0u), NSG_ACC_WAITS);
    CHECK(!p.card && !a.open);
    p.off_owed = false;
    CHECK_EQ(nsg_accept_step(&g, &a, &p, 50u), NSG_ACC_TAKEN);
    CHECK_EQ(nsg_accept_step(&g, &a, &p, 60u), NSG_ACC_NONE);   /* once */
    linked_at(0u);
    CHECK_EQ(nsg_accept(&g, &a, &p, k_addr, true, 0u), NSG_ACC_TAKEN);
    p.card = p.accepted = false;
    p.off_owed = true;
    CHECK_EQ(nsg_accept(&g, &a, &p, k_addr, true, 0u), NSG_ACC_WAITS);
    p.ka_ms = NSG_ACCEPT_MS;                    /* the panel is there */
    p.answer_ms = NSG_ACCEPT_MS;
    CHECK_EQ(nsg_accept_step(&g, &a, &p, NSG_ACCEPT_MS - 1u), NSG_ACC_WAITS);
    CHECK_EQ(nsg_accept_step(&g, &a, &p, NSG_ACCEPT_MS), NSG_ACC_REFUSED);
    CHECK(!p.card && !a.open);
    /* A STOP while it waits ends it; the STOP flag refuses it. */
    CHECK_EQ(nsg_accept(&g, &a, &p, k_addr, true, NSG_ACCEPT_MS), NSG_ACC_WAITS);
    (void)nsg_end(&g, NSG_END_STOP);
    p.off_owed = false;
    CHECK_EQ(nsg_accept_step(&g, &a, &p, NSG_ACCEPT_MS), NSG_ACC_NONE);
    CHECK(!p.card);
    p.ka_stop = true;
    CHECK_EQ(nsg_accept(&g, &a, &p, k_addr, true, NSG_ACCEPT_MS), NSG_ACC_REFUSED);
}

/* What APP MODE gave, APP MODE takes: the acceptance and a run with it at
 * once, every output off.  An acceptance held on the node stays. */
TEST_CASE(app_mode_off_ends_an_acceptance_without_a_hold_and_its_run)
{
    for (unsigned i = 0u; i < 4u; ++i) {
        linked_at(0u);
        if (i < 2u) {
            CHECK_EQ(nsg_accept(&g, &a, &p, k_addr, true, 0u), NSG_ACC_TAKEN);
            const nsg_go_t o = go_of(7u);
            CHECK_EQ(gone(&o, 0u), NSG_GO_TAKEN);
            CHECK_EQ(arm_go(7u, 0u), NODE_SRV_ARM_OK);
        } else {                /* an ARM without the card accepts as well */
            CHECK_EQ(nsg_arm(&g, &a, &p, LINK_ARM_SURFACE, k_addr, true, true, 0u,
                             NULL), NSG_ARM_TAKEN);
        }
        CHECK(!nsg_bond(&g, &p, true, true));
        CHECK(nsg_bond(&g, &p, i % 2u == 0u, i % 2u != 0u));
        CHECK(!g.on && !p.card && !p.accepted);
        CHECK_EQ(p.arm, NODE_SRV_SAFE);
        CHECK(p.off_owed);
        CHECK(!nsg_bond(&g, &p, false, false));     /* once */
    }
    accepted_at(0u);                                /* held on the card */
    CHECK(!nsg_bond(&g, &p, true, false));
    CHECK(p.card && p.accepted);
    CHECK_EQ(nsg_arm(&g, &a, &p, LINK_ARM_SURFACE, k_addr, true, true, 2000u,
                     NULL), NSG_ARM_TAKEN);
    CHECK(!nsg_bond(&g, &p, true, false));
    /* A free acceptance held afterwards is one held on the node. */
    linked_at(0u);
    CHECK_EQ(nsg_accept(&g, &a, &p, k_addr, true, 0u), NSG_ACC_TAKEN);
    nsa_request_accept(&a, k_addr, 0u);
    (void)run(0u, 2000u);
    CHECK_EQ(nsg_hold(&g, &a, &p, a.seq, 2000u), NODE_SRV_ARM_OK);
    CHECK(!nsg_bond(&g, &p, true, false));
    CHECK(p.card);
}

/* An older panel sends no GRANT: its RUN begin opens the card, bonded and
 * in APP MODE or not, and never uses a panel's grant that stands. */
TEST_CASE(a_run_begin_without_a_number_asks_the_card)
{
    panel_granted();
    bool carded = false;
    CHECK_EQ(nsg_run(&g, &a, &p, LINK_ARM_SURFACE, k_addr, 2050u, &carded),
             NODE_SRV_ARM_OK);
    CHECK(carded && a.open && !g.on);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    /* And the card's grant is none of a number. */
    linked_at(0u);
    granted_at(0u);
    CHECK_EQ(arm_go(7u, 2100u), NODE_SRV_ARM_NO_GRANT);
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

/** @brief A bond's link security: encrypted, authenticated, keys stored,
 *         16 bytes. */
static const nbd_sec_t k_bond = { true, true, true, NBD_KEY_BYTES };

/**
 * @brief An ARM outside a run from @p addr at @p t, with the bond the
 *        node judges from @p sec.
 * @return nsg_arm()'s answer; *why_out its reason.
 */
static nsg_arm_t arm_from(const nbd_sec_t *sec, bool app_mode,
                          const uint8_t addr[6], uint32_t t,
                          node_srv_arm_why_t *why_out)
{
    return nsg_arm(&g, &a, &p, LINK_ARM_ALL, addr, nbd_bonded(sec), app_mode,
                   t, why_out);
}

/** @brief The policy's step at @p t: whether the heartbeat edges. */
static bool beat_at(uint32_t t)
{
    node_srv_out_t o;
    node_srv_pol_step(&p, t, &o);
    return o.beat;
}

TEST_CASE(a_bonded_central_in_app_mode_arms_without_the_card)
{
    linked_at(0u);
    CHECK(!beat_at(0u));                 /* not accepted yet */
    node_srv_arm_why_t why = NODE_SRV_ARM_ROLES;
    CHECK_EQ(arm_from(&k_bond, true, k_addr, 10u, &why), NSG_ARM_TAKEN);
    CHECK_EQ(why, NODE_SRV_ARM_OK);
    CHECK(!a.open);
    CHECK_EQ(p.arm, NODE_SRV_ARM_WAIT);
    CHECK_EQ(p.roles, LINK_ARM_ALL);
    CHECK(p.accepted);
    CHECK(p.card);                       /* its SRV_POWER ON is taken */
    CHECK(beat_at(10u));
    /* A card open before (the same central's ARM while unbonded) closes. */
    linked_at(0u);
    CHECK_EQ(arm_from(&(nbd_sec_t){ 0 }, true, k_addr, 0u, NULL), NSG_ARM_CARD);
    CHECK(a.open);
    const uint8_t seq = a.seq;
    CHECK_EQ(arm_from(&k_bond, true, k_addr, 50u, NULL), NSG_ARM_TAKEN);
    CHECK(!a.open);
    CHECK_EQ(a.last, NSA_END_APP);
    CHECK_EQ(a.seq, seq);
    /* An ARM outside a run ends a run's grant either way. */
    linked_at(0u);
    granted_at(0u);
    session(3000u);
    CHECK_EQ(arm_from(&k_bond, true, k_addr, 8100u, NULL), NSG_ARM_TAKEN);
    CHECK(!g.on);
    CHECK_EQ(g.last, NSG_END_OTHER);
}

TEST_CASE(an_unbonded_central_gets_the_card)
{
    static const nbd_sec_t open_link = { false, false, false, 0u };
    linked_at(0u);
    node_srv_arm_why_t why = NODE_SRV_ARM_ROLES;
    CHECK_EQ(arm_from(&open_link, true, k_addr, 10u, &why), NSG_ARM_CARD);
    CHECK_EQ(why, NODE_SRV_ARM_OK);
    CHECK(a.open);
    CHECK(!a.accept);
    CHECK_EQ(a.roles, LINK_ARM_ALL);
    CHECK_EQ(memcmp(a.addr, k_addr, sizeof k_addr), 0);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    CHECK(!p.accepted);
    CHECK(!p.card);
    CHECK(!beat_at(10u));
    /* The card's hold arms as before. */
    (void)run(50u, 2050u);
    CHECK_EQ(nsg_hold(&g, &a, &p, a.seq, 2050u), NODE_SRV_ARM_OK);
    CHECK(p.arm != NODE_SRV_SAFE);
}

TEST_CASE(a_bond_with_app_mode_off_gets_the_card)
{
    linked_at(0u);
    node_srv_arm_why_t why = NODE_SRV_ARM_ROLES;
    CHECK_EQ(arm_from(&k_bond, false, k_addr, 10u, &why), NSG_ARM_CARD);
    CHECK_EQ(why, NODE_SRV_ARM_OK);
    CHECK(a.open);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    CHECK(!p.accepted);
    CHECK(!beat_at(10u));
}

TEST_CASE(a_link_short_of_a_bond_gets_the_card)
{
    /* Each field one short of a bond: encrypted without stored keys,
     * without MITM protection, with a 15-byte key, or keys without the
     * encryption. */
    const nbd_sec_t shy[] = {
        { true, true, false, NBD_KEY_BYTES },
        { true, false, true, NBD_KEY_BYTES },
        { true, true, true, NBD_KEY_BYTES - 1u },
        { false, true, true, NBD_KEY_BYTES },
    };
    for (size_t i = 0; i < sizeof shy / sizeof shy[0]; ++i) {
        linked_at(0u);
        CHECK_EQ(arm_from(&shy[i], true, k_addr, 10u, NULL), NSG_ARM_CARD);
        CHECK(a.open);
        CHECK_EQ(p.arm, NODE_SRV_SAFE);
        CHECK(!p.accepted);
    }
    /* NULL is no link at all. */
    CHECK(!nbd_bonded(NULL));
}

TEST_CASE(the_stop_flag_holds_a_bond_off_until_its_own_arm)
{
    linked_at(0u);
    CHECK_EQ(arm_from(&k_bond, true, k_addr, 0u, NULL), NSG_ARM_TAKEN);
    CHECK(beat_at(0u));
    /* A STOP from any source latches. */
    node_srv_pol_keepalive(&p, 100u, true);
    CHECK_EQ(p.panel, NODE_SRV_STOPPED);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    CHECK(!beat_at(100u));
    /* While the last KEEPALIVE carries the flag the ARM is refused, and no
     * card opens in its place. */
    node_srv_arm_why_t why = NODE_SRV_ARM_OK;
    CHECK_EQ(arm_from(&k_bond, true, k_addr, 120u, &why), NSG_ARM_REFUSED);
    CHECK_EQ(why, NODE_SRV_ARM_STOP);
    CHECK(!a.open);
    CHECK_EQ(p.panel, NODE_SRV_STOPPED);
    /* KEEPALIVEs without the flag for 5000ms, the all-off writes
     * answered: they end nothing. */
    for (uint32_t t = 150u; t <= 5150u; t += 50u) {
        node_srv_out_t o;
        node_srv_pol_keepalive(&p, t, false);
        node_srv_pol_answer(&p, t);
        node_srv_pol_step(&p, t, &o);
        CHECK(!o.beat);
        node_srv_pol_off_done(&p, o.off_gen);
    }
    CHECK_EQ(p.panel, NODE_SRV_STOPPED);
    CHECK(!p.ka_stop);
    /* The central's own ARM ends the latch. */
    CHECK_EQ(arm_from(&k_bond, true, k_addr, 5150u, &why), NSG_ARM_TAKEN);
    CHECK_EQ(p.panel, NODE_SRV_LINKED);
    CHECK(beat_at(5150u));
    /* A stall stop, the console's or the screen's STOP: the same. */
    node_srv_pol_stall(&p);
    CHECK(!beat_at(5160u));
    node_srv_out_t o;
    node_srv_pol_step(&p, 5160u, &o);
    node_srv_pol_off_done(&p, o.off_gen);
    node_srv_pol_keepalive(&p, 5200u, false);
    CHECK(!beat_at(5200u));
    CHECK_EQ(arm_from(&k_bond, true, k_addr, 5200u, NULL), NSG_ARM_TAKEN);
    CHECK(beat_at(5200u));
}

TEST_CASE(a_bond_during_panel_lost)
{
    linked_at(0u);
    CHECK_EQ(arm_from(&k_bond, true, k_addr, 0u, NULL), NSG_ARM_TAKEN);
    /* 299ms without a KEEPALIVE rides, 300ms latches PANEL LOST. */
    CHECK(beat_at(299u));
    CHECK(!beat_at(300u));
    CHECK_EQ(p.panel, NODE_SRV_PANEL_LOST);
    /* The ARM with the last KEEPALIVE 300ms old: refused, no card. */
    node_srv_out_t o;
    node_srv_pol_step(&p, 300u, &o);
    node_srv_pol_off_done(&p, o.off_gen);
    node_srv_pol_answer(&p, 300u);
    node_srv_arm_why_t why = NODE_SRV_ARM_OK;
    CHECK_EQ(arm_from(&k_bond, true, k_addr, 300u, &why), NSG_ARM_REFUSED);
    CHECK_EQ(why, NODE_SRV_ARM_NO_PANEL);
    CHECK(!a.open);
    /* A KEEPALIVE again: PANEL LOST stands, the heartbeat stays low. */
    node_srv_pol_keepalive(&p, 350u, false);
    CHECK(!beat_at(350u));
    CHECK_EQ(p.panel, NODE_SRV_PANEL_LOST);
    /* The ARM 1ms after it: taken, the latch ends. */
    CHECK_EQ(arm_from(&k_bond, true, k_addr, 351u, &why), NSG_ARM_TAKEN);
    CHECK_EQ(p.panel, NODE_SRV_LINKED);
    CHECK(beat_at(351u));
    /* The IOmcu silent 1000ms: refused as the card's hold would be. */
    linked_at(0u);
    for (uint32_t t = 50u; t <= 1000u; t += 50u) {
        node_srv_pol_keepalive(&p, t, false);
        (void)beat_at(t);
    }
    CHECK(p.iomcu_lost);
    CHECK_EQ(arm_from(&k_bond, true, k_addr, 1000u, &why), NSG_ARM_REFUSED);
    CHECK_EQ(why, NODE_SRV_ARM_NO_IOMCU);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    /* The all-off writes owed: refused. */
    linked_at(0u);
    p.off_owed = true;
    CHECK_EQ(arm_from(&k_bond, true, k_addr, 10u, &why), NSG_ARM_REFUSED);
    CHECK_EQ(why, NODE_SRV_ARM_OFF_OWED);
}

TEST_CASE(a_second_central_starts_unaccepted)
{
    linked_at(0u);
    CHECK_EQ(arm_from(&k_bond, true, k_addr, 0u, NULL), NSG_ARM_TAKEN);
    CHECK(beat_at(0u));
    /* The first central leaves: PANEL LOST, its acceptance ends. */
    node_srv_pol_ble(&p, 100u, false);
    node_srv_pol_card_lost(&p);
    CHECK(!beat_at(100u));
    CHECK_EQ(p.panel, NODE_SRV_PANEL_LOST);
    CHECK(!p.accepted);
    CHECK(!p.card);
    node_srv_out_t o;
    node_srv_pol_step(&p, 100u, &o);
    node_srv_pol_off_done(&p, o.off_gen);
    /* A second central without a bond: its KEEPALIVEs end nothing, its
     * ARM opens the card with its own address. */
    node_srv_pol_ble(&p, 200u, true);
    node_srv_pol_answer(&p, 200u);
    node_srv_pol_keepalive(&p, 200u, false);
    CHECK(!beat_at(200u));
    CHECK_EQ(arm_from(&(nbd_sec_t){ 0 }, true, k_other, 210u, NULL),
             NSG_ARM_CARD);
    CHECK(a.open);
    CHECK_EQ(memcmp(a.addr, k_other, sizeof k_other), 0);
    CHECK_EQ(p.panel, NODE_SRV_PANEL_LOST);
    CHECK(!beat_at(210u));
    /* The same central bonded (it paired in the window): no card. */
    CHECK_EQ(arm_from(&k_bond, true, k_other, 260u, NULL), NSG_ARM_TAKEN);
    CHECK(!a.open);
    CHECK_EQ(p.panel, NODE_SRV_LINKED);
    CHECK(beat_at(260u));
}

/* ---------------------------------------------------------------- arm_why */

/** @brief A new ARM from the unbonded central: its card opens, the reason clears. */
static void clears_on_the_next_attempt(uint32_t t)
{
    static const nbd_sec_t open_link = { false, false, false, 0u };
    CHECK_EQ(arm_from(&open_link, true, k_addr, t, NULL), NSG_ARM_CARD);
    CHECK_EQ(p.arm_why, 0u);
}

TEST_CASE(each_refused_arm_records_its_code_and_the_next_attempt_clears_it)
{
    node_srv_arm_why_t why = NODE_SRV_ARM_OK;
    /* 1: no KEEPALIVE within 300ms. */
    linked_at(0u);
    CHECK_EQ(arm_from(&k_bond, true, k_addr, 400u, &why), NSG_ARM_REFUSED);
    CHECK_EQ(why, NODE_SRV_ARM_NO_PANEL);
    CHECK_EQ(p.arm_why, 1u);
    clears_on_the_next_attempt(410u);
    /* 2: the STOP flag on the last KEEPALIVE. */
    linked_at(0u);
    node_srv_pol_keepalive(&p, 10u, true);
    CHECK_EQ(arm_from(&k_bond, true, k_addr, 20u, &why), NSG_ARM_REFUSED);
    CHECK_EQ(p.arm_why, 2u);
    clears_on_the_next_attempt(30u);
    /* 3: the IOmcu not taken. */
    linked_at(0u);
    CHECK(!node_srv_pol_identity(&p, 3u, 10u, 3u));
    CHECK_EQ(arm_from(&k_bond, true, k_addr, 20u, &why), NSG_ARM_REFUSED);
    CHECK_EQ(p.arm_why, 3u);
    clears_on_the_next_attempt(30u);
    /* 4: roles that are none. */
    linked_at(0u);
    CHECK_EQ(nsg_arm(&g, &a, &p, 0u, k_addr, true, true, 20u, &why),
             NSG_ARM_REFUSED);
    CHECK_EQ(p.arm_why, 4u);
    clears_on_the_next_attempt(30u);
    /* 5: the all-off writes owed. */
    linked_at(0u);
    node_srv_pol_off_refused(&p);
    CHECK_EQ(arm_from(&k_bond, true, k_addr, 20u, &why), NSG_ARM_REFUSED);
    CHECK_EQ(p.arm_why, 5u);
    clears_on_the_next_attempt(30u);
    /* 6: another ARM waits. */
    linked_at(0u);
    CHECK_EQ(arm_from(&k_bond, true, k_addr, 10u, &why), NSG_ARM_TAKEN);
    CHECK_EQ(p.arm_why, 0u);
    CHECK_EQ(arm_from(&k_bond, true, k_addr, 20u, &why), NSG_ARM_REFUSED);
    CHECK_EQ(why, NODE_SRV_ARM_BUSY);
    CHECK_EQ(p.arm_why, 6u);
    /* Kept while no attempt comes. */
    (void)run(50u, 250u);
    CHECK_EQ(p.arm_why, 6u);
}

TEST_CASE(a_card_hold_that_fails_records_its_code)
{
    /* A hold on a card another card replaced: no panel. */
    linked_at(0u);
    CHECK_EQ(arm_from(&(nbd_sec_t){ 0 }, true, k_addr, 0u, NULL), NSG_ARM_CARD);
    const uint8_t seq = a.seq;
    CHECK_EQ(nsg_hold(&g, &a, &p, (uint8_t)(seq + 1u), 100u), NODE_SRV_ARM_NO_PANEL);
    CHECK_EQ(p.arm_why, 1u);
    /* The STOP flag came before the hold's end. */
    linked_at(0u);
    CHECK_EQ(arm_from(&(nbd_sec_t){ 0 }, true, k_addr, 0u, NULL), NSG_ARM_CARD);
    node_srv_pol_keepalive(&p, 100u, true);
    CHECK_EQ(nsg_hold(&g, &a, &p, a.seq, 100u), NODE_SRV_ARM_STOP);
    CHECK_EQ(p.arm_why, 2u);
    /* The policy's check at the hold: the all-off writes owed. */
    linked_at(0u);
    CHECK_EQ(arm_from(&(nbd_sec_t){ 0 }, true, k_addr, 0u, NULL), NSG_ARM_CARD);
    (void)run(50u, 2050u);
    node_srv_pol_off_refused(&p);
    CHECK_EQ(nsg_hold(&g, &a, &p, a.seq, 2050u), NODE_SRV_ARM_OFF_OWED);
    CHECK_EQ(p.arm_why, 5u);
    /* A taken hold leaves none. */
    linked_at(0u);
    CHECK_EQ(arm_from(&(nbd_sec_t){ 0 }, true, k_addr, 0u, NULL), NSG_ARM_CARD);
    (void)run(50u, 2050u);
    CHECK_EQ(nsg_hold(&g, &a, &p, a.seq, 2050u), NODE_SRV_ARM_OK);
    CHECK_EQ(p.arm_why, 0u);
}

TEST_CASE(a_refused_run_arm_records_its_code)
{
    linked_at(0u);
    granted_at(0u);
    session(3000u);
    p.off_owed = true;
    bool carded = true;
    CHECK_EQ(nsg_run(&g, &a, &p, LINK_ARM_SURFACE, k_addr, 8100u, &carded),
             NODE_SRV_ARM_OFF_OWED);
    CHECK(!carded);
    CHECK_EQ(p.arm_why, 5u);
    /* A RUN that opens its card clears the reason. */
    CHECK_EQ(nsg_run(&g, &a, &p, LINK_ARM_SURFACE, k_other, 8200u, &carded),
             NODE_SRV_ARM_OK);
    CHECK(carded);
    CHECK_EQ(p.arm_why, 0u);
}

/* STOP on the node, or its stall stop: the panel's ACCEPT is no answer to it
 * and opens the card.  Once the panel has stopped too, which a person there
 * resets, it is taken; the card's hold or an ARM ends it as before. */
TEST_CASE(a_stop_on_the_node_waits_for_the_panels_own)
{
    for (unsigned i = 0u; i < 4u; ++i) {
        linked_at(0u);
        CHECK_EQ(nsg_accept(&g, &a, &p, k_addr, true, 0u), NSG_ACC_TAKEN);
        if (i == 1u) {
            node_srv_pol_stall(&p);
        } else {
            node_srv_pol_stop(&p, 0u);
            node_srv_pol_stop_here(&p);
        }
        CHECK((node_srv_pol_events(&p) & (NODE_SRV_EV_STOP | NODE_SRV_EV_STALL)) != 0u);
        (void)run(0u, 100u);
        CHECK_EQ(p.panel, NODE_SRV_STOPPED);
        if (i == 2u) {
            CHECK_EQ(nsg_arm(&g, &a, &p, LINK_ARM_SURFACE, k_addr, true, true,
                             100u, NULL), NSG_ARM_TAKEN);
            CHECK(!p.stop_here);
            continue;
        }
        CHECK_EQ(nsg_accept(&g, &a, &p, k_addr, true, 100u), NSG_ACC_CARD);
        CHECK(a.open);
        CHECK_EQ(p.panel, NODE_SRV_STOPPED);
        if (i == 3u) {
            (void)run(100u, 2100u);
            CHECK_EQ(nsg_hold(&g, &a, &p, a.seq, 2100u), NODE_SRV_ARM_OK);
            CHECK(!p.stop_here);
            continue;
        }
        (void)nsa_close(&a, NSA_END_STOP);
        node_srv_pol_stop(&p, 150u);            /* the panel's STOP */
        CHECK_EQ(nsg_accept(&g, &a, &p, k_addr, true, 200u), NSG_ACC_TAKEN);
        CHECK_EQ(p.panel, NODE_SRV_LINKED);
    }
    /* Pressed while an ACCEPT waits for the all-off writes. */
    linked_at(0u);
    p.off_owed = true;
    CHECK_EQ(nsg_accept(&g, &a, &p, k_addr, true, 0u), NSG_ACC_WAITS);
    node_srv_pol_stop(&p, 10u);
    node_srv_pol_stop_here(&p);
    p.off_owed = false;
    CHECK_EQ(nsg_accept_step(&g, &a, &p, 20u), NSG_ACC_REFUSED);
    CHECK_EQ(nsg_accept_step(&g, &a, &p, 30u), NSG_ACC_NONE);
    CHECK_EQ(p.panel, NODE_SRV_STOPPED);
}

/** @brief Whether the node takes a central's ON, a raise to the grant's own
 *         set point and a THROTTLE; T_FAIL where the three differ. */
static bool takes(void)
{
    const bool on = nsg_on_ok(&g, 1u << 2, 5000u);
    CHECK_EQ(nsg_mv_ok(&g, 5000u), on);
    CHECK_EQ(nsg_thr_ok(&g), on);
    return on;
}

/* "No grant" is not "no bounds" on a link that worked by grants: one that
 * ended before its run did, or was refused, leaves a central's ON, raise and
 * THROTTLE refused until the next grant, an ARM or a card. */
TEST_CASE(a_grant_cut_short_leaves_nothing_open)
{
    for (unsigned i = 0u; i < 8u; ++i) {
        panel_granted();
        CHECK(takes());
        switch (i) {
        case 0u: CHECK(nsg_stop(&g)); break;
        case 1u: (void)run(2050u, 2000u + NSG_WORD_MS); break;
        case 2u: p.iomcu_lost = true;
                 CHECK_EQ(nsg_step(&g, &p, 2050u), NSG_END_IOMCU); break;
        case 3u: { nsg_go_t o = go_of(7u); o.port = 4u;
                 CHECK_EQ(gone(&o, 2050u), NSG_GO_REFUSED); break; }
        case 4u: p.off_owed = true;
                 CHECK_EQ(arm_go(7u, 2050u), NODE_SRV_ARM_OFF_OWED); break;
        case 5u: CHECK(nsg_run_end(&g, true, 2050u));   /* the run's end */
                 CHECK(takes());
                 CHECK(!nsg_stop(&g)); break;           /* between ports */
        case 6u: CHECK(nsg_run_end(&g, false, 2050u)); break;
        default: node_srv_pol_ble(&p, 2050u, false);
                 (void)nsg_step(&g, &p, 2050u); break;  /* a new link */
        }
        CHECK(!g.on);
        CHECK_EQ(takes(), i >= 6u);
        if (i != 0u) {
            continue;
        }
        node_srv_pol_stop(&p, 2050u);
        (void)run(2050u, 2100u);
        CHECK_EQ(nsg_accept(&g, &a, &p, k_addr, true, 2100u), NSG_ACC_TAKEN);
        CHECK(!takes());                        /* an ACCEPT opens nothing */
        const nsg_go_t o = go_of(8u);
        CHECK_EQ(gone(&o, 2100u), NSG_GO_TAKEN);
        CHECK(takes());
    }
    for (unsigned i = 0u; i < 2u; ++i) {        /* a latch between two runs */
        panel_granted();
        CHECK(nsg_run_end(&g, true, 2050u));
        if (i == 0u) {
            node_srv_pol_stall(&p);
        } else {
            p.panel = NODE_SRV_PANEL_LOST;
        }
        (void)nsg_step(&g, &p, 2050u);
        CHECK(!takes());
    }
    for (unsigned i = 0u; i < 2u; ++i) {        /* an ARM; a card */
        panel_granted();
        CHECK(nsg_stop(&g));
        if (i == 0u) {
            CHECK_EQ(nsg_arm(&g, &a, &p, LINK_ARM_SURFACE, k_addr, true, true,
                             2050u, NULL), NSG_ARM_TAKEN);
        } else {
            nsa_request_accept(&a, k_addr, 2050u);
            (void)run(2050u, 4050u);
            CHECK_EQ(nsg_hold(&g, &a, &p, a.seq, 4050u), NODE_SRV_ARM_OK);
        }
        CHECK(takes());
    }
    accepted_at(0u);                            /* the first GRANT refused */
    const nsg_go_t o = go_of(7u);
    CHECK(takes());
    CHECK_EQ(nsg_go(&g, &p, &o, k_addr, true, false, 2000u), NSG_GO_REFUSED);
    CHECK(!takes());
}

/* One link's numbers only go up, 1 after 65535.  A new link starts where it
 * likes, but not at the last one's. */
TEST_CASE(an_old_number_is_refused_within_a_link)
{
    static const struct { uint16_t was, now; bool ok, next_link; } k[] = {
        { 7u, 8u, true, true },         { 7u, 7u, false, false },
        { 7u, 6u, false, true },        { 7u, 1u, false, true },
        { 65535u, 1u, true, true },     { 1u, 65535u, false, true },
        { 7u, 32774u, true, true },     { 7u, 32775u, false, true },
        { 7u, 0u, false, false },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        for (unsigned fresh = 0u; fresh < 2u; ++fresh) {
            accepted_at(0u);
            nsg_go_t o = go_of(k[i].was);
            CHECK_EQ(gone(&o, 2000u), NSG_GO_TAKEN);
            CHECK(nsg_end(&g, NSG_END_RUN));
            if (fresh != 0u) {
                p.ble = false;
                (void)nsg_step(&g, &p, 2000u);
                p.ble = true;
            }
            o = go_of(k[i].now);
            const bool ok = fresh != 0u ? k[i].next_link : k[i].ok;
            if (gone(&o, 2000u) != (ok ? NSG_GO_TAKEN : NSG_GO_REFUSED)) {
                T_FAIL("%u after %u, new link %u", k[i].now, k[i].was, fresh);
            }
        }
    }
}

/* 30s without the run's word while SAFE, its rail on between two sessions:
 * the outputs go off as they do under ARMED. */
TEST_CASE(no_word_for_30s_takes_the_outputs_off_in_safe_too)
{
    panel_granted();
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    CHECK_EQ(run(2000u, 2000u + NSG_WORD_MS - 50u), NSG_END_NONE);
    CHECK(!nsg_take_off(&g, &p));
    CHECK_EQ(run(2000u + NSG_WORD_MS, 2000u + NSG_WORD_MS), NSG_END_WORD);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    CHECK(nsg_take_off(&g, &p));
    CHECK(!nsg_take_off(&g, &p));
}

/* Between two ports of a row the RUN page keeps the last port until the next
 * grant, the row's end, a STOP, a loss, the bond's end or 40000ms. */
TEST_CASE(the_row_shows_until_the_next_port_or_its_end)
{
    for (unsigned i = 0u; i < 8u; ++i) {
        bool next = true;
        panel_granted();
        CHECK_EQ(nsg_shown(&g, &next), 3u);
        CHECK(!next);
        CHECK(nsg_run_end(&g, true, 2050u));
        CHECK_EQ(run(2050u, 12050u), NSG_END_NONE);
        CHECK_EQ(nsg_shown(&g, &next), 3u);
        CHECK(next);
        uint8_t want = 0u;
        switch (i) {
        case 0u: { nsg_go_t o = go_of(8u); o.port = 5u; want = 5u;
                 CHECK_EQ(gone(&o, 12050u), NSG_GO_TAKEN); break; }
        case 1u: CHECK(!nsg_run_end(&g, false, 12050u)); break;
        case 2u: CHECK(!nsg_stop(&g)); break;
        case 3u: p.panel = NODE_SRV_PANEL_LOST;
                 (void)nsg_step(&g, &p, 12050u); break;
        case 4u: p.iomcu_lost = true;
                 (void)nsg_step(&g, &p, 12050u); break;
        case 5u: (void)nsg_bond(&g, &p, true, false); break;
        case 6u: (void)run(12050u, 2000u + NSG_ROW_MS);
                 CHECK_EQ(nsg_shown(&g, &next), 3u);
                 (void)run(2050u + NSG_ROW_MS, 2050u + NSG_ROW_MS); break;
        default: (void)nsg_accept(&g, &a, &p, k_addr, true, 12050u); break;
        }
        CHECK_EQ(nsg_shown(&g, &next), want);
        CHECK(!next);
    }
    nsg_init(&g);
    CHECK(!nsg_run_end(&g, true, 0u));          /* no grant, no row */
    bool next = true;
    CHECK_EQ(nsg_shown(&g, &next), 0u);
}

int main(void)
{
    RUN(a_grant_cut_short_leaves_nothing_open);
    RUN(an_old_number_is_refused_within_a_link);
    RUN(no_word_for_30s_takes_the_outputs_off_in_safe_too);
    RUN(the_row_shows_until_the_next_port_or_its_end);
    RUN(a_stop_on_the_node_waits_for_the_panels_own);
    RUN(a_second_arm_inside_the_run_takes_no_card);
    RUN(an_arm_after_the_runs_end_needs_the_card);
    RUN(a_panels_grant_arms_its_run_and_never_opens_a_card);
    RUN(a_grant_is_refused_as_a_whole_short_of_any_condition);
    RUN(a_grant_binds_the_port_and_every_raise);
    RUN(the_runs_word_keeps_the_grant_through_5min_of_safe);
    RUN(a_word_that_differs_is_refused_and_ends_the_grant);
    RUN(a_panels_grant_ends_with_everything_that_ends_a_run);
    RUN(a_run_begin_without_a_number_asks_the_card);
    RUN(a_paired_panel_is_accepted_without_the_card_and_arms_nothing);
    RUN(an_accept_waits_2000ms_for_the_off_writes_and_no_stop_passes_it);
    RUN(app_mode_off_ends_an_acceptance_without_a_hold_and_its_run);
    RUN(a_stop_between_sessions_ends_the_grant);
    RUN(the_link_the_iomcu_and_30000ms_of_safe_end_the_grant);
    RUN(nothing_outside_the_run_uses_the_grant);
    RUN(a_refused_granted_arm_ends_the_grant);
    RUN(a_bonded_central_in_app_mode_arms_without_the_card);
    RUN(an_unbonded_central_gets_the_card);
    RUN(a_bond_with_app_mode_off_gets_the_card);
    RUN(a_link_short_of_a_bond_gets_the_card);
    RUN(the_stop_flag_holds_a_bond_off_until_its_own_arm);
    RUN(a_bond_during_panel_lost);
    RUN(a_second_central_starts_unaccepted);
    RUN(each_refused_arm_records_its_code_and_the_next_attempt_clears_it);
    RUN(a_card_hold_that_fails_records_its_code);
    RUN(a_refused_run_arm_records_its_code);
    return test_summary("node_srv_grant");
}
