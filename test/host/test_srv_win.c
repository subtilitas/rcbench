/**
 * @file
 * @brief The servo node's channel stream on the panel
 *         (shared/ui/node_link/srv_win.c): the slices of a long notification
 *         joined, and the model the SERVO NODE screens read.
 *
 * The failures this is about: two packets joined into one when slices are
 * dropped (also when the lengths of the slices left would fit), a short packet held back as the start of a long one, a gap not
 * counted or counted at the 10 packets a second fallback, a node's restart
 * taken as thousands of lost packets, a stream that never starts counted
 * as fresh, a round trip taken from a repeated echo, and a peak taken from
 * a window without current samples.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "srv_win.h"
#include "../../shared/ui/node_link/srv_win_test.h"

#include <stdint.h>
#include <string.h>

/** A window packet numbered @p num, its bytes in @p b. */
static void win_bytes(uint16_t num, uint8_t *b)
{
    rcnode_srv_win_t w;
    memset(&w, 0, sizeof w);
    w.num = num;
    w.flags = RCNODE_SWF_IOMCU | RCNODE_SWF_SENSE;
    w.ch[2].in_us = (uint16_t)(1000u + num);
    (void)rcnode_enc_srv_win(&w, b, RCNODE_SRV_WIN_LEN);
}

/** The notifications cut, as the panel's host counts them. */
static uint16_t s_note;

/** Feed slice @p i (0 first) of notification @p note, @p n bytes long. */
static bool feed_one(srv_asm_t *a, const uint8_t *b, size_t n, unsigned i,
                     uint16_t note, rcnode_pkt_t *p)
{
    const size_t at = (size_t)i * SRV_WIN_SLICE;
    const size_t len = n - at < SRV_WIN_SLICE ? n - at : SRV_WIN_SLICE;
    const uint8_t *out = NULL;
    size_t on = 0u;
    return srv_asm_feed(a, b + at, len, (uint16_t)at, note, &out, &on)
           && rcnode_decode(out, on, p) == RCNODE_OK;
}

/** Feed @p n bytes as the panel's host cuts them; the packets joined. */
static int feed_cut(srv_asm_t *a, const uint8_t *b, size_t n, rcnode_pkt_t *last)
{
    int got = 0;
    ++s_note;
    for (size_t at = 0; at < n; at += SRV_WIN_SLICE) {
        const size_t len = n - at < SRV_WIN_SLICE ? n - at : SRV_WIN_SLICE;
        const uint8_t *out = NULL;
        size_t on = 0u;
        if (srv_asm_feed(a, b + at, len, (uint16_t)at, s_note, &out, &on)
            && rcnode_decode(out, on, last) == RCNODE_OK) {
            ++got;
        }
    }
    return got;
}

TEST_CASE(a_window_comes_in_four_slices_and_is_joined)
{
    srv_asm_t a;
    srv_asm_init(&a);
    uint8_t b[RCNODE_SRV_WIN_LEN];
    win_bytes(7u, b);
    rcnode_pkt_t p;
    CHECK_EQ(feed_cut(&a, b, sizeof b, &p), 1);
    CHECK_EQ(p.hdr.type, RCNODE_T_SRV_WIN);
    CHECK_EQ(p.u.srv_win.num, 7u);
    CHECK_EQ(p.u.srv_win.ch[2].in_us, 1007u);
    CHECK_EQ(a.joined, 1u);
    CHECK_EQ(a.broken, 0u);
}

TEST_CASE(a_short_packet_passes_as_one_slice_between_long_ones)
{
    srv_asm_t a;
    srv_asm_init(&a);
    rcnode_srv_t f;
    memset(&f, 0, sizeof f);
    uint8_t s[RCNODE_SRV_LEN];
    CHECK_EQ(rcnode_enc_srv(&f, s, sizeof s), RCNODE_SRV_LEN);
    rcnode_pkt_t p;
    CHECK_EQ(feed_cut(&a, s, sizeof s, &p), 1);
    CHECK_EQ(p.hdr.type, RCNODE_T_SRV);
    rcnode_srv_pass_t q;
    memset(&q, 0, sizeof q);
    uint8_t pb[RCNODE_SRV_PASS_LEN];
    CHECK_EQ(rcnode_enc_srv_pass(&q, pb, sizeof pb), RCNODE_SRV_PASS_LEN);
    CHECK_EQ(feed_cut(&a, pb, sizeof pb, &p), 1);    /* 40 and 22 */
    CHECK_EQ(p.hdr.type, RCNODE_T_SRV_PASS);
    CHECK_EQ(feed_cut(&a, s, sizeof s, &p), 1);
    CHECK_EQ(a.broken, 0u);
}

