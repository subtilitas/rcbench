/**
 * @file test_dk518_enc.c
 * @brief The Guition JC3636K518C's encoder decode (dk518_enc.h) over edges
 *        in the text the console's `enc` prints.
 *
 * A recording goes in as it is printed: play() takes each edge as "+<ms
 * since the edge before> <pair before>><pair after>", the ms with or
 * without decimals, and skips every other word.  A pair is GPIO8
 * (clockwise), then GPIO7 (anticlockwise), 1 for high.
 *
 * The patterns are those measured on the device: one line alone, low for
 * more than 30ms, with 1, 3, 5 or 9 edges at its fall within 6ms.  The
 * widths at speed are not measured; the fast series are calculated ones.
 *
 * The failures this is about: a detent that counts back as its line rises,
 * a detent that counts twice on bounce, one that is lost because its line
 * was low for a few ms only, one that is felt after its fall, and a line
 * that counts while it only stays low.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <string.h>

#include "greatest.h"
#include "dk518_enc.h"

/** @brief The clock, us; past 32 bits. */
static uint64_t s_us;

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
        s_us += (uint64_t)(ms * 1000.0 + 0.5);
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
        CHECK_EQ(1, play(&e, k_fall[i])); /* before the line rises again */
        CHECK_EQ(0, play(&e, "+32 01>11"));
    }
    CHECK_EQ(13u, e.line[DK518_LINE_CW].count);
    CHECK_EQ(0u, e.line[DK518_LINE_CCW].count);
    CHECK_EQ(3u, e.line[DK518_LINE_CW].bounce);
}

TEST_CASE(thirteen_clicks_left_count_thirteen_down)
{
    dk518_enc_t e;
    start(&e, 3u);
    for (int i = 0; i < 13; ++i) {
        /* The recording's 9 edges in 6ms, and its 3 edges. */
        CHECK_EQ(-1, play(&e, i == 2 ? "+960 11>10 +0.7 10>11 +0.7 11>10"
                                       " +0.8 10>11 +0.8 11>10 +0.7 10>11"
                                       " +0.8 11>10 +0.7 10>11 +0.8 11>10"
                              : i == 3 ? "+960 11>10 +0.2 10>11 +0.2 11>10"
                                       : "+960 11>10"));
        CHECK_EQ(0, play(&e, "+32 10>11"));
    }
    CHECK_EQ(0u, e.line[DK518_LINE_CW].count);
    CHECK_EQ(13u, e.line[DK518_LINE_CCW].count);
}

TEST_CASE(a_detent_counts_at_its_first_fall_after_3ms_high)
{
    dk518_enc_t e;
    dk518_enc_init(&e, 3u, 1000u);
    CHECK_EQ(1, dk518_enc_edge(&e, 1u, 50000u)); /* with the fall itself */
    CHECK_EQ(0, dk518_enc_edge(&e, 3u, 54000u));
    /* High for 1us too little: still the same detent. */
    CHECK_EQ(0, dk518_enc_edge(&e, 1u, 54000u + DK518_HIGH_US - 1u));
    CHECK_EQ(0, dk518_enc_edge(&e, 3u, 60000u));
    CHECK_EQ(1, dk518_enc_edge(&e, 1u, 60000u + DK518_HIGH_US));
    CHECK_EQ(1u, e.line[DK518_LINE_CW].bounce);
    /* An edge that changed no level (the line was back before the
     * interrupt read it) is none. */
    CHECK_EQ(0, dk518_enc_edge(&e, 1u, 70000u));
    CHECK_EQ(0, dk518_enc_edge(&e, 3u, 80000u));
    CHECK_EQ(-1, dk518_enc_edge(&e, 2u, 90000u));
}

TEST_CASE(bounce_at_the_rise_counts_nothing)
{
    dk518_enc_t e;
    start(&e, 3u);
    CHECK_EQ(1, play(&e, "+90 11>01 +31 01>11 +0.5 11>01 +0.5 01>11"
                         " +1 11>01 +0.2 01>11"));
    /* A glitch in the middle of the low. */
    CHECK_EQ(1, play(&e, "+90 11>01 +15 01>11 +0.2 11>01 +15 01>11"));
    CHECK_EQ(1, play(&e, "+90 11>01 +32 01>11"));
}

