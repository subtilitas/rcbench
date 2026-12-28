/**
 * @file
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
 * was low for a few ms only, one that is felt long after its fall, a spike
 * that counts, and a line that counts more while it only stays low.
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

/** @brief play(), then the task's poll 1ms after the last edge, the line
 *         still low.  @param e the decode @param text the console's lines
 *  @return the detents they counted, clockwise positive */
static int fall(dk518_enc_t *e, const char *text)
{
    const int d = play(e, text);
    return d + dk518_enc_poll(e, s_us + 1000u);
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
        CHECK_EQ(1, fall(&e, k_fall[i])); /* before the line rises again */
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
        CHECK_EQ(-1, fall(&e, i == 2 ? "+960 11>10 +0.7 10>11 +0.7 11>10"
                                       " +0.8 10>11 +0.8 11>10 +0.7 10>11"
                                       " +0.8 11>10 +0.7 10>11 +0.8 11>10"
                              : i == 3 ? "+960 11>10 +0.2 10>11 +0.2 11>10"
                                       : "+960 11>10"));
        CHECK_EQ(0, play(&e, "+32 10>11"));
    }
    CHECK_EQ(0u, e.line[DK518_LINE_CW].count);
    CHECK_EQ(13u, e.line[DK518_LINE_CCW].count);
}

TEST_CASE(a_detent_opens_at_a_fall_after_3ms_high_and_counts_after_300us_low)
{
    dk518_enc_t e;
    dk518_enc_init(&e, 3u, 1000u);
    CHECK_EQ(0, dk518_enc_edge(&e, 1u, 50000u));
    CHECK_EQ(0, dk518_enc_poll(&e, 49990u));  /* read before the edge */
    CHECK_EQ(0, dk518_enc_poll(&e, 50000u + DK518_LOW_US - 1u));
    CHECK_EQ(1, dk518_enc_poll(&e, 50000u + DK518_LOW_US));
    CHECK_EQ(0, dk518_enc_poll(&e, 60000000u)); /* once */
    CHECK_EQ(0, dk518_enc_edge(&e, 3u, 60000000u));
    /* High for 1us too little: still the same detent. */
    CHECK_EQ(0, dk518_enc_edge(&e, 1u, 60000000u + DK518_HIGH_US - 1u));
    CHECK_EQ(0, dk518_enc_edge(&e, 3u, 60010000u));
    CHECK_EQ(1u, e.line[DK518_LINE_CW].bounce);
    /* The low adds up over the bounce, the high in it does not count. */
    CHECK_EQ(0, dk518_enc_edge(&e, 1u, 60010000u + DK518_HIGH_US));
    CHECK_EQ(0, dk518_enc_edge(&e, 3u, 60013060u));
    CHECK_EQ(0, dk518_enc_edge(&e, 1u, 60013500u));
    CHECK_EQ(0, dk518_enc_edge(&e, 3u, 60013540u));
    CHECK_EQ(0, dk518_enc_poll(&e, 60015000u));
    CHECK_EQ(0, dk518_enc_edge(&e, 1u, 60015100u));
    CHECK_EQ(0, dk518_enc_poll(&e, 60015299u));
    CHECK_EQ(1, dk518_enc_edge(&e, 3u, 60015300u));
    /* An edge that changed no level (the line was back before the
     * interrupt read it) is none. */
    CHECK_EQ(0, dk518_enc_edge(&e, 3u, 60070000u));
    CHECK_EQ(0, dk518_enc_edge(&e, 2u, 60090000u));
    CHECK_EQ(-1, dk518_enc_edge(&e, 3u, 60091000u));
}

/* Spikes of 10 to 150us on either line, 3ms and more apart, more of them
 * than a detent's 300us together: each is dropped. */
TEST_CASE(two_hundred_spikes_count_nothing)
{
    dk518_enc_t e;
    start(&e, 3u);
    int d = 0;
    for (uint32_t i = 0u; i < 200u; ++i) {
        const uint8_t low = i % 3u == 0u ? 2u : 1u;
        s_us += DK518_HIGH_US + i % 7u * 1000u;
        d += dk518_enc_edge(&e, low, s_us);
        s_us += 10u + i * 37u % 141u;
        d += dk518_enc_poll(&e, s_us);
        d += dk518_enc_edge(&e, 3u, s_us);
        d += dk518_enc_poll(&e, s_us + 900u);
    }
    CHECK_EQ(0, d);
    CHECK_EQ(0u, e.line[DK518_LINE_CW].count);
    CHECK_EQ(0u, e.line[DK518_LINE_CCW].count);
    /* A detent straight after them counts. */
    CHECK_EQ(1, fall(&e, "+3 11>01"));
}

