/*
 * The bus search (rxbus_auto.h) on its own: the order, the dwell at its
 * limits, the frames that find a bus, the clock that runs only while the line
 * is open on the bus asked, the silence that starts the search again, and the
 * 32-bit clock's wrap.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "rxbus_auto.h"

/* One pass with the line open on the bus asked. */
static rxbus_id_t step(rxbus_auto_t *a, uint32_t now, bool running,
                       uint32_t frames, bool silent)
{
    const rxbus_auto_in_t in = { now, running, frames, 0u, silent };

    return rxbus_auto_step(a, &in);
}

TEST_CASE(the_order_is_the_decoded_buses_in_a_fixed_sequence)
{
    CHECK_EQ(rxbus_auto_count(), 5u);
    CHECK_EQ(rxbus_auto_at(0u), RXBUS_SBUS);
    CHECK_EQ(rxbus_auto_at(1u), RXBUS_SUMD);
    CHECK_EQ(rxbus_auto_at(2u), RXBUS_CRSF);
    CHECK_EQ(rxbus_auto_at(3u), RXBUS_EXBUS_FAST);
    CHECK_EQ(rxbus_auto_at(4u), RXBUS_EXBUS);
    CHECK_EQ(rxbus_auto_at(5u), RXBUS_SBUS);   /* past the end */
    for (unsigned i = 0u; i < rxbus_auto_count(); ++i) {
        CHECK(rxbus_decoded(rxbus_auto_at(i)));
    }
}

TEST_CASE(a_new_search_asks_for_the_first_bus_and_goes_to_trying)
{
    rxbus_auto_t a;

    rxbus_auto_reset(&a);
    CHECK_EQ(a.state, RXBUS_AUTO_OFF);
    CHECK_EQ(rxbus_auto_bus(&a), RXBUS_SBUS);
    CHECK_EQ(step(&a, 1000u, false, 0u, true), RXBUS_SBUS);
    CHECK_EQ(a.state, RXBUS_AUTO_TRYING);
    CHECK(!a.counting);
    CHECK_EQ(rxbus_auto_bus(NULL), RXBUS_SBUS);
    rxbus_auto_reset(NULL);
    CHECK_EQ(rxbus_auto_step(NULL, NULL), RXBUS_SBUS);
}

TEST_CASE(a_bus_with_no_frames_is_left_after_exactly_600ms_of_an_open_line)
{
    rxbus_auto_t a;

    rxbus_auto_reset(&a);
    CHECK_EQ(step(&a, 1000u, true, 0u, true), RXBUS_SBUS);
    CHECK_EQ(step(&a, 1599u, true, 0u, true), RXBUS_SBUS);
    CHECK_EQ(step(&a, 1600u, true, 0u, true), RXBUS_SUMD);
    CHECK_EQ(a.tried, 1u);
    CHECK_EQ(a.state, RXBUS_AUTO_TRYING);
    /* The next bus's clock starts when its line is seen open. */
    CHECK_EQ(step(&a, 1610u, false, 0u, true), RXBUS_SUMD);
    CHECK_EQ(step(&a, 1700u, true, 0u, true), RXBUS_SUMD);
    CHECK_EQ(step(&a, 2299u, true, 0u, true), RXBUS_SUMD);
    CHECK_EQ(step(&a, 2300u, true, 0u, true), RXBUS_CRSF);
}

TEST_CASE(the_search_goes_round_and_starts_at_the_first_bus_again)
{
    rxbus_auto_t a;
    uint32_t t = 0u;
    /* The bus asked after the dwell of each: the next of the order. */
    const rxbus_id_t after[11] = {
        RXBUS_SUMD, RXBUS_CRSF, RXBUS_EXBUS_FAST, RXBUS_EXBUS, RXBUS_SBUS,
        RXBUS_SUMD, RXBUS_CRSF, RXBUS_EXBUS_FAST, RXBUS_EXBUS, RXBUS_SBUS,
        RXBUS_SUMD
    };

    rxbus_auto_reset(&a);
    for (unsigned i = 0u; i < 11u; ++i) {
        (void)step(&a, t, true, 0u, true);              /* the line is seen */
        t += RXBUS_AUTO_DWELL_MS;
        CHECK_EQ(step(&a, t, true, 0u, true), after[i]); /* the dwell is out */
        t += 10u;
    }
    CHECK_EQ(a.tried, 11u);
}

