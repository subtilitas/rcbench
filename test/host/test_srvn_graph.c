/**
 * @file test_srvn_graph.c
 * @brief SERVO NODE's traces (shared/ui/servo_node/srvn_graph.c) and the stream's
 *        packet ring (srv_win_next()).
 *
 * The failures this is about: a trace drawn across a window the radio
 * lost, the 10 packets a second stream read as a gap every other bucket,
 * a 60s bucket that hides a gap inside it, a value of a channel without
 * samples drawn as 0, a repeat taken twice, a span that holds more or less
 * than its 10s or 60s, and a reader that loses packets it was slow to take
 * or reads a new stream from the old one's place.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "srv_win.h"
#include "srvn_graph.h"

#include <stdint.h>
#include <string.h>

/** @brief The traces under test (31kB: not on the stack). */
static srvn_graph_t g;

/**
 * @brief A packet numbered @p num: S1 at @p ma with current and voltage
 *        samples, pulse in 1500, out 1510; S2 without samples.
 * @param num The number.  @param ma S1's current.  @return The packet.
 */
static rcnode_srv_win_t win(uint16_t num, int16_t ma)
{
    rcnode_srv_win_t w;
    memset(&w, 0, sizeof(w));
    w.num = num;
    w.have_i = 0x0001u;
    w.have_v = 0x0001u;
    w.ch[0].mean_ma = ma;
    w.ch[0].max_ma = (int16_t)(ma + 100);
    w.ch[0].mean_mv = 6000u;
    w.ch[0].in_us = 1500u;
    w.ch[0].out_us = 1510u;
    return w;
}

/**
 * @brief Feed numbers @p from to @p to, S1 at 100 + the number.
 * @param from The first.  @param to The last.  @param steps 1 or 2.
 */
static void feed(unsigned from, unsigned to, unsigned steps)
{
    for (unsigned n = from; n <= to; ++n) {
        const rcnode_srv_win_t w = win((uint16_t)n, (int16_t)(100 + n));
        CHECK(srvn_graph_take(&g, &w, steps));
    }
}

TEST_CASE(ten_seconds_hold_200_windows_at_20_a_second)
{
    srvn_graph_reset(&g);
    feed(1u, 250u, 1u);
    CHECK_EQ(srvn_graph_count(&g, SRVN_SPAN_10S), 200);
    bool join = false;
    CHECK_EQ(srvn_graph_at(&g, SRVN_SPAN_10S, 0u, SRVN_Q_CURRENT, 199, &join), 350);
    CHECK(join);
    CHECK_EQ(srvn_graph_at(&g, SRVN_SPAN_10S, 0u, SRVN_Q_CURRENT, 0, NULL), 151);
    /* 60s at 300ms a bucket: 250 windows of 50ms fill 42 buckets. */
    CHECK_EQ(srvn_graph_count(&g, SRVN_SPAN_60S), 42);
    const int16_t last = srvn_graph_at(&g, SRVN_SPAN_60S, 0u, SRVN_Q_CURRENT, 199, NULL);
    CHECK(last >= 346 && last <= 350);
}

TEST_CASE(sixty_seconds_hold_1200_windows_and_drop_the_older)
{
    srvn_graph_reset(&g);
    feed(1u, 1300u, 1u);
    CHECK_EQ(srvn_graph_count(&g, SRVN_SPAN_60S), 200);
    CHECK_EQ(srvn_graph_count(&g, SRVN_SPAN_10S), 200);
    const int16_t first = srvn_graph_at(&g, SRVN_SPAN_60S, 0u, SRVN_Q_CURRENT, 0, NULL);
    CHECK(first >= 100 + 1300 - 1200 && first <= 100 + 1300 - 1194);
}

TEST_CASE(ten_a_second_fill_every_other_bucket_and_stay_joined)
{
    srvn_graph_reset(&g);
    feed(1u, 150u, 2u);
    /* 150 packets of 100ms: 15s, of which the 10s span holds 100. */
    CHECK_EQ(srvn_graph_count(&g, SRVN_SPAN_10S), 100);
    int held = 0, joined = 0;
    for (int i = 0; i < SRVN_GRAPH_N; ++i) {
        if (srvn_graph_held(&g, SRVN_SPAN_10S, i)) {
            ++held;
            bool join = false;
            (void)srvn_graph_at(&g, SRVN_SPAN_10S, 0u, SRVN_Q_CURRENT, i, &join);
            joined += join ? 1 : 0;
        }
    }
    CHECK_EQ(held, 100);
    CHECK_EQ(joined, 100);
    CHECK(!srvn_graph_held(&g, SRVN_SPAN_10S, 198));
    CHECK(srvn_graph_held(&g, SRVN_SPAN_10S, 199));
    /* 60s: 300ms a bucket, 3 packets each: 50 buckets. */
    CHECK_EQ(srvn_graph_count(&g, SRVN_SPAN_60S), 50);
}

