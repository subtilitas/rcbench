/**
 * @file
 * @brief The servo node's ARM card (firmware/node/main/servo/node_srv_ask.c)
 *         with its policy (node_srv_policy.c).
 *
 * The failures this is about: an ARM over Bluetooth LE that arms without
 * the 2s hold on the node, a card that outlives a release, its 10s, the
 * link or a STOP, a hold that confirms a later card than the one it
 * started on, and a latch that a central's KEEPALIVEs end by themselves.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "link_pages_control.h"
#include "node_srv_ask.h"
#include "node_srv_policy.h"

#include <string.h>

/** @brief A central's address. */
static const uint8_t k_addr[6] = { 0x20, 0x5B, 0x4F, 0x3B, 0x01, 0x5C };

/**
 * @brief A node at @p t0: the IOmcu taken (board 4, 4.47), the all-off
 *        writes done, a central connected and its first KEEPALIVE.  The
 *        link is not accepted.
 * @param p  The state.
 * @param a  The card.
 * @param t0 The clock.
 */
static void linked_at(node_srv_pol_t *p, nsa_t *a, uint32_t t0)
{
    node_srv_out_t o;
    node_srv_pol_init(p, t0);
    nsa_init(a);
    node_srv_pol_answer(p, t0);
    CHECK(node_srv_pol_identity(p, 4u, 47u, 4u));
    node_srv_pol_step(p, t0, &o);
    node_srv_pol_off_done(p, o.off_gen);
    node_srv_pol_ble(p, t0, true);
    node_srv_pol_keepalive(p, t0, false);
    (void)node_srv_pol_events(p);
}

/**
 * @brief KEEPALIVEs and answers every 50ms from @p from to @p to, the
 *        policy and the card stepped at each.
 * @return The card's last close in the span, NSA_END_NONE for none.
 */
static nsa_end_t run(node_srv_pol_t *p, nsa_t *a, uint32_t from, uint32_t to)
{
    nsa_end_t last = NSA_END_NONE;
    for (uint32_t t = from; (int32_t)(to - t) >= 0; t += 50u) {
        node_srv_out_t o;
        node_srv_pol_keepalive(p, t, false);
        node_srv_pol_answer(p, t);
        node_srv_pol_step(p, t, &o);
        const nsa_end_t e = nsa_step(a, p, t);
        if (e != NSA_END_NONE) {
            last = e;
        }
    }
    return last;
}

TEST_CASE(an_arm_without_the_hold_arms_nothing)
{
    node_srv_pol_t p;
    nsa_t a;
    linked_at(&p, &a, 0u);
    nsa_request(&a, LINK_ARM_ALL, k_addr, 0u);
    CHECK(a.open);
    CHECK_EQ(a.roles, LINK_ARM_ALL);
    CHECK_EQ(memcmp(a.addr, k_addr, 6), 0);
    /* The central repeats its ARM and its KEEPALIVE: nothing arms, no
     * beat, the screen's ON refused. */
    for (uint32_t t = 0u; t < 9000u; t += 50u) {
        nsa_request(&a, LINK_ARM_ALL, k_addr, t);
        node_srv_out_t o;
        node_srv_pol_keepalive(&p, t, false);
        node_srv_pol_answer(&p, t);
        node_srv_pol_step(&p, t, &o);
        CHECK(!o.beat);
        CHECK_EQ(o.arm, 0u);
        CHECK_EQ(p.arm, NODE_SRV_SAFE);
        CHECK_EQ(node_srv_pol_power_on(&p, t), NODE_SRV_PW_NO_PANEL);
    }
}

TEST_CASE(the_hold_arms_and_accepts_the_link)
{
    node_srv_pol_t p;
    nsa_t a;
    linked_at(&p, &a, 0u);
    nsa_request(&a, LINK_ARM_ALL, k_addr, 0u);
    CHECK_EQ(run(&p, &a, 0u, 2000u), NSA_END_NONE);
    CHECK_EQ(node_srv_ask_confirm(&a, &p, a.seq, 2000u), NODE_SRV_ARM_OK);
    CHECK(!a.open);
    CHECK_EQ(a.last, NSA_END_HELD);
    CHECK_EQ(p.arm, NODE_SRV_ARM_WAIT);
    CHECK(p.accepted);
    node_srv_out_t o;
    node_srv_pol_step(&p, 2000u, &o);
    CHECK(o.beat);
    /* A second hold on the closed card arms nothing more. */
    node_srv_pol_safe(&p);
    CHECK_EQ(node_srv_ask_confirm(&a, &p, a.seq, 2010u), NODE_SRV_ARM_NO_PANEL);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
}