TEST_CASE(the_clock_runs_only_while_the_line_is_open_on_the_bus_asked)
{
    rxbus_auto_t a;

    rxbus_auto_reset(&a);
    (void)step(&a, 0u, true, 0u, true);
    (void)step(&a, 500u, true, 0u, true);
    /* The line closes for a moment (a stop, a status read): the dwell starts
     * again when it is open. */
    (void)step(&a, 501u, false, 0u, true);
    CHECK(!a.counting);
    CHECK_EQ(step(&a, 502u, true, 0u, true), RXBUS_SBUS);
    CHECK_EQ(step(&a, 1101u, true, 0u, true), RXBUS_SBUS);
    CHECK_EQ(step(&a, 1102u, true, 0u, true), RXBUS_SUMD);
    /* A line that never opens never gives up the bus. */
    for (uint32_t t = 1200u; t < 20000u; t += 100u) {
        CHECK_EQ(step(&a, t, false, 0u, true), RXBUS_SUMD);
    }
}

TEST_CASE(three_frames_find_a_bus_and_two_do_not)
{
    rxbus_auto_t a;

    rxbus_auto_reset(&a);
    (void)step(&a, 0u, true, 0u, true);
    CHECK_EQ(step(&a, 100u, true, RXBUS_AUTO_FRAMES - 1u, false), RXBUS_SBUS);
    CHECK_EQ(a.state, RXBUS_AUTO_TRYING);
    CHECK_EQ(step(&a, 101u, true, RXBUS_AUTO_FRAMES, false), RXBUS_SBUS);
    CHECK_EQ(a.state, RXBUS_AUTO_FOUND);
    /* A found bus is kept however long the dwell has run. */
    CHECK_EQ(step(&a, 50000u, true, 900u, false), RXBUS_SBUS);
    CHECK_EQ(a.state, RXBUS_AUTO_FOUND);
    CHECK_EQ(RXBUS_AUTO_FRAMES, 3u);
}

TEST_CASE(frames_with_wrong_tails_outnumbering_the_right_ones_find_no_bus)
{
    rxbus_auto_t a;
    rxbus_auto_in_t in = { 0u, true, 0u, 0u, true };

    rxbus_auto_reset(&a);
    (void)rxbus_auto_step(&a, &in);
    /* 3 frames and 1 bad: 8 > 3, not found.  16 and 2: 16 <= 16, found. */
    in.now_ms = 10u;
    in.frames = 3u;
    in.bad = 1u;
    in.silent = false;
    (void)rxbus_auto_step(&a, &in);
    CHECK_EQ(a.state, RXBUS_AUTO_TRYING);
    in.frames = 15u;
    in.bad = 2u;
    (void)rxbus_auto_step(&a, &in);
    CHECK_EQ(a.state, RXBUS_AUTO_TRYING);
    in.frames = 16u;
    (void)rxbus_auto_step(&a, &in);
    CHECK_EQ(a.state, RXBUS_AUTO_FOUND);
    CHECK_EQ(RXBUS_AUTO_BAD_RATIO, 8u);
}

TEST_CASE(frames_at_the_last_moment_of_the_dwell_still_find_the_bus)
{
    rxbus_auto_t a;

    rxbus_auto_reset(&a);
    (void)step(&a, 0u, true, 0u, true);
    CHECK_EQ(step(&a, 599u, true, 3u, false), RXBUS_SBUS);
    CHECK_EQ(a.state, RXBUS_AUTO_FOUND);
    rxbus_auto_reset(&a);
    (void)step(&a, 0u, true, 0u, true);
    CHECK_EQ(step(&a, 600u, true, 3u, false), RXBUS_SBUS);   /* found first */
    CHECK_EQ(a.state, RXBUS_AUTO_FOUND);
}