/**
 * @brief 200 detents with bounce, polled every 5ms as the task does.
 * @param e      the decode
 * @param low    the pair with the line low
 * @param step   a level's time while it bounces, us; 0: from 100 to 300us,
 *               another at each edge
 * @param bounce how long it bounces after the fall, us
 * @param width  how long the line is low, its bounce included, us
 * @return the detents counted
 */
static int clicks(dk518_enc_t *e, uint8_t low, uint32_t step,
                  uint32_t bounce, uint32_t width)
{
    int d = 0;
    uint32_t k = 0u;
    uint64_t poll = s_us + 5000u;
    for (int i = 0; i < 200; ++i) {
        s_us += 5000u;
        const uint64_t from = s_us;
        const uint64_t rise = from + width;
        uint64_t at = from;
        uint8_t to = low;
        for (;;) {
            for (; poll <= at; poll += 5000u) {
                d += dk518_enc_poll(e, poll);
            }
            d += dk518_enc_edge(e, to, at);
            if (at >= rise) {
                break;
            }
            const uint64_t next = at + (step != 0u ? step
                                                   : 100u + k++ * 70u % 201u);
            const bool more = next < from + bounce && next < rise;
            if (!more && to == low) {
                at = rise;            /* settled: low until the rise */
                to = 3u;
            } else {
                at = more ? next : next < rise ? next : rise;
                to = at == rise || to == low ? 3u : low;
            }
        }
        s_us = rise;
    }
    return d;
}

/* Short, bouncing throughout, with uneven steps, and slow: 200 of 200. */
TEST_CASE(two_hundred_detents_count_two_hundred_at_every_width)
{
    static const struct {
        uint32_t step;
        uint32_t bounce;
        uint32_t width;
    } k_turn[] = {
        { 0u, 0u, 500u },      { 200u, 2000u, 2000u },
        { 0u, 2000u, 2000u },  { 0u, 4000u, 4000u },
        { 0u, 2000u, 4000u },  { 750u, 6000u, 30000u },
        { 0u, 6000u, 30000u },
    };
    for (size_t i = 0u; i < sizeof k_turn / sizeof k_turn[0]; ++i) {
        dk518_enc_t e;
        start(&e, 3u);
        CHECK_EQ(200, clicks(&e, 1u, k_turn[i].step, k_turn[i].bounce,
                             k_turn[i].width));
        s_us += 10000u;
        CHECK_EQ(-200, clicks(&e, 2u, k_turn[i].step, k_turn[i].bounce,
                              k_turn[i].width));
    }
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
    CHECK_EQ(-1, fall(&e, "+90 11>10"));
    CHECK_EQ(0, dk518_enc_poll(&e, s_us + 9000000u));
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
    CHECK_EQ(0, dk518_enc_edge(&e, 1u, 100000u));
    CHECK_EQ(1, dk518_enc_edge(&e, 3u, 130000u));
    /* How long the line was high before the loss is not known. */
    dk518_enc_resync(&e, 3u, 220000u);
    CHECK_EQ(0, dk518_enc_edge(&e, 1u, 222000u));
    CHECK_EQ(0, dk518_enc_poll(&e, 230000u));
    CHECK_EQ(1u, e.line[DK518_LINE_CW].count);
    dk518_enc_resync(&e, 1u, 400000u);
    CHECK_EQ(0, dk518_enc_edge(&e, 3u, 430000u));
    CHECK_EQ(0, dk518_enc_edge(&e, 1u, 433000u));
    /* An open detent is dropped with the edges that were lost. */
    dk518_enc_resync(&e, 1u, 433100u);
    CHECK_EQ(0, dk518_enc_poll(&e, 450000u));
    CHECK_EQ(0, dk518_enc_edge(&e, 3u, 460000u));
    CHECK_EQ(0, dk518_enc_edge(&e, 1u, 470000u));
    CHECK_EQ(1, dk518_enc_edge(&e, 3u, 480000u));
}

/* The interrupt goes on filling the ring while the task takes the levels
 * anew: what it put there first is handed in after the resync. */
