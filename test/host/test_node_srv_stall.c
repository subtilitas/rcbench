/**
 * @file
 * @brief The servo node's stall stop
 *         (firmware/node/main/servo/node_srv_stall.c), with the policy's stop
 *         (node_srv_policy.c) and the dispatch and the frame's event
 *         (node_srv_frame.c).
 *
 * The failures this is about: a stall taken 1mA under the threshold or one
 * window early; a stall missed at the threshold; a window without current
 * samples that keeps a row going; a channel outside the mask judged; a
 * rule set by a central nobody accepted on the node; a stop that leaves an
 * output on or names no channel; and a rule that outlives its link.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "link_pages_control.h"
#include "link_pages_sense_map.h"
#include "node_srv_frame.h"
#include "node_srv_policy.h"
#include "node_srv_stall.h"
#include "rcnode_sub.h"

#include <string.h>

/** @brief The IOmcu taken, no window yet. */
static void view(node_srv_view_t *v)
{
    memset(v, 0, sizeof *v);
    v->linked = true;
    v->board = NODE_SRV_IOMCU_BOARD_RSN9;
    v->id_gen = 1u;
}

/** @brief Channel @p k's entry register @p r. */
static uint16_t *sx(node_srv_view_t *v, unsigned k, unsigned r)
{
    uint16_t *page = k < LINK_SX_PER_PAGE ? v->win_a : v->win_b;
    return &page[LINK_SX_E(k % LINK_SX_PER_PAGE, r)];
}

/** @brief Window @p num on both pages with channel @p k at @p ma mA
 *         (current samples when @p cur); every other channel without. */
static void window(node_srv_view_t *v, uint16_t num, unsigned k, int16_t ma, bool cur)
{
    memset(v->win_a, 0, sizeof v->win_a);
    memset(v->win_b, 0, sizeof v->win_b);
    v->win_a[LINK_SX_WINDOW] = num;
    v->win_a[LINK_SX_FLAGS] = LINK_SX_HAVE;
    v->win_b[LINK_SX_WINDOW] = num;
    v->win_b[LINK_SX_FLAGS] = LINK_SX_HAVE;
    *sx(v, k, LINK_SX_E_MEAN_MA) = (uint16_t)ma;
    *sx(v, k, LINK_SX_E_FLAGS) = cur ? LINK_SX_E_CURRENT : 0u;
}

/** @brief An SRV_STALL write. */
static rcnode_ctl_t stall(uint16_t mask, uint16_t ma, uint8_t wins)
{
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_STALL;
    c.stall_mask = mask;
    c.stall_ma = ma;
    c.stall_wins = wins;
    return c;
}

/** @brief A rule on S3 at 2000mA for @p wins windows. */
static void rule(nstall_t *s, uint8_t wins)
{
    nstall_init(s);
    const rcnode_ctl_t c = stall(0x0004u, 2000u, wins);
    CHECK_EQ(nstall_set(s, &c, true), RCNODE_SOY_OK);
}

TEST_CASE(the_numbers_are_the_plans)
{
    CHECK_EQ(RCNODE_OP_SRV_STALL, 0x22u);
    CHECK_EQ(RCNODE_SEV_STALL, 0x80u);
    CHECK_EQ(NODE_SRV_EV_STALL, RCNODE_SEV_STALL);
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_SERVO, RCNODE_OP_SRV_STALL));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_POWER, RCNODE_OP_SRV_STALL));
}

TEST_CASE(the_write_round_trips_and_refuses_bit_9_and_its_ranges)
{
    uint8_t b[RCNODE_CTL_MAX];
    rcnode_ctl_t c = stall(0x01FFu, 32767u, 20u);
    /* Every byte written: a buffer of 0xA5 shows none of it. */
    memset(b, 0xA5, sizeof b);
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 6u);
    CHECK_EQ(b[6], 0xA5u);
    rcnode_ctl_t d;
    CHECK_EQ(rcnode_dec_ctl(b, 6u, &d), RCNODE_OK);
    CHECK_EQ(memcmp(&c, &d, sizeof c), 0);
    c = stall(0x0001u, 1u, 1u);
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 6u);
    c = stall(0x0200u, 2000u, 3u);              /* bit 9: no S10 */
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
    c = stall(0x0001u, 0u, 3u);
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
    c = stall(0x0001u, 32768u, 3u);
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
    c = stall(0x0001u, 2000u, 0u);
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
    c = stall(0x0001u, 2000u, 21u);
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
    c = stall(0u, 0u, 0u);                      /* the end: nothing judged */
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 6u);
    const uint8_t raw[7] = { RCNODE_OP_SRV_STALL, 0x01u, 0x00u, 0xD0u, 0x07u, 3u, 0u };
    CHECK_EQ(rcnode_dec_ctl(raw, 5u, &d), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_dec_ctl(raw, 7u, &d), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_dec_ctl(raw, 6u, &d), RCNODE_OK);
    const uint8_t bit9[6] = { RCNODE_OP_SRV_STALL, 0x00u, 0x02u, 0xD0u, 0x07u, 3u };
    CHECK_EQ(rcnode_dec_ctl(bit9, 6u, &d), RCNODE_ERR_RANGE);
}