/**
 * @brief Detents one after another on one line, each with bounce at its
 *        fall and at its rise.
 * @param e       the decode
 * @param low_pair the pair with the line low
 * @param n       how many
 * @param bounce  how long each bounce lasts, us: 750us a level
 * @param low     how long the line is low, its bounce included, us
 * @param high    how long it is high after its bounce, us
 * @return the detents counted
 */
static int turn(dk518_enc_t *e, uint8_t low_pair, int n, uint32_t bounce,
                uint32_t low, uint32_t high)
{
    int d = 0;
    for (int i = 0; i < n; ++i) {
        for (int side = 0; side < 2; ++side) {
            const uint8_t to = side == 0 ? low_pair : 3u;
            const uint8_t back = side == 0 ? 3u : low_pair;
            uint32_t t = 0u;
            d += dk518_enc_edge(e, to, s_us);
            while (t + 1500u <= bounce) {
                d += dk518_enc_edge(e, back, s_us + t + 750u);
                d += dk518_enc_edge(e, to, s_us + t + 1500u);
                t += 1500u;
            }
            s_us += side == 0 ? low : bounce + high;
        }
    }
    return d;
}

TEST_CASE(forty_detents_each_way_count_forty_whatever_the_bounce)
{
    static const uint32_t k_bounce[3] = { 0u, 3000u, 6000u };
    static const uint32_t k_low[5] = { 4000u, 6000u, 8000u, 15000u, 32000u };
    for (unsigned b = 0u; b < 3u; ++b) {
        for (unsigned l = 0u; l < 5u; ++l) {
            /* The line settles before it rises. */
            const uint32_t low = k_low[l] < k_bounce[b] ? k_bounce[b]
                                                         : k_low[l];
            dk518_enc_t e;
            start(&e, 3u);
            s_us += 10000u;
            CHECK_EQ(40, turn(&e, 1u, 40, k_bounce[b], low, 3000u));
            s_us += 10000u;
            CHECK_EQ(-40, turn(&e, 2u, 40, k_bounce[b], low, 3000u));
            CHECK_EQ(40u, e.line[DK518_LINE_CW].count);
            CHECK_EQ(40u, e.line[DK518_LINE_CCW].count);
        }
    }
}

TEST_CASE(a_line_stuck_low_counts_one_and_no_more)
{
    dk518_enc_t e;
    start(&e, 3u);
    CHECK_EQ(-1, play(&e, "+90 11>10"));
    /* The other line goes on, 10s later too. */
    CHECK_EQ(3, play(&e, "+10000 10>00 +30 00>10 +50 10>00 +30 00>10"
                         " +50 10>00 +30 00>10"));
    CHECK_EQ(0, play(&e, "+500 10>11"));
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
    CHECK_EQ(0, play(&e, "+130 01>11 +1 11>01 +1 01>11"));
    CHECK_EQ(1, play(&e, "+90 11>01 +30 01>11"));
    start(&e, 0u);
    CHECK_EQ(0, play(&e, "+130 00>11"));
}

TEST_CASE(lost_edges_keep_the_counts_and_start_the_levels_anew)
{
    dk518_enc_t e;
    dk518_enc_init(&e, 3u, 0u);
    CHECK_EQ(1, dk518_enc_edge(&e, 1u, 100000u));
    CHECK_EQ(0, dk518_enc_edge(&e, 3u, 130000u));
    /* How long the line was high before the loss is not known. */
    dk518_enc_resync(&e, 3u, 220000u);
    CHECK_EQ(0, dk518_enc_edge(&e, 1u, 222000u));
    CHECK_EQ(1u, e.line[DK518_LINE_CW].count);
    dk518_enc_resync(&e, 1u, 400000u);
    CHECK_EQ(0, dk518_enc_edge(&e, 3u, 430000u));
    CHECK_EQ(1, dk518_enc_edge(&e, 1u, 433000u));
}

int main(void)
{
    RUN(thirteen_clicks_right_count_thirteen_up);
    RUN(thirteen_clicks_left_count_thirteen_down);
    RUN(a_detent_counts_at_its_first_fall_after_3ms_high);
    RUN(bounce_at_the_rise_counts_nothing);
    RUN(forty_detents_each_way_count_forty_whatever_the_bounce);
    RUN(a_line_stuck_low_counts_one_and_no_more);
    RUN(both_lines_low_at_once_cancel);
    RUN(a_line_low_at_the_start_counts_nothing_until_it_falls);
    RUN(lost_edges_keep_the_counts_and_start_the_levels_anew);
    return test_summary("dk518_enc");
}