TEST_CASE(a_found_bus_is_lost_after_2000ms_of_silence_and_the_search_restarts)
{
    rxbus_auto_t a;

    rxbus_auto_reset(&a);
    (void)step(&a, 0u, true, 0u, true);
    (void)step(&a, 600u, true, 0u, true);   /* SUMD now */
    (void)step(&a, 700u, true, 0u, true);
    (void)step(&a, 800u, true, 5u, false);
    CHECK_EQ(a.state, RXBUS_AUTO_FOUND);
    CHECK_EQ(rxbus_auto_bus(&a), RXBUS_SUMD);
    /* silence from 1000ms: 1999ms later it is kept, 2000ms later it is not */
    CHECK_EQ(step(&a, 1000u, true, 5u, true), RXBUS_SUMD);
    CHECK_EQ(step(&a, 2999u, true, 5u, true), RXBUS_SUMD);
    CHECK_EQ(a.state, RXBUS_AUTO_FOUND);
    CHECK_EQ(step(&a, 3000u, true, 5u, true), RXBUS_SBUS);
    CHECK_EQ(a.state, RXBUS_AUTO_TRYING);
    CHECK(!a.counting);
}

TEST_CASE(a_frame_in_the_silence_starts_its_count_again)
{
    rxbus_auto_t a;

    rxbus_auto_reset(&a);
    (void)step(&a, 0u, true, 0u, true);
    (void)step(&a, 10u, true, 4u, false);
    CHECK_EQ(a.state, RXBUS_AUTO_FOUND);
    (void)step(&a, 100u, true, 4u, true);
    CHECK(a.silent_on);
    (void)step(&a, 2000u, true, 5u, false);   /* a frame at 1900ms of silence */
    CHECK(!a.silent_on);
    CHECK_EQ(step(&a, 2100u, true, 5u, true), RXBUS_SBUS);
    CHECK_EQ(step(&a, 4099u, true, 5u, true), RXBUS_SBUS);
    CHECK_EQ(a.state, RXBUS_AUTO_FOUND);
    (void)step(&a, 4100u, true, 5u, true);
    CHECK_EQ(a.state, RXBUS_AUTO_TRYING);
}

TEST_CASE(the_32_bit_clock_wraps_inside_a_dwell_and_inside_a_silence)
{
    rxbus_auto_t a;
    const uint32_t t0 = 0xFFFFFFFFu - 299u;

    rxbus_auto_reset(&a);
    (void)step(&a, t0, true, 0u, true);
    CHECK_EQ(step(&a, t0 + 599u, true, 0u, true), RXBUS_SBUS);
    CHECK_EQ(step(&a, t0 + 600u, true, 0u, true), RXBUS_SUMD);
    rxbus_auto_reset(&a);
    (void)step(&a, t0, true, 0u, true);
    (void)step(&a, t0 + 10u, true, 9u, false);
    (void)step(&a, t0 + 20u, true, 9u, true);
    CHECK_EQ(step(&a, t0 + 20u + 1999u, true, 9u, true), RXBUS_SBUS);
    CHECK_EQ(a.state, RXBUS_AUTO_FOUND);
    (void)step(&a, t0 + 20u + 2000u, true, 9u, true);
    CHECK_EQ(a.state, RXBUS_AUTO_TRYING);
}

int main(void)
{
    RUN(the_order_is_the_decoded_buses_in_a_fixed_sequence);
    RUN(a_new_search_asks_for_the_first_bus_and_goes_to_trying);
    RUN(a_bus_with_no_frames_is_left_after_exactly_600ms_of_an_open_line);
    RUN(the_search_goes_round_and_starts_at_the_first_bus_again);
    RUN(the_clock_runs_only_while_the_line_is_open_on_the_bus_asked);
    RUN(three_frames_find_a_bus_and_two_do_not);
    RUN(frames_with_wrong_tails_outnumbering_the_right_ones_find_no_bus);
    RUN(frames_at_the_last_moment_of_the_dwell_still_find_the_bus);
    RUN(a_found_bus_is_lost_after_2000ms_of_silence_and_the_search_restarts);
    RUN(a_frame_in_the_silence_starts_its_count_again);
    RUN(the_32_bit_clock_wraps_inside_a_dwell_and_inside_a_silence);
    return test_summary("rxbus_auto");
}