TEST_CASE(one_ma_under_the_threshold_never_stops)
{
    nstall_t s;
    node_srv_view_t v;
    view(&v);
    rule(&s, 3u);
    for (uint16_t w = 1u; w <= 100u; ++w) {
        window(&v, w, 2u, 1999, true);
        CHECK_EQ(nstall_take(&s, &v), -1);
    }
}

TEST_CASE(at_the_threshold_windows_minus_1_does_not_stop_and_windows_does)
{
    static const uint8_t counts[3] = { 1u, 3u, 20u };
    for (unsigned i = 0; i < 3u; ++i) {
        nstall_t s;
        node_srv_view_t v;
        view(&v);
        rule(&s, counts[i]);
        for (uint16_t w = 1u; w < counts[i]; ++w) {
            window(&v, w, 2u, 2000, true);
            CHECK_EQ(nstall_take(&s, &v), -1);
        }
        window(&v, counts[i], 2u, 2000, true);
        CHECK_EQ(nstall_take(&s, &v), 2);
        CHECK(!s.on);
        CHECK_EQ(s.stops, 1u);
        /* The rule ended with its stop. */
        window(&v, (uint16_t)(counts[i] + 1u), 2u, 5000, true);
        CHECK_EQ(nstall_take(&s, &v), -1);
    }
}

TEST_CASE(a_window_without_current_samples_breaks_the_row)
{
    nstall_t s;
    node_srv_view_t v;
    view(&v);
    rule(&s, 3u);
    window(&v, 1u, 2u, 2500, true);
    CHECK_EQ(nstall_take(&s, &v), -1);
    window(&v, 2u, 2u, 2500, true);
    CHECK_EQ(nstall_take(&s, &v), -1);
    window(&v, 3u, 2u, 2500, false);           /* no samples */
    CHECK_EQ(nstall_take(&s, &v), -1);
    window(&v, 4u, 2u, 2500, true);
    CHECK_EQ(nstall_take(&s, &v), -1);
    window(&v, 5u, 2u, 2500, true);
    CHECK_EQ(nstall_take(&s, &v), -1);
    window(&v, 6u, 2u, 2500, true);
    CHECK_EQ(nstall_take(&s, &v), 2);
}

TEST_CASE(the_same_window_twice_counts_once_and_unread_windows_neither_count_nor_break)
{
    nstall_t s;
    node_srv_view_t v;
    view(&v);
    rule(&s, 3u);
    window(&v, 10u, 2u, 2500, true);
    CHECK_EQ(nstall_take(&s, &v), -1);
    CHECK_EQ(nstall_take(&s, &v), -1);         /* window 10 again */
    CHECK_EQ(nstall_take(&s, &v), -1);
    window(&v, 13u, 2u, 2500, true);           /* 11 and 12 not read */
    CHECK_EQ(nstall_take(&s, &v), -1);
    window(&v, 14u, 2u, 2500, true);
    CHECK_EQ(nstall_take(&s, &v), 2);
}

TEST_CASE(a_channel_outside_the_mask_is_not_judged)
{
    nstall_t s;
    node_srv_view_t v;
    view(&v);
    rule(&s, 1u);
    window(&v, 1u, 3u, 30000, true);           /* S4, not in the mask */
    CHECK_EQ(nstall_take(&s, &v), -1);
    window(&v, 2u, 8u, 30000, true);           /* S9 on the second page */
    CHECK_EQ(nstall_take(&s, &v), -1);
    nstall_init(&s);
    const rcnode_ctl_t c = stall(0x0100u, 2000u, 1u);
    CHECK_EQ(nstall_set(&s, &c, true), RCNODE_SOY_OK);
    window(&v, 3u, 8u, 2000, true);
    CHECK_EQ(nstall_take(&s, &v), 8);
}

TEST_CASE(a_rule_needs_the_card_and_mask_0_ends_it)
{
    nstall_t s;
    node_srv_view_t v;
    view(&v);
    nstall_init(&s);
    rcnode_ctl_t c = stall(0x0004u, 2000u, 1u);
    CHECK_EQ(nstall_set(&s, &c, false), RCNODE_SOY_NO_PANEL);
    CHECK(!s.on);
    window(&v, 1u, 2u, 9000, true);
    CHECK_EQ(nstall_take(&s, &v), -1);
    CHECK_EQ(nstall_set(&s, &c, true), RCNODE_SOY_OK);
    c = stall(0u, 0u, 0u);
    CHECK_EQ(nstall_set(&s, &c, false), RCNODE_SOY_OK);   /* an end is never refused */
    window(&v, 2u, 2u, 9000, true);
    CHECK_EQ(nstall_take(&s, &v), -1);
}

