/**
 * @file test_dk518_enc.c
 * @brief The Guition JC3636K518C's encoder decode (dk518_enc.h) over edges
 *        in the text the console's `enc` prints.
 *
 * A recording goes in as it is printed: play() takes each edge as "+<ms
 * since the edge before> <pair before>><pair after>", the ms with or
 * without decimals, and skips every other word.  It polls every 5ms
 * between the edges, as the input task does.  A pair is GPIO8 (clockwise),
 * then GPIO7 (anticlockwise), 1 for high.
 *
 * The patterns are those measured on the device: one line alone, low for
 * more than 30ms, with 1, 3, 5 or 9 edges at its fall within 6ms.  The
 * widths at speed are not measured; the fast series are calculated ones.
 *
 * The failures this is about: a detent that counts back as its line rises,
 * a detent that counts twice on bounce, one that waits for the next edge,
 * and a line that counts while it only stays low.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <string.h>

#include "greatest.h"
#include "dk518_enc.h"

/** @brief The input task's period, us. */
#define POLL_US 5000u

/** @brief The clock, us; past 32 bits. */
static uint64_t s_us;
/** @brief The next poll. */
static uint64_t s_poll;

/**
 * @brief Let time pass, polling as the input task does.
 * @param e  the decode
 * @param us how long
 * @return the detents it counted
 */
static int pass(dk518_enc_t *e, uint64_t us)
{
    int d = 0;
    s_us += us;
    for (; s_poll < s_us; s_poll += POLL_US) {
        d += dk518_enc_poll(e, s_poll);
    }
    return d;
}

/**
 * @brief A pair's two digits.
 * @param s the text
 * @return 0 to 3, or -1 when it is no pair
 */
static int pair_of(const char *s)
{
    if ((s[0] != '0' && s[0] != '1') || (s[1] != '0' && s[1] != '1')) {
        return -1;
    }
    return (s[0] - '0') * 2 + (s[1] - '0');
}

/**
 * @brief Feed a recording; it goes on where the last one ended.
 * @param e    the decode
 * @param text the console's lines
 * @return the detents it counted, clockwise positive
 */
static int play(dk518_enc_t *e, const char *text)
{
    int d = 0;
    unsigned edges = 0u;
    for (const char *p = strchr(text, '+'); p != NULL; p = strchr(p, '+')) {
        char *end = NULL;
        const double ms = strtod(p + 1, &end);
        const int from = *end == ' ' ? pair_of(end + 1) : -1;
        const int to = from >= 0 && end[3] == '>' ? pair_of(end + 4) : -1;
        CHECK(to >= 0);
        if (to < 0) {
            return 99;
        }
        CHECK_EQ(from, dk518_enc_pair(e)); /* no edge is missing */
        d += pass(e, (uint64_t)(ms * 1000.0 + 0.5));
        d += dk518_enc_edge(e, (uint8_t)to, s_us);
        p = end + 6;
        ++edges;
    }
    CHECK(edges > 0u);
    return d;
}

/** @brief Start with a pair.  @param e the decode @param pair the levels */
static void start(dk518_enc_t *e, uint8_t pair)
{
    s_us = 0xFFFFF000u;
    s_poll = s_us;
    dk518_enc_init(e, pair, s_us);
}

TEST_CASE(thirteen_clicks_right_count_thirteen_up)
{
    /* The bounces of the recording: 3 edges in one click, 5 in another. */
    static const char *const k_fall[13] = {
        "+960 11>01", "+960 11>01", "+960 11>01", "+960 11>01",
        "+960 11>01 +0.5 01>11 +0.5 11>01", "+960 11>01", "+960 11>01",
        "+960 11>01 +1 01>11 +1 11>01 +0.5 01>11 +0.5 11>01", "+960 11>01",
        "+960 11>01", "+960 11>01", "+960 11>01", "+960 11>01",
    };
    dk518_enc_t e;
    start(&e, 3u);
    for (int i = 0; i < 13; ++i) {
        int d = play(&e, k_fall[i]);
        d += pass(&e, 20000u);
        CHECK_EQ(1, d); /* before the line rises again */
        CHECK_EQ(0, play(&e, "+20 01>11"));
        CHECK_EQ(0, pass(&e, 20000u));
    }
    CHECK_EQ(13u, e.line[DK518_LINE_CW].count);
    CHECK_EQ(0u, e.line[DK518_LINE_CCW].count);
    CHECK_EQ(6u, e.line[DK518_LINE_CW].bounce);
}