TEST_CASE(the_hold_ends_a_stop_latch_and_the_keepalive_does_not)
{
    node_srv_pol_t p;
    nsa_t a;
    linked_at(&p, &a, 0u);
    node_srv_pol_stop(&p, 10u);
    CHECK_EQ(p.panel, NODE_SRV_STOPPED);
    node_srv_out_t o;
    node_srv_pol_step(&p, 10u, &o);
    node_srv_pol_off_done(&p, o.off_gen);   /* the all-off writes answered */
    CHECK_EQ(run(&p, &a, 20u, 5000u), NSA_END_NONE);
    CHECK_EQ(p.panel, NODE_SRV_STOPPED);
    /* The card opens on a latched STOP: ending it is what it is for. */
    nsa_request(&a, LINK_ARM_ALL, k_addr, 5000u);
    CHECK_EQ(run(&p, &a, 5000u, 7000u), NSA_END_NONE);
    CHECK(a.open);
    CHECK_EQ(node_srv_ask_confirm(&a, &p, a.seq, 7000u), NODE_SRV_ARM_OK);
    CHECK_EQ(p.panel, NODE_SRV_LINKED);
}

TEST_CASE(a_release_before_2s_closes_the_card)
{
    node_srv_pol_t p;
    nsa_t a;
    linked_at(&p, &a, 0u);
    nsa_request(&a, LINK_ARM_ALL, k_addr, 0u);
    const uint8_t seq = a.seq;
    CHECK(nsa_close(&a, NSA_END_RELEASED));
    CHECK(!nsa_close(&a, NSA_END_SAFE));
    CHECK_EQ(a.last, NSA_END_RELEASED);
    CHECK_EQ(node_srv_ask_confirm(&a, &p, seq, 2000u), NODE_SRV_ARM_NO_PANEL);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
}

TEST_CASE(the_card_closes_at_10s_not_at_9999ms)
{
    node_srv_pol_t p;
    nsa_t a;
    linked_at(&p, &a, 0u);
    nsa_request(&a, LINK_ARM_ALL, k_addr, 100u);
    CHECK_EQ(nsa_left_s(&a, 100u), 10u);
    CHECK_EQ(nsa_left_s(&a, 1100u), 9u);
    CHECK_EQ(nsa_left_s(&a, 10099u), 1u);
    CHECK_EQ(run(&p, &a, 100u, 10050u), NSA_END_NONE);
    node_srv_pol_keepalive(&p, 10099u, false);
    CHECK_EQ(nsa_step(&a, &p, 10099u), NSA_END_NONE);
    CHECK_EQ(nsa_step(&a, &p, 10100u), NSA_END_TIMEOUT);
    CHECK_EQ(nsa_left_s(&a, 10100u), 0u);
    CHECK_EQ(node_srv_ask_confirm(&a, &p, a.seq, 10100u), NODE_SRV_ARM_NO_PANEL);
    /* A new ARM renews the 10s. */
    nsa_request(&a, LINK_ARM_ALL, k_addr, 10200u);
    CHECK_EQ(run(&p, &a, 10200u, 15000u), NSA_END_NONE);
    nsa_request(&a, LINK_ARM_SURFACE, k_addr, 15000u);
    CHECK_EQ(a.roles, LINK_ARM_SURFACE);
    CHECK_EQ(run(&p, &a, 15000u, 24950u), NSA_END_NONE);
    CHECK(a.open);
}

TEST_CASE(the_card_holds_across_the_wrap)
{
    node_srv_pol_t p;
    nsa_t a;
    const uint32_t t0 = 0xFFFFFFFFu - 4999u;
    linked_at(&p, &a, t0);
    nsa_request(&a, LINK_ARM_ALL, k_addr, t0);
    CHECK_EQ(run(&p, &a, t0, t0 + 9950u), NSA_END_NONE);
    node_srv_pol_keepalive(&p, t0 + 9999u, false);
    CHECK_EQ(nsa_step(&a, &p, t0 + 9999u), NSA_END_NONE);
    CHECK_EQ(nsa_step(&a, &p, t0 + 10000u), NSA_END_TIMEOUT);
}