TEST_CASE(the_rule_ends_with_the_link_and_a_new_identity_starts_the_rows_again)
{
    nstall_t s;
    node_srv_view_t v;
    view(&v);
    rule(&s, 2u);
    window(&v, 1u, 2u, 2500, true);
    CHECK_EQ(nstall_take(&s, &v), -1);
    nstall_end(&s);
    window(&v, 2u, 2u, 2500, true);
    CHECK_EQ(nstall_take(&s, &v), -1);
    rule(&s, 2u);
    window(&v, 3u, 2u, 2500, true);
    CHECK_EQ(nstall_take(&s, &v), -1);
    v.id_gen = 2u;                             /* the IOmcu again */
    window(&v, 1u, 2u, 2500, true);
    CHECK_EQ(nstall_take(&s, &v), -1);
    window(&v, 2u, 2u, 2500, true);
    CHECK_EQ(nstall_take(&s, &v), 2);
    /* Without the IOmcu no window is judged. */
    rule(&s, 1u);
    v.linked = false;
    window(&v, 9u, 2u, 9000, true);
    CHECK_EQ(nstall_take(&s, &v), -1);
}

/** @brief A policy ARMED for every role at @p t0; returns when. */
static uint32_t armed(node_srv_pol_t *p, uint32_t t0)
{
    node_srv_out_t o;
    node_srv_pol_init(p, t0);
    node_srv_pol_answer(p, t0);
    CHECK(node_srv_pol_identity(p, 4u, 47u, 4u));
    node_srv_pol_step(p, t0, &o);
    node_srv_pol_off_done(p, o.off_gen);
    node_srv_pol_ble(p, t0, true);
    node_srv_pol_keepalive(p, t0, false);
    CHECK_EQ(node_srv_pol_arm(p, t0, LINK_ARM_ALL), NODE_SRV_ARM_OK);
    const uint32_t t = t0 + 100u;
    node_srv_pol_answer(p, t);
    node_srv_pol_keepalive(p, t, false);
    node_srv_pol_status(p, t, 0u);
    node_srv_pol_step(p, t, &o);
    node_srv_pol_arm_done(p, t, true);
    (void)node_srv_pol_events(p);
    return t;
}

TEST_CASE(the_stop_writes_the_all_off_writes_and_sets_the_event)
{
    node_srv_pol_t p;
    const uint32_t t = armed(&p, 0u);
    CHECK_EQ(p.arm, NODE_SRV_ARMED);
    node_srv_pol_stall(&p);
    node_srv_out_t o;
    node_srv_pol_step(&p, t + 1u, &o);
    CHECK(o.off);
    CHECK_EQ(o.arm, 0u);
    CHECK_EQ(o.throttle, 0u);
    CHECK(!o.beat);
    CHECK_EQ(p.panel, NODE_SRV_STOPPED);
    const uint8_t ev = node_srv_pol_events(&p);
    CHECK_EQ(ev, NODE_SRV_EV_STALL);
    node_srv_view_t v;
    view(&v);
    v.pol = p;
    rcnode_srv_t f;
    memset(&f, 0, sizeof f);
    node_srv_frame_fill(&v, ev, &f);
    CHECK_EQ(f.events, RCNODE_SEV_STALL);
    CHECK_EQ(f.panel, RCNODE_SRV_STOPPED);
    /* On a link already stopped the all-off writes are owed again. */
    node_srv_pol_off_done(&p, o.off_gen);
    node_srv_pol_step(&p, t + 2u, &o);
    CHECK(!o.off);
    node_srv_pol_stall(&p);
    node_srv_pol_step(&p, t + 3u, &o);
    CHECK(o.off);
}