TEST_CASE(thirteen_clicks_left_count_thirteen_down)
{
    dk518_enc_t e;
    start(&e, 3u);
    for (int i = 0; i < 13; ++i) {
        /* The recording's 9 edges in 6ms, and its 3 edges. */
        int d = play(&e, i == 2 ? "+960 11>10 +0.7 10>11 +0.7 11>10"
                                  " +0.8 10>11 +0.8 11>10 +0.7 10>11"
                                  " +0.8 11>10 +0.7 10>11 +0.8 11>10"
                         : i == 3 ? "+960 11>10 +0.2 10>11 +0.2 11>10"
                                  : "+960 11>10");
        d += pass(&e, 20000u);
        CHECK_EQ(-1, d);
        CHECK_EQ(0, play(&e, "+20 10>11"));
        CHECK_EQ(0, pass(&e, 20000u));
    }
    CHECK_EQ(0u, e.line[DK518_LINE_CW].count);
    CHECK_EQ(13u, e.line[DK518_LINE_CCW].count);
}

TEST_CASE(a_fall_counts_once_it_lasted_with_no_edge_after_it)
{
    dk518_enc_t e;
    dk518_enc_init(&e, 3u, 1000u);
    CHECK_EQ(0, dk518_enc_edge(&e, 1u, 50000u));
    CHECK_EQ(0, dk518_enc_poll(&e, 49000u)); /* before the edge */
    CHECK_EQ(0, dk518_enc_poll(&e, 50000u + DK518_QUIET_US - 1u));
    CHECK_EQ(1, dk518_enc_poll(&e, 50000u + DK518_QUIET_US));
    CHECK_EQ(0, dk518_enc_poll(&e, 50000u + 2u * DK518_QUIET_US));
    /* Without a poll in between, the next edge counts it. */
    CHECK_EQ(0, dk518_enc_edge(&e, 3u, 90000u));
    CHECK_EQ(0, dk518_enc_edge(&e, 2u, 190000u));
    CHECK_EQ(-1, dk518_enc_edge(&e, 3u, 230000u));
}

TEST_CASE(bounce_and_short_dips_count_nothing_of_their_own)
{
    dk518_enc_t e;
    start(&e, 3u);
    /* A dip alone, and bounce at the rise. */
    CHECK_EQ(0, play(&e, "+90 11>10 +2.9 10>11 +50 11>01 +1 01>11"));
    CHECK_EQ(1, play(&e, "+90 11>01 +31 01>11 +0.5 11>01 +0.5 01>11"
                         " +1 11>01 +0.2 01>11"));
    /* A glitch in the middle of the low, and a dip of the other line. */
    CHECK_EQ(1, play(&e, "+90 11>01 +15 01>11 +0.2 11>01 +15 01>11"));
    CHECK_EQ(1, play(&e, "+90 11>01 +10 01>00 +2 00>01 +20 01>11"));
    CHECK_EQ(0, pass(&e, 50000u));
}

TEST_CASE(a_fast_turn_counts_every_detent)
{
    dk518_enc_t e;
    int right = 0;
    int left = 0;
    start(&e, 3u);
    for (int i = 0; i < 50; ++i) {
        right += play(&e, "+8 11>01 +8 01>11");
    }
    CHECK_EQ(50, right);
    for (int i = 0; i < 50; ++i) {
        left += play(&e, "+8 11>10 +8 10>11");
    }
    CHECK_EQ(-50, left);
    /* The shortest levels that count, with no poll on time. */
    for (int i = 0; i < 10; ++i) {
        right += play(&e, "+3 11>01 +3 01>11");
    }
    CHECK_EQ(60, right);
}