TEST_CASE(a_link_loss_or_a_silent_keepalive_closes_the_card)
{
    node_srv_pol_t p;
    nsa_t a;
    linked_at(&p, &a, 0u);
    nsa_request(&a, LINK_ARM_ALL, k_addr, 0u);
    node_srv_pol_ble(&p, 500u, false);
    CHECK_EQ(nsa_step(&a, &p, 500u), NSA_END_LINK);
    CHECK_EQ(node_srv_ask_confirm(&a, &p, a.seq, 2000u), NODE_SRV_ARM_NO_PANEL);

    linked_at(&p, &a, 0u);
    nsa_request(&a, LINK_ARM_ALL, k_addr, 0u);
    CHECK_EQ(nsa_step(&a, &p, 299u), NSA_END_NONE);
    CHECK_EQ(nsa_step(&a, &p, 300u), NSA_END_LINK);

    /* The hold's end finds the link gone before the card's step did. */
    linked_at(&p, &a, 0u);
    nsa_request(&a, LINK_ARM_ALL, k_addr, 0u);
    const uint8_t seq = a.seq;
    node_srv_pol_ble(&p, 1990u, false);
    CHECK_EQ(node_srv_ask_confirm(&a, &p, seq, 2000u), NODE_SRV_ARM_NO_PANEL);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    CHECK_EQ(a.last, NSA_END_LINK);
}

TEST_CASE(a_stop_during_the_hold_closes_the_card_and_arms_nothing)
{
    node_srv_pol_t p;
    nsa_t a;
    linked_at(&p, &a, 0u);
    nsa_request(&a, LINK_ARM_ALL, k_addr, 0u);
    const uint8_t seq = a.seq;
    /* The STOP op: the caller closes the card as it takes the STOP. */
    node_srv_pol_stop(&p, 1000u);
    CHECK(nsa_close(&a, NSA_END_STOP));
    CHECK_EQ(node_srv_ask_confirm(&a, &p, seq, 2000u), NODE_SRV_ARM_NO_PANEL);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    CHECK_EQ(p.panel, NODE_SRV_STOPPED);

    /* A KEEPALIVE with the STOP flag: the card's step closes it, and a
     * hold that ends first finds the flag. */
    linked_at(&p, &a, 0u);
    nsa_request(&a, LINK_ARM_ALL, k_addr, 0u);
    node_srv_pol_keepalive(&p, 1000u, true);
    CHECK_EQ(nsa_step(&a, &p, 1000u), NSA_END_STOP);
    linked_at(&p, &a, 0u);
    nsa_request(&a, LINK_ARM_ALL, k_addr, 0u);
    node_srv_pol_keepalive(&p, 1990u, true);
    CHECK_EQ(node_srv_ask_confirm(&a, &p, a.seq, 2000u), NODE_SRV_ARM_STOP);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
}

TEST_CASE(a_hold_confirms_only_the_card_it_started_on)
{
    node_srv_pol_t p;
    nsa_t a;
    linked_at(&p, &a, 0u);
    nsa_request(&a, LINK_ARM_ALL, k_addr, 0u);
    const uint8_t first = a.seq;
    CHECK(nsa_close(&a, NSA_END_SAFE));
    nsa_request(&a, LINK_ARM_ALL, k_addr, 1000u);
    CHECK(a.seq != first);
    CHECK_EQ(node_srv_ask_confirm(&a, &p, first, 2000u), NODE_SRV_ARM_NO_PANEL);
    CHECK(a.open);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    CHECK_EQ(run(&p, &a, 1000u, 3000u), NSA_END_NONE);
    CHECK_EQ(node_srv_ask_confirm(&a, &p, a.seq, 3000u), NODE_SRV_ARM_OK);
}