TEST_CASE(s7_to_s9_count_only_windows_read_anew_from_page_b)
{
    nstall_t s;
    node_srv_view_t v;
    view(&v);
    nstall_init(&s);
    const rcnode_ctl_t c = stall(0x0100u, 2000u, 2u);   /* S9 only */
    CHECK_EQ(nstall_set(&s, &c, true), RCNODE_SOY_OK);
    window(&v, 10u, 8u, 2500, true);
    CHECK_EQ(nstall_take(&s, &v), -1);                   /* B 10: 1 */
    /* Page A moves on, page B stays at 10: S9's sample is not new. */
    for (uint16_t a = 11u; a <= 20u; ++a) {
        v.win_a[LINK_SX_WINDOW] = a;
        CHECK_EQ(nstall_take(&s, &v), -1);
    }
    /* B read anew: the second window in a row. */
    v.win_b[LINK_SX_WINDOW] = 11u;
    CHECK_EQ(nstall_take(&s, &v), 8);
    /* S1 on page A is likewise blind to page B's number. */
    nstall_init(&s);
    const rcnode_ctl_t c1 = stall(0x0001u, 2000u, 2u);
    CHECK_EQ(nstall_set(&s, &c1, true), RCNODE_SOY_OK);
    window(&v, 30u, 0u, 2500, true);
    CHECK_EQ(nstall_take(&s, &v), -1);
    v.win_b[LINK_SX_WINDOW] = 31u;
    CHECK_EQ(nstall_take(&s, &v), -1);
    v.win_a[LINK_SX_WINDOW] = 31u;
    CHECK_EQ(nstall_take(&s, &v), 0);
}

/** @brief A stall while a card of kind @p accept is open: the card closes,
 *         and a hold begun before the stall confirms nothing after it. */
static void stall_with_card(bool accept)
{
    node_srv_pol_t p;
    const uint32_t t = armed(&p, 0u);
    node_srv_pol_safe(&p);
    static const uint8_t addr[6] = { 1u, 2u, 3u, 4u, 5u, 6u };
    nsa_t ask;
    nsa_init(&ask);
    if (accept) {
        nsa_request_accept(&ask, addr, t);
    } else {
        nsa_request(&ask, LINK_ARM_ALL, addr, t);
    }
    CHECK(ask.open);
    const uint8_t seq = ask.seq;
    CHECK(nstall_stop(&p, &ask));
    CHECK(!ask.open);
    CHECK_EQ(ask.last, NSA_END_STOP);
    /* The all-off writes answered, the KEEPALIVE fresh: the old hold. */
    node_srv_out_t o;
    node_srv_pol_step(&p, t + 1u, &o);
    node_srv_pol_off_done(&p, o.off_gen);
    node_srv_pol_keepalive(&p, t + 2u, false);
    CHECK(node_srv_ask_confirm(&ask, &p, seq, t + 2u) != NODE_SRV_ARM_OK);
    CHECK_EQ(p.panel, NODE_SRV_STOPPED);
    CHECK_EQ(p.arm, NODE_SRV_SAFE);
    /* No card open: a second stop closes nothing. */
    CHECK(!nstall_stop(&p, &ask));
}

TEST_CASE(a_stall_closes_an_open_arm_card_and_an_open_accept_card)
{
    stall_with_card(false);
    stall_with_card(true);
}

static unsigned s_stalls;
static void rec_ka(bool stop) { (void)stop; }
static void rec_none(void) {}
static void rec_arm(uint16_t r, const uint8_t a[6]) { (void)r; (void)a; }
static void rec_stall(const rcnode_ctl_t *c) { (void)c; ++s_stalls; }

TEST_CASE(srv_stall_reaches_its_post_and_a_sink_without_it_declines)
{
    node_srv_sink_t sink;
    memset(&sink, 0, sizeof sink);
    sink.keepalive = rec_ka;
    sink.stop = rec_none;
    sink.arm = rec_arm;
    sink.safe = rec_none;
    const rcnode_ctl_t c = stall(0x0004u, 2000u, 3u);
    CHECK(!node_srv_frame_control(&c, NULL, &sink));
    sink.stall = rec_stall;
    CHECK(node_srv_frame_control(&c, NULL, &sink));
    CHECK_EQ(s_stalls, 1u);
}

int main(void)
{
    RUN(the_numbers_are_the_plans);
    RUN(the_write_round_trips_and_refuses_bit_9_and_its_ranges);
    RUN(one_ma_under_the_threshold_never_stops);
    RUN(at_the_threshold_windows_minus_1_does_not_stop_and_windows_does);
    RUN(a_window_without_current_samples_breaks_the_row);
    RUN(the_same_window_twice_counts_once_and_unread_windows_neither_count_nor_break);
    RUN(a_channel_outside_the_mask_is_not_judged);
    RUN(a_rule_needs_the_card_and_mask_0_ends_it);
    RUN(the_rule_ends_with_the_link_and_a_new_identity_starts_the_rows_again);
    RUN(the_stop_writes_the_all_off_writes_and_sets_the_event);
    RUN(s7_to_s9_count_only_windows_read_anew_from_page_b);
    RUN(a_stall_closes_an_open_arm_card_and_an_open_accept_card);
    RUN(srv_stall_reaches_its_post_and_a_sink_without_it_declines);
    return test_summary("node_srv_stall");
}