TEST_CASE(a_lost_window_breaks_the_trace_and_leaves_its_time_empty)
{
    srvn_graph_reset(&g);
    feed(1u, 10u, 1u);
    feed(13u, 20u, 1u);      /* 11 and 12 lost on the radio */
    /* The newest (20) is bucket 199, 13 is 192, 11 and 12 are 190, 191. */
    bool join = true;
    CHECK(srvn_graph_held(&g, SRVN_SPAN_10S, 189));
    CHECK(!srvn_graph_held(&g, SRVN_SPAN_10S, 190));
    CHECK(!srvn_graph_held(&g, SRVN_SPAN_10S, 191));
    CHECK_EQ(srvn_graph_at(&g, SRVN_SPAN_10S, 0u, SRVN_Q_CURRENT, 190, NULL),
             SRVN_GRAPH_NONE);
    CHECK_EQ(srvn_graph_at(&g, SRVN_SPAN_10S, 0u, SRVN_Q_CURRENT, 192, &join), 113);
    CHECK(!join);
    CHECK_EQ(srvn_graph_at(&g, SRVN_SPAN_10S, 0u, SRVN_Q_CURRENT, 193, &join), 114);
    CHECK(join);
}

TEST_CASE(a_gap_inside_a_60s_bucket_breaks_it_too)
{
    srvn_graph_reset(&g);
    feed(1u, 6u, 1u);       /* ticks 0-5: bucket 0 */
    feed(8u, 12u, 1u);      /* 7 lost: bucket 1 from tick 7 */
    bool join = true;
    (void)srvn_graph_at(&g, SRVN_SPAN_60S, 0u, SRVN_Q_CURRENT, 199, &join);
    CHECK(!join);
    feed(13u, 20u, 1u);     /* ticks 12-19: bucket 2 whole, bucket 3 */
    (void)srvn_graph_at(&g, SRVN_SPAN_60S, 0u, SRVN_Q_CURRENT, 197, &join);
    CHECK(!join);
    (void)srvn_graph_at(&g, SRVN_SPAN_60S, 0u, SRVN_Q_CURRENT, 198, &join);
    CHECK(join);
    (void)srvn_graph_at(&g, SRVN_SPAN_60S, 0u, SRVN_Q_CURRENT, 199, &join);
    CHECK(join);
}

TEST_CASE(a_repeat_is_not_taken_and_a_restart_breaks)
{
    srvn_graph_reset(&g);
    feed(1u, 5u, 1u);
    const rcnode_srv_win_t again = win(5u, 999);
    CHECK(!srvn_graph_take(&g, &again, 1u));
    CHECK_EQ(srvn_graph_at(&g, SRVN_SPAN_10S, 0u, SRVN_Q_CURRENT, 199, NULL), 105);
    /* The node restarted its stream: number 9000 after 5, one period on. */
    const rcnode_srv_win_t jump = win(9000u, 50);
    CHECK(srvn_graph_take(&g, &jump, 1u));
    bool join = true;
    CHECK_EQ(srvn_graph_at(&g, SRVN_SPAN_10S, 0u, SRVN_Q_CURRENT, 199, &join), 50);
    CHECK(!join);
    CHECK_EQ(srvn_graph_at(&g, SRVN_SPAN_10S, 0u, SRVN_Q_CURRENT, 198, NULL), 105);
}

TEST_CASE(a_channel_without_samples_holds_no_value_not_zero)
{
    srvn_graph_reset(&g);
    feed(1u, 5u, 1u);
    CHECK_EQ(srvn_graph_at(&g, SRVN_SPAN_10S, 1u, SRVN_Q_CURRENT, 199, NULL),
             SRVN_GRAPH_NONE);
    CHECK_EQ(srvn_graph_at(&g, SRVN_SPAN_10S, 1u, SRVN_Q_IN, 199, NULL), SRVN_GRAPH_NONE);
    CHECK_EQ(srvn_graph_at(&g, SRVN_SPAN_10S, 0u, SRVN_Q_IN, 199, NULL), 1500);
    CHECK_EQ(srvn_graph_at(&g, SRVN_SPAN_10S, 0u, SRVN_Q_OUT, 199, NULL), 1510);
    CHECK_EQ(srvn_graph_at(&g, SRVN_SPAN_10S, 0u, SRVN_Q_VOLT, 199, NULL), 6000);
    int lo = -1, hi = -1;
    CHECK(!srvn_graph_range(&g, SRVN_SPAN_10S, 0x0002u, SRVN_Q_CURRENT, &lo, &hi));
    CHECK(srvn_graph_range(&g, SRVN_SPAN_10S, 0x0003u, SRVN_Q_CURRENT, &lo, &hi));
    CHECK_EQ(lo, 101);
    CHECK_EQ(hi, 105);
    CHECK_EQ(srvn_graph_at(&g, SRVN_SPANS, 0u, SRVN_Q_CURRENT, 199, NULL), SRVN_GRAPH_NONE);
    CHECK_EQ(srvn_graph_at(&g, SRVN_SPAN_10S, 9u, SRVN_Q_CURRENT, 199, NULL), SRVN_GRAPH_NONE);
    CHECK_EQ(srvn_graph_at(&g, SRVN_SPAN_10S, 0u, SRVN_Q_CURRENT, 200, NULL), SRVN_GRAPH_NONE);
    CHECK_EQ(srvn_graph_at(NULL, SRVN_SPAN_10S, 0u, SRVN_Q_CURRENT, 199, NULL),
             SRVN_GRAPH_NONE);
    CHECK(!srvn_graph_take(NULL, NULL, 1u));
    CHECK_EQ(srvn_graph_count(NULL, SRVN_SPAN_10S), 0);
    CHECK(!srvn_graph_held(NULL, SRVN_SPAN_10S, 199));
}