TEST_CASE(a_changed_request_needs_a_new_hold)
{
    node_srv_pol_t p;
    nsa_t a;
    linked_at(&p, &a, 0u);
    nsa_request(&a, LINK_ARM_ALL, k_addr, 0u);
    const uint8_t first = a.seq;
    /* The same request again renews the card, the hold stands. */
    nsa_request(&a, LINK_ARM_ALL, k_addr, 500u);
    CHECK_EQ(a.seq, first);
    /* Other roles: a new card, the hold begun on the first confirms
     * nothing. */
    nsa_request(&a, 0x0002u, k_addr, 1000u);
    CHECK(a.seq != first);
    CHECK_EQ(run(&p, &a, 1000u, 3000u), NSA_END_NONE);
    CHECK_EQ(node_srv_ask_confirm(&a, &p, first, 3000u), NODE_SRV_ARM_NO_PANEL);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    /* Another central: a new card again. */
    static const uint8_t other[6] = { 0x20, 0x5B, 0x4F, 0x3B, 0x01, 0x5D };
    const uint8_t second = a.seq;
    nsa_request(&a, 0x0002u, other, 3000u);
    CHECK(a.seq != second);
    CHECK_EQ(node_srv_ask_confirm(&a, &p, second, 3000u), NODE_SRV_ARM_NO_PANEL);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
}

TEST_CASE(a_refused_arm_after_the_hold_leaves_the_node_safe)
{
    node_srv_pol_t p;
    nsa_t a;
    linked_at(&p, &a, 0u);
    nsa_request(&a, 0x0008u, k_addr, 0u);   /* no valid roles */
    CHECK_EQ(run(&p, &a, 0u, 2000u), NSA_END_NONE);
    CHECK_EQ(node_srv_ask_confirm(&a, &p, a.seq, 2000u), NODE_SRV_ARM_ROLES);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    CHECK(!p.accepted);
    nsa_request(&a, LINK_ARM_ALL, NULL, 2100u);
    static const uint8_t zero[6];
    CHECK_EQ(memcmp(a.addr, zero, 6), 0);
}

TEST_CASE(an_accept_hold_accepts_the_link_and_arms_nothing)
{
    node_srv_pol_t p;
    nsa_t a;
    linked_at(&p, &a, 0u);
    nsa_request_accept(&a, k_addr, 0u);
    CHECK(a.open);
    CHECK(a.accept);
    CHECK_EQ(run(&p, &a, 0u, 2000u), NSA_END_NONE);
    CHECK_EQ(node_srv_ask_confirm(&a, &p, a.seq, 2000u), NODE_SRV_ARM_OK);
    CHECK(!a.open);
    CHECK(p.accepted);
    CHECK(p.card);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    /* The heartbeat edges; CONTROL never carries an ARM. */
    for (uint32_t t = 2000u; t <= 4000u; t += 50u) {
        node_srv_out_t o;
        node_srv_pol_keepalive(&p, t, false);
        node_srv_pol_answer(&p, t);
        node_srv_pol_step(&p, t, &o);
        CHECK(o.beat);
        CHECK(!o.arm_write);
        CHECK_EQ(o.arm, 0u);
        CHECK_EQ(p.arm, NODE_SRV_SAFE);
    }
    CHECK_EQ(node_srv_pol_power_on(&p, 4000u), NODE_SRV_PW_OK);
}

TEST_CASE(an_accept_hold_ends_a_latch_once_the_off_writes_are_answered)
{
    node_srv_pol_t p;
    nsa_t a;
    linked_at(&p, &a, 0u);
    node_srv_pol_stop(&p, 10u);
    node_srv_out_t o;
    node_srv_pol_step(&p, 10u, &o);
    /* The all-off writes owed: refused, the latch stands. */
    nsa_request_accept(&a, k_addr, 20u);
    CHECK_EQ(node_srv_ask_confirm(&a, &p, a.seq, 20u), NODE_SRV_ARM_OFF_OWED);
    CHECK_EQ(p.panel, NODE_SRV_STOPPED);
    CHECK(!p.card);
    node_srv_pol_off_done(&p, o.off_gen);
    nsa_request_accept(&a, k_addr, 30u);
    CHECK_EQ(run(&p, &a, 30u, 2030u), NSA_END_NONE);
    CHECK_EQ(node_srv_ask_confirm(&a, &p, a.seq, 2030u), NODE_SRV_ARM_OK);
    CHECK_EQ(p.panel, NODE_SRV_LINKED);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
}