TEST_CASE(a_dropped_slice_costs_its_packet_and_joins_nothing_wrong)
{
    uint8_t b1[RCNODE_SRV_WIN_LEN];
    uint8_t b2[RCNODE_SRV_WIN_LEN];
    win_bytes(1u, b1);
    win_bytes(2u, b2);
    for (unsigned drop = 0; drop < 4u; ++drop) {
        srv_asm_t a;
        srv_asm_init(&a);
        int got = 0;
        rcnode_pkt_t p;
        memset(&p, 0, sizeof p);
        /* Packet 1 with slice drop missing, then packet 2 whole. */
        ++s_note;
        for (unsigned i = 0; i < 4u; ++i) {
            if (i != drop && feed_one(&a, b1, sizeof b1, i, s_note, &p)) {
                ++got;
            }
        }
        got += feed_cut(&a, b2, sizeof b2, &p);
        CHECK_EQ(got, 1);
        CHECK_EQ(p.u.srv_win.num, 2u);
        CHECK_EQ(a.joined, 1u);
    }
}

TEST_CASE(a_link_end_drops_the_part)
{
    srv_asm_t a;
    srv_asm_init(&a);
    uint8_t b[RCNODE_SRV_WIN_LEN];
    win_bytes(5u, b);
    const uint8_t *out = NULL;
    size_t on = 0u;
    CHECK(!srv_asm_feed(&a, b, SRV_WIN_SLICE, 0u, 1u, &out, &on));
    srv_asm_drop(&a);
    rcnode_pkt_t p;
    CHECK_EQ(feed_cut(&a, b, sizeof b, &p), 1);
    CHECK_EQ(a.broken, 0u);
    CHECK(!srv_asm_feed(&a, b, 0u, 0u, 1u, &out, &on));
    CHECK(!srv_asm_feed(NULL, b, 1u, 0u, 1u, &out, &on));
}

TEST_CASE(slices_of_two_notifications_are_never_joined)
{
    /* A's first slice kept, A's rest and B's first slice
     * dropped, then B's 40, 40 and 4: the lengths would fit A. */
    uint8_t ba[RCNODE_SRV_WIN_LEN];
    uint8_t bb[RCNODE_SRV_WIN_LEN];
    win_bytes(1u, ba);
    win_bytes(2u, bb);
    srv_asm_t a;
    srv_asm_init(&a);
    rcnode_pkt_t p;
    int got = 0;
    got += feed_one(&a, ba, sizeof ba, 0u, 10u, &p) ? 1 : 0;
    for (unsigned i = 1; i < 4u; ++i) {
        got += feed_one(&a, bb, sizeof bb, i, 11u, &p) ? 1 : 0;
    }
    CHECK_EQ(got, 0);
    CHECK_EQ(a.joined, 0u);
    CHECK_EQ(a.broken, 1u);
    /* The same, with the numbers alike but B's offsets past where A
     * stopped: B's second slice is at 40, A waits for 40 from note 10. */
    srv_asm_init(&a);
    got += feed_one(&a, ba, sizeof ba, 0u, 20u, &p) ? 1 : 0;
    got += feed_one(&a, ba, sizeof ba, 2u, 20u, &p) ? 1 : 0;   /* A's 2nd dropped */
    got += feed_one(&a, ba, sizeof ba, 3u, 20u, &p) ? 1 : 0;
    CHECK_EQ(got, 0);
    /* The next whole notification still comes through. */
    CHECK_EQ(feed_cut(&a, bb, sizeof bb, &p), 1);
    CHECK_EQ(p.u.srv_win.num, 2u);
}

/** Take window @p num at @p now, with the echo @p ka and age @p age. */
static void take(srv_win_t *m, uint16_t num, uint32_t now, uint16_t ka,
                 uint16_t age)
{
    rcnode_pkt_t p;
    memset(&p, 0, sizeof p);
    p.hdr.type = RCNODE_T_SRV_WIN;
    p.u.srv_win.hdr.type = RCNODE_T_SRV_WIN;
    p.u.srv_win.num = num;
    p.u.srv_win.ka_ms = ka;
    p.u.srv_win.ka_age_ms = age;
    CHECK(srv_win_take(m, &p, now));
}

TEST_CASE(gaps_count_missing_numbers_at_either_rate)
{
    srv_win_t m;
    srv_win_expect(&m, 0u);
    /* 20 a second: 0..39, with 10 and 11 lost. */
    for (uint16_t n = 0; n < 40u; ++n) {
        if (n != 10u && n != 11u) {
            take(&m, n, 50u * n, 0u, 0u);
        }
    }
    CHECK_EQ(m.gaps, 2u);
    CHECK_EQ(m.wins, 38u);
    CHECK(m.per_s >= 18u && m.per_s <= 20u);
    /* 10 a second (WINREP 2 steps): num still moves by 1, no gap. */
    srv_win_expect(&m, 10000u);
    for (uint16_t n = 0; n < 30u; ++n) {
        take(&m, n, 10000u + 100u * n, 0u, 0u);
        CHECK(srv_win_fresh(&m, 10000u + 100u * n + 99u));
    }
    CHECK_EQ(m.gaps, 0u);
    CHECK(m.per_s >= 9u && m.per_s <= 10u);
}