TEST_CASE(a_line_stuck_low_counts_one_and_no_more)
{
    dk518_enc_t e;
    start(&e, 3u);
    int d = play(&e, "+90 11>10");
    d += pass(&e, 10000000u);
    CHECK_EQ(-1, d);
    /* The other line goes on. */
    CHECK_EQ(3, play(&e, "+50 10>00 +30 00>10 +50 10>00 +30 00>10"
                         " +50 10>00 +30 00>10"));
    CHECK_EQ(0, play(&e, "+500 10>11"));
    CHECK_EQ(0, pass(&e, 50000u));
    CHECK_EQ(-1, play(&e, "+90 11>10 +30 10>11"));
}

TEST_CASE(both_lines_low_at_once_cancel)
{
    dk518_enc_t e;
    start(&e, 3u);
    CHECK_EQ(0, play(&e, "+90 11>00 +30 00>11"));
    CHECK_EQ(0, play(&e, "+90 11>01 +1 01>00 +30 00>10 +1 10>11"));
    CHECK_EQ(2u, e.line[DK518_LINE_CW].count);
    CHECK_EQ(2u, e.line[DK518_LINE_CCW].count);
    CHECK_EQ(1, play(&e, "+90 11>01 +30 01>11"));
}

TEST_CASE(a_line_low_at_the_start_counts_nothing_until_it_falls)
{
    dk518_enc_t e;
    start(&e, 0xFDu); /* GPIO8 low; higher bits set */
    CHECK_EQ(1, dk518_enc_pair(&e));
    CHECK_EQ(0, pass(&e, 100000u));
    CHECK_EQ(0, play(&e, "+30 01>11"));
    CHECK_EQ(1, play(&e, "+90 11>01 +30 01>11"));
    start(&e, 0u);
    CHECK_EQ(0, pass(&e, 100000u));
    CHECK_EQ(0, play(&e, "+30 00>11"));
}

TEST_CASE(lost_edges_keep_the_counts_and_start_the_levels_anew)
{
    dk518_enc_t e;
    dk518_enc_init(&e, 3u, 0u);
    CHECK_EQ(0, dk518_enc_edge(&e, 1u, 100000u));
    CHECK_EQ(1, dk518_enc_edge(&e, 3u, 130000u));
    CHECK_EQ(0, dk518_enc_edge(&e, 2u, 200000u));
    /* The low from 200ms on is no longer known to have lasted. */
    dk518_enc_resync(&e, 3u, 220000u);
    CHECK_EQ(0, dk518_enc_poll(&e, 300000u));
    CHECK_EQ(1u, e.line[DK518_LINE_CW].count);
    /* A line low now counts once that lasted. */
    dk518_enc_resync(&e, 1u, 400000u);
    CHECK_EQ(0, dk518_enc_poll(&e, 401000u));
    CHECK_EQ(1, dk518_enc_poll(&e, 403000u));
}

int main(void)
{
    RUN(thirteen_clicks_right_count_thirteen_up);
    RUN(thirteen_clicks_left_count_thirteen_down);
    RUN(a_fall_counts_once_it_lasted_with_no_edge_after_it);
    RUN(bounce_and_short_dips_count_nothing_of_their_own);
    RUN(a_fast_turn_counts_every_detent);
    RUN(a_line_stuck_low_counts_one_and_no_more);
    RUN(both_lines_low_at_once_cancel);
    RUN(a_line_low_at_the_start_counts_nothing_until_it_falls);
    RUN(lost_edges_keep_the_counts_and_start_the_levels_anew);
    return test_summary("dk518_enc");
}