TEST_CASE(an_edge_from_before_a_resync_counts_nothing)
{
    dk518_enc_t e;
    dk518_enc_init(&e, 3u, 0u);
    dk518_enc_resync(&e, 3u, 500000u);
    CHECK_EQ(0, dk518_enc_edge(&e, 1u, 499000u));
    CHECK(e.line[DK518_LINE_CW].raw);
    CHECK_EQ(0, dk518_enc_poll(&e, 505000u));
    CHECK_EQ(0, dk518_enc_edge(&e, 3u, 499900u));
    CHECK_EQ(0u, e.line[DK518_LINE_CW].count);
    /* The next detent is whole. */
    CHECK_EQ(0, dk518_enc_edge(&e, 1u, 510000u));
    CHECK_EQ(1, dk518_enc_poll(&e, 510300u));
}

/* The K518 goes to sleep with a line low: that line would wake it at once,
 * and the next 120s would end the same way.  The other one still wakes. */
TEST_CASE(a_line_that_is_low_does_not_wake_the_sleep)
{
    const uint8_t cw = 1u << DK518_LINE_CW;
    const uint8_t ccw = 1u << DK518_LINE_CCW;
    CHECK_EQ(cw | ccw, dk518_enc_wake(3u));
    CHECK_EQ(ccw, dk518_enc_wake(ccw));     /* clockwise rests halfway */
    CHECK_EQ(cw, dk518_enc_wake(cw));
    CHECK_EQ(0, dk518_enc_wake(0u));        /* the slide switch alone */
    for (unsigned p = 0u; p < 256u; ++p) {
        CHECK_EQ(0u, dk518_enc_wake((uint8_t)p) & ~p & 3u);
        CHECK(dk518_enc_wake((uint8_t)p) < 4u);
    }
}

/** @brief The lines of dk518_enc_rest(): low from the start to s_high_ms,
 *         and the time waited. @{ */
static uint32_t s_high_ms;
static uint32_t s_waited_ms; /**< the time waited */
/** @} */

/** @brief Clockwise low until s_high_ms.  @return the pair */
static uint8_t rest_levels(void)
{
    return s_waited_ms < s_high_ms ? 1u : 3u;
}

/** @brief Time passes.  @param ms how long */
static void rest_wait(uint32_t ms)
{
    s_waited_ms += ms;
}

/* The K518 goes to sleep in the middle of a detent: its line is low for
 * another 30ms, and the turn that way must wake it all the same. */
TEST_CASE(a_detent_under_way_is_waited_out_before_the_lines_are_read)
{
    s_high_ms = 35u;
    s_waited_ms = 0u;
    CHECK_EQ(3u, dk518_enc_wake(dk518_enc_rest(rest_levels, rest_wait, 200u)));
    CHECK_EQ(40u, s_waited_ms);
    /* High already: no wait. */
    CHECK_EQ(3u, dk518_enc_rest(rest_levels, rest_wait, 200u));
    CHECK_EQ(40u, s_waited_ms);
    /* High with the last of the 200ms, and a stuck line. */
    s_high_ms = 200u;
    s_waited_ms = 0u;
    CHECK_EQ(3u, dk518_enc_rest(rest_levels, rest_wait, 200u));
    s_high_ms = 201u;
    s_waited_ms = 0u;
    CHECK_EQ(1u, dk518_enc_rest(rest_levels, rest_wait, 200u));
    CHECK_EQ(200u, s_waited_ms);
}

int main(void)
{
    RUN(thirteen_clicks_right_count_thirteen_up);
    RUN(thirteen_clicks_left_count_thirteen_down);
    RUN(a_detent_opens_at_a_fall_after_3ms_high_and_counts_after_300us_low);
    RUN(two_hundred_spikes_count_nothing);
    RUN(two_hundred_detents_count_two_hundred_at_every_width);
    RUN(bounce_at_the_rise_counts_nothing);
    RUN(forty_detents_each_way_count_forty_whatever_the_bounce);
    RUN(a_line_stuck_low_counts_one_and_no_more);
    RUN(both_lines_low_at_once_cancel);
    RUN(a_line_low_at_the_start_counts_nothing_until_it_falls);
    RUN(lost_edges_keep_the_counts_and_start_the_levels_anew);
    RUN(an_edge_from_before_a_resync_counts_nothing);
    RUN(a_line_that_is_low_does_not_wake_the_sleep);
    RUN(a_detent_under_way_is_waited_out_before_the_lines_are_read);
    return test_summary("dk518_enc");
}