TEST_CASE(a_repeat_and_a_restart_are_no_gaps)
{
    srv_win_t m;
    srv_win_expect(&m, 0u);
    take(&m, 65534u, 0u, 0u, 0u);
    take(&m, 65535u, 50u, 0u, 0u);
    take(&m, 0u, 100u, 0u, 0u);       /* wraps: no gap */
    CHECK_EQ(m.gaps, 0u);
    take(&m, 0u, 150u, 0u, 0u);
    CHECK_EQ(m.dups, 1u);
    take(&m, 5000u, 200u, 0u, 0u);    /* the node started again */
    CHECK_EQ(m.restarts, 1u);
    CHECK_EQ(m.gaps, 0u);
    take(&m, (uint16_t)(5000u + SRV_WIN_JUMP_MAX), 250u, 0u, 0u);
    CHECK_EQ(m.gaps, SRV_WIN_JUMP_MAX - 1u);
}

TEST_CASE(age_counts_from_the_start_until_the_first_packet)
{
    srv_win_t m;
    srv_win_init(&m);
    CHECK_EQ(srv_win_age(&m, 1000u), UINT32_MAX);
    CHECK(!srv_win_fresh(&m, 1000u));
    srv_win_expect(&m, 1000u);
    CHECK_EQ(srv_win_age(&m, 1299u), 299u);
    CHECK(!srv_win_fresh(&m, 1001u));    /* no packet: not fresh */
    take(&m, 0u, 1300u, 0u, 0u);
    CHECK(srv_win_fresh(&m, 1599u));
    CHECK(!srv_win_fresh(&m, 1600u));
    CHECK_EQ(srv_win_age(&m, 1600u), SRV_WIN_STALE_MS);
    srv_win_stop(&m);
    CHECK_EQ(srv_win_age(&m, 1600u), UINT32_MAX);
    CHECK_EQ(srv_win_age(NULL, 0u), UINT32_MAX);
    CHECK(!srv_win_fresh(NULL, 0u));
}

TEST_CASE(the_round_trip_is_taken_once_per_echo)
{
    srv_win_t m;
    srv_win_expect(&m, 0u);
    take(&m, 0u, 1000u, 0u, 0u);       /* no echo yet */
    CHECK(!m.rtt_ok);
    take(&m, 1u, 1080u, 1000u, 30u);
    CHECK(m.rtt_ok);
    CHECK_EQ(m.rtt_ms, 80u);
    CHECK_EQ(m.air_ms, 50u);
    take(&m, 2u, 1130u, 1000u, 80u);   /* the same echo: not again */
    CHECK_EQ(m.rtt_ms, 80u);
    /* The 16-bit clock wraps. */
    take(&m, 3u, 65536u + 20u, 65500u, 10u);
    CHECK_EQ(m.rtt_ms, 56u);
    CHECK_EQ(m.rtt_max_ms, 80u);
    CHECK_EQ(m.air_ms, 46u);
}

TEST_CASE(peaks_take_windows_with_current_and_reset)
{
    srv_win_t m;
    srv_win_expect(&m, 0u);
    rcnode_pkt_t p;
    memset(&p, 0, sizeof p);
    p.hdr.type = RCNODE_T_SRV_WIN;
    p.u.srv_win.have_i = 0x0001u;
    p.u.srv_win.ch[0].max_ma = 900;
    p.u.srv_win.ch[1].max_ma = 5000;   /* no current samples: not taken */
    CHECK(srv_win_take(&m, &p, 10u));
    CHECK_EQ(m.peak_ma[0], 900);
    CHECK_EQ(m.peak_ma[1], 0);
    p.u.srv_win.num = 1u;
    p.u.srv_win.ch[0].max_ma = 400;
    CHECK(srv_win_take(&m, &p, 60u));
    CHECK_EQ(m.peak_ma[0], 900);
    srv_win_reset_peaks(&m);
    CHECK_EQ(m.peak_ma[0], 0);
    /* A PASS packet is kept, another type is not this model's. */
    memset(&p, 0, sizeof p);
    p.hdr.type = RCNODE_T_SRV_PASS;
    p.u.srv_pass.in[3].frames = 77u;
    CHECK(srv_win_take(&m, &p, 70u));
    CHECK(m.have_pst);
    CHECK_EQ(m.pst.in[3].frames, 77u);
    p.hdr.type = RCNODE_T_SRV;
    CHECK(!srv_win_take(&m, &p, 70u));
    CHECK(!srv_win_take(NULL, &p, 70u));
}

int main(void)
{
    RUN(a_window_comes_in_four_slices_and_is_joined);
    RUN(a_short_packet_passes_as_one_slice_between_long_ones);
    RUN(a_dropped_slice_costs_its_packet_and_joins_nothing_wrong);
    RUN(a_link_end_drops_the_part);
    RUN(slices_of_two_notifications_are_never_joined);
    RUN(gaps_count_missing_numbers_at_either_rate);
    RUN(a_repeat_and_a_restart_are_no_gaps);
    RUN(age_counts_from_the_start_until_the_first_packet);
    RUN(the_round_trip_is_taken_once_per_echo);
    RUN(peaks_take_windows_with_current_and_reset);
    return test_summary("srv_win");
}