TEST_CASE(an_accept_is_refused_with_the_stop_flag_or_without_the_iomcu)
{
    node_srv_pol_t p;
    nsa_t a;
    linked_at(&p, &a, 0u);
    nsa_request_accept(&a, k_addr, 0u);
    node_srv_pol_keepalive(&p, 100u, true);
    CHECK_EQ(node_srv_ask_confirm(&a, &p, a.seq, 100u), NODE_SRV_ARM_STOP);
    CHECK(!p.card);
    CHECK_EQ(node_srv_pol_accept_card(&p, 100u), NODE_SRV_ARM_STOP);
    /* The IOmcu lost. */
    linked_at(&p, &a, 0u);
    node_srv_pol_keepalive(&p, 1000u, false);
    CHECK_EQ(node_srv_pol_accept_card(&p, 1000u), NODE_SRV_ARM_NO_IOMCU);
    CHECK(!p.accepted);
    /* No KEEPALIVE for 300ms. */
    linked_at(&p, &a, 0u);
    CHECK_EQ(node_srv_pol_accept_card(&p, 300u), NODE_SRV_ARM_NO_PANEL);
    CHECK_EQ(node_srv_pol_accept_card(&p, 299u), NODE_SRV_ARM_OK);
}

TEST_CASE(an_accept_card_closes_at_10s_and_never_confirms_an_arm)
{
    node_srv_pol_t p;
    nsa_t a;
    linked_at(&p, &a, 0u);
    nsa_request_accept(&a, k_addr, 0u);
    CHECK_EQ(run(&p, &a, 0u, 9950u), NSA_END_NONE);
    CHECK_EQ(run(&p, &a, 10000u, 10000u), NSA_END_TIMEOUT);
    /* An ARM card replaces an ACCEPT card: a hold begun on the ACCEPT
     * card confirms nothing. */
    nsa_request_accept(&a, k_addr, 10000u);
    const uint8_t acc = a.seq;
    nsa_request(&a, LINK_ARM_ALL, k_addr, 10100u);
    CHECK(a.seq != acc);
    CHECK(!a.accept);
    CHECK_EQ(node_srv_ask_confirm(&a, &p, acc, 10200u), NODE_SRV_ARM_NO_PANEL);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    CHECK(!p.accepted);
    /* And the reverse: an ACCEPT replaces an ARM card. */
    const uint8_t arm = a.seq;
    nsa_request_accept(&a, k_addr, 10300u);
    CHECK(a.seq != arm);
    CHECK_EQ(node_srv_ask_confirm(&a, &p, arm, 10400u), NODE_SRV_ARM_NO_PANEL);
    CHECK(!p.accepted);
    /* A second ACCEPT from the same central renews the card. */
    const uint8_t again = a.seq;
    nsa_request_accept(&a, k_addr, 10500u);
    CHECK_EQ(a.seq, again);
    CHECK_EQ(run(&p, &a, 10550u, 10600u), NSA_END_NONE);
    CHECK_EQ(node_srv_ask_confirm(&a, &p, again, 10600u), NODE_SRV_ARM_OK);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    CHECK(p.card);
}

int main(void)
{
    RUN(an_arm_without_the_hold_arms_nothing);
    RUN(the_hold_arms_and_accepts_the_link);
    RUN(the_hold_ends_a_stop_latch_and_the_keepalive_does_not);
    RUN(a_release_before_2s_closes_the_card);
    RUN(the_card_closes_at_10s_not_at_9999ms);
    RUN(the_card_holds_across_the_wrap);
    RUN(a_link_loss_or_a_silent_keepalive_closes_the_card);
    RUN(a_stop_during_the_hold_closes_the_card_and_arms_nothing);
    RUN(a_hold_confirms_only_the_card_it_started_on);
    RUN(a_changed_request_needs_a_new_hold);
    RUN(a_refused_arm_after_the_hold_leaves_the_node_safe);
    RUN(an_accept_hold_accepts_the_link_and_arms_nothing);
    RUN(an_accept_hold_ends_a_latch_once_the_off_writes_are_answered);
    RUN(an_accept_is_refused_with_the_stop_flag_or_without_the_iomcu);
    RUN(an_accept_card_closes_at_10s_and_never_confirms_an_arm);
    return test_summary("node_srv_ask");
}