TEST_CASE(the_tops_are_1_2_3_5_and_10_amps)
{
    CHECK_EQ(srvn_graph_top_ma(SRVN_GRAPH_NONE), 1000);
    CHECK_EQ(srvn_graph_top_ma(0), 1000);
    CHECK_EQ(srvn_graph_top_ma(1000), 1000);
    CHECK_EQ(srvn_graph_top_ma(1001), 2000);
    CHECK_EQ(srvn_graph_top_ma(2710), 3000);
    CHECK_EQ(srvn_graph_top_ma(4000), 5000);
    CHECK_EQ(srvn_graph_top_ma(8190), 10000);
    CHECK_EQ(srvn_graph_top_ma(30000), 10000);
}

/**
 * @brief Take packet @p num into model @p m as the link does.
 * @param m The model.  @param num The number.  @param ms Its arrival.
 */
static void put(srv_win_t *m, uint16_t num, uint32_t ms)
{
    rcnode_pkt_t p;
    memset(&p, 0, sizeof(p));
    p.hdr.type = RCNODE_T_SRV_WIN;
    p.u.srv_win.num = num;
    CHECK(srv_win_take(m, &p, ms));
}

TEST_CASE(the_ring_hands_every_packet_out_once_in_order)
{
    static srv_win_t m;
    srv_win_expect(&m, 100u);
    srv_win_cursor_t c;
    memset(&c, 0, sizeof(c));
    CHECK(srv_win_next(&m, &c) == NULL);
    for (uint16_t n = 1; n <= 5u; ++n) {
        put(&m, n, 100u + n * 50u);
    }
    for (uint16_t n = 1; n <= 5u; ++n) {
        const srv_win_rec_t *r = srv_win_next(&m, &c);
        CHECK(r != NULL);
    if (!(r != NULL)) {
        return;
    }
        CHECK_EQ(r->win.num, n);
        CHECK_EQ(r->ms, 100u + n * 50u);
    }
    CHECK(srv_win_next(&m, &c) == NULL);
    /* A reader 11 packets behind gets the last 8 and counts 3 missed. */
    for (uint16_t n = 6; n <= 16u; ++n) {
        put(&m, n, 100u + n * 50u);
    }
    const srv_win_rec_t *r = srv_win_next(&m, &c);
    CHECK(r != NULL);
    if (!(r != NULL)) {
        return;
    }
    CHECK_EQ(r->win.num, 9u);
    CHECK_EQ(c.missed, 3u);
    /* A new stream starts the reader at its first packet. */
    srv_win_expect(&m, 5000u);
    put(&m, 700u, 5050u);
    r = srv_win_next(&m, &c);
    CHECK(r != NULL);
    if (!(r != NULL)) {
        return;
    }
    CHECK_EQ(r->win.num, 700u);
    CHECK(srv_win_next(&m, &c) == NULL);
    CHECK(srv_win_next(NULL, &c) == NULL);
    CHECK(srv_win_next(&m, NULL) == NULL);
}

int main(void)
{
    RUN(ten_seconds_hold_200_windows_at_20_a_second);
    RUN(sixty_seconds_hold_1200_windows_and_drop_the_older);
    RUN(ten_a_second_fill_every_other_bucket_and_stay_joined);
    RUN(a_lost_window_breaks_the_trace_and_leaves_its_time_empty);
    RUN(a_gap_inside_a_60s_bucket_breaks_it_too);
    RUN(a_repeat_is_not_taken_and_a_restart_breaks);
    RUN(a_channel_without_samples_holds_no_value_not_zero);
    RUN(the_tops_are_1_2_3_5_and_10_amps);
    RUN(the_ring_hands_every_packet_out_once_in_order);
    return test_summary("srvn_graph");
}
