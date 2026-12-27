/**
 * @file
 * @brief The bus search (rxbus_auto.h) on its own: the order, the dwell at its
 *         limits, the frames that find a bus, the clock that runs only while
 *         the line is open on the bus asked, the silence that starts the search
 *         again, and the 32-bit clock's wrap.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "rxbus_auto.h"

/* One pass with the line open on the bus asked. */
static rxbus_id_t step(rxbus_auto_t *a, uint32_t now, bool running,
                       uint32_t frames, bool silent)
{
    const rxbus_auto_in_t in = { now, running, frames, 0u, silent, false };

    return rxbus_auto_step(a, &in);
}

TEST_CASE(the_order_is_the_decoded_buses_in_a_fixed_sequence)
{
    CHECK_EQ(rxbus_auto_count(false), 5u);
    CHECK_EQ(rxbus_auto_at(0u, false), RXBUS_SBUS);
    CHECK_EQ(rxbus_auto_at(1u, false), RXBUS_SUMD);
    CHECK_EQ(rxbus_auto_at(2u, false), RXBUS_CRSF);
    CHECK_EQ(rxbus_auto_at(3u, false), RXBUS_EXBUS_FAST);
    CHECK_EQ(rxbus_auto_at(4u, false), RXBUS_EXBUS);
    CHECK_EQ(rxbus_auto_at(5u, false), RXBUS_SBUS);   /* past the end */
    for (unsigned i = 0u; i < rxbus_auto_count(false); ++i) {
        CHECK(rxbus_decoded(rxbus_auto_at(i, false)));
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
    rxbus_auto_in_t in = { 0u, true, 0u, 0u, true, false };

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

TEST_CASE(a_return_to_the_bus_found_before_starts_from_zero_evidence)
{
    rxbus_auto_t a;

    rxbus_auto_reset(&a);
    (void)step(&a, 0u, true, 0u, true);
    (void)step(&a, 100u, true, 50u, false);
    CHECK_EQ(a.state, RXBUS_AUTO_FOUND);
    /* silence: the decoder's counters stay at 50 while the line stays open */
    (void)step(&a, 200u, true, 50u, true);
    (void)step(&a, 2200u, true, 50u, true);
    CHECK_EQ(a.state, RXBUS_AUTO_TRYING);
    CHECK_EQ(rxbus_auto_bus(&a), RXBUS_SBUS);
    /* The old 50 frames are not evidence of the new trial. */
    CHECK_EQ(step(&a, 2210u, true, 50u, true), RXBUS_SBUS);
    CHECK_EQ(a.state, RXBUS_AUTO_TRYING);
    CHECK_EQ(step(&a, 2809u, true, 50u, true), RXBUS_SBUS);
    CHECK_EQ(step(&a, 2810u, true, 50u, true), RXBUS_SUMD);
    /* New frames of the same decoder after the trial opened do count. */
    rxbus_auto_reset(&a);
    (void)step(&a, 0u, true, 0u, true);
    (void)step(&a, 10u, true, 50u, false);
    (void)step(&a, 20u, true, 50u, true);
    (void)step(&a, 2020u, true, 50u, true);
    CHECK_EQ(a.state, RXBUS_AUTO_TRYING);
    (void)step(&a, 2025u, true, 50u, true);   /* the trial notes 50 */
    (void)step(&a, 2030u, true, 52u, false);
    CHECK_EQ(a.state, RXBUS_AUTO_TRYING);
    (void)step(&a, 2040u, true, 53u, false);
    CHECK_EQ(a.state, RXBUS_AUTO_FOUND);
}

TEST_CASE(a_missing_input_changes_nothing_and_a_fall_of_the_bad_count_counts_from_zero)
{
    rxbus_auto_t a;
    rxbus_auto_in_t in = { 0u, true, 40u, 9u, true, false };

    rxbus_auto_reset(&a);
    CHECK_EQ(rxbus_auto_step(&a, NULL), RXBUS_SBUS);
    CHECK_EQ(a.state, RXBUS_AUTO_OFF);
    /* The trial notes 40 frames and 9 bad tails; the decoder is reset and
     * the frame count has grown past the note again while the bad count has
     * not: the bad count alone is a reset. */
    (void)rxbus_auto_step(&a, &in);
    in.now_ms = 10u;
    in.frames = 45u;
    in.bad = 1u;
    (void)rxbus_auto_step(&a, &in);
    CHECK_EQ(a.base_frames, 0u);
    CHECK_EQ(a.base_bad, 0u);
    CHECK_EQ(a.state, RXBUS_AUTO_FOUND);       /* 45 frames, 1 bad: 1 in 45 */
}

TEST_CASE(a_decoder_reset_inside_a_trial_counts_from_zero)
{
    rxbus_auto_t a;

    rxbus_auto_reset(&a);
    (void)step(&a, 0u, true, 40u, true);   /* the trial notes 40 */
    (void)step(&a, 10u, true, 2u, false);  /* the decoder was reset: 2 frames */
    CHECK_EQ(a.state, RXBUS_AUTO_TRYING);
    (void)step(&a, 20u, true, 3u, false);
    CHECK_EQ(a.state, RXBUS_AUTO_FOUND);
}

/* A model of the line and the decoders for the property test: the counters
 * of a decoder run while the line is open on its bus and restart when a
 * different bus is opened; the same bus asked again keeps them. */
typedef struct {
    rxbus_id_t open;       /* the bus the line is open on */
    uint32_t   frames, bad;
    uint32_t   frame_us;   /* time of the last frame */
    uint32_t   closed_until;
} model_t;

static uint32_t rnd(uint32_t *s)
{
    *s ^= *s << 13;
    *s ^= *s >> 17;
    *s ^= *s << 5;
    return *s;
}

TEST_CASE(random_receivers_never_find_a_silent_bus_and_every_bus_gets_a_trial)
{
    for (uint32_t seed = 1u; seed <= 200u; ++seed) {
        uint32_t r = seed * 2654435761u | 1u;
        rxbus_auto_t a;
        model_t m = { RXBUS_COUNT, 0u, 0u, 0u, 0u };
        rxbus_id_t talks = RXBUS_SBUS;   /* the receiver's bus */
        int mode = 1;                    /* 0 silent, 1 sends, 2 noise */
        uint32_t seg_end = 0u;
        uint32_t trial_frames = 0u;      /* the counter when this trial began */
        bool was_counting = false;
        unsigned asked_mask = 0u;
        uint32_t mask_from = 0u;

        rxbus_auto_reset(&a);
        for (uint32_t t = 0u; t < 120000u; t += 10u) {
            rxbus_auto_in_t in;
            rxbus_id_t ask;
            const rxbus_auto_state_t before = (rxbus_auto_state_t)a.state;

            if (t >= seg_end) {
                mode = (int)(rnd(&r) % 3u);
                talks = rxbus_auto_at(rnd(&r) % rxbus_auto_count(false), false);
                seg_end = t + 500u + rnd(&r) % 6000u;
                asked_mask = 0u;
                mask_from = t;
            }
            /* the line follows the ask with a switch time */
            ask = rxbus_auto_bus(&a);
            if (m.open != ask) {
                m.open = ask;
                m.frames = 0u;
                m.bad = 0u;
                m.closed_until = t + 5u + rnd(&r) % 60u;
            }
            if (t >= m.closed_until) {
                if (mode == 1 && talks == m.open && t - m.frame_us >= 14u) {
                    ++m.frames;
                    m.frame_us = t;
                } else if (mode == 2) {
                    m.bad += rnd(&r) % 3u;
                    if (rnd(&r) % 40u == 0u) {
                        ++m.frames;
                    }
                }
            }
            in.now_ms = t;
            in.running = t >= m.closed_until;
            in.frames = m.frames;
            in.bad = m.bad;
            in.silent = !(m.frame_us + 100u > t && m.frames > 0u);
            (void)rxbus_auto_step(&a, &in);
            asked_mask |= 1u << rxbus_auto_bus(&a);
            if (a.counting && !was_counting) {
                trial_frames = in.frames;
            }
            was_counting = a.counting;
            if (before == RXBUS_AUTO_TRYING && a.state == RXBUS_AUTO_FOUND) {
                /* new frames since the trial opened, of the bus asked */
                CHECK(in.frames >= trial_frames + RXBUS_AUTO_FRAMES
                      || in.frames < trial_frames);
                CHECK_EQ(m.open, rxbus_auto_bus(&a));
            }
            if (a.state == RXBUS_AUTO_FOUND) {
                asked_mask = 0u;
                mask_from = t;
            }
            /* While nothing is found every bus is tried within a cycle:
             * 5 trials of 600ms and the switch time of each. */
            if (a.state == RXBUS_AUTO_TRYING && t - mask_from > 5u * 700u + 100u) {
                unsigned all = 0u;

                for (unsigned i = 0u; i < rxbus_auto_count(false); ++i) {
                    all |= 1u << rxbus_auto_at(i, false);
                }
                if (mode != 1 || talks == RXBUS_COUNT) {
                    CHECK_EQ(asked_mask & all, all);
                }
                asked_mask = 0u;
                mask_from = t;
            }
        }
    }
}

TEST_CASE(a_held_search_counts_no_time_and_loses_no_bus)
{
    rxbus_auto_t a;

    rxbus_auto_reset(&a);
    (void)step(&a, 0u, true, 0u, true);
    (void)step(&a, 500u, true, 0u, true);
    rxbus_auto_hold(&a);                       /* parked: nothing counts */
    CHECK(!a.counting);
    CHECK_EQ(rxbus_auto_bus(&a), RXBUS_SBUS);
    /* the line opens again: a full turn from there */
    CHECK_EQ(step(&a, 9000u, true, 0u, true), RXBUS_SBUS);
    CHECK_EQ(step(&a, 9599u, true, 0u, true), RXBUS_SBUS);
    CHECK_EQ(step(&a, 9600u, true, 0u, true), RXBUS_SUMD);
    /* a found bus held in silence starts its loss time anew */
    rxbus_auto_reset(&a);
    (void)step(&a, 0u, true, 0u, true);
    (void)step(&a, 10u, true, 9u, false);
    (void)step(&a, 20u, true, 9u, true);
    CHECK(a.silent_on);
    rxbus_auto_hold(&a);
    CHECK(!a.silent_on);
    (void)step(&a, 5000u, true, 9u, true);
    CHECK_EQ(a.state, RXBUS_AUTO_FOUND);
    (void)step(&a, 6999u, true, 9u, true);
    CHECK_EQ(a.state, RXBUS_AUTO_FOUND);
    (void)step(&a, 7000u, true, 9u, true);
    CHECK_EQ(a.state, RXBUS_AUTO_TRYING);
    rxbus_auto_hold(NULL);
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

/* One pass on an IOmcu that takes PPM. */
static rxbus_id_t step_ppm(rxbus_auto_t *a, uint32_t now, bool running,
                           uint32_t frames, bool silent)
{
    const rxbus_auto_in_t in = { now, running, frames, 0u, silent, true };

    return rxbus_auto_step(a, &in);
}

TEST_CASE(ppm_is_the_last_of_the_order_and_only_where_the_iomcu_takes_it)
{
    CHECK_EQ(rxbus_auto_count(true), 6u);
    CHECK_EQ(rxbus_auto_at(4u, true), RXBUS_EXBUS);
    CHECK_EQ(rxbus_auto_at(5u, true), RXBUS_PPM);
    CHECK_EQ(rxbus_auto_at(6u, true), RXBUS_SBUS);   /* past the end */
    CHECK_EQ(rxbus_auto_count(false), 5u);
    CHECK_EQ(rxbus_auto_at(5u, false), RXBUS_SBUS);  /* no PPM: past the end */
    for (unsigned i = 0u; i < rxbus_auto_count(false); ++i) {
        CHECK(rxbus_auto_at(i, false) != RXBUS_PPM);
    }
}

/* Ends the turn of the bus asked: 600ms after the line was seen open on it.
 * @p t is when the turn began and moves to when the next one does. */
static rxbus_id_t turn(rxbus_auto_t *a, uint32_t *t)
{
    CHECK_EQ(rxbus_auto_step(a, &(rxbus_auto_in_t){ *t + 599u, true, 0u, 0u,
                                                    true, true }),
             rxbus_auto_bus(a));
    *t += 600u;
    {
        const rxbus_id_t next = step_ppm(a, *t, true, 0u, true);

        /* The next pass is the first on the new bus: its turn begins. */
        (void)step_ppm(a, *t, true, 0u, true);
        return next;
    }
}

TEST_CASE(a_lap_with_ppm_asks_it_after_ex125_and_starts_again_at_sbus)
{
    rxbus_auto_t a;
    const rxbus_id_t want[] = {
        RXBUS_SUMD, RXBUS_CRSF, RXBUS_EXBUS_FAST, RXBUS_EXBUS, RXBUS_PPM,
        RXBUS_SBUS, RXBUS_SUMD,
    };
    uint32_t t = 0u;

    rxbus_auto_reset(&a);
    (void)step_ppm(&a, t, true, 0u, true);
    for (unsigned i = 0u; i < sizeof(want) / sizeof(want[0]); ++i) {
        CHECK_EQ(turn(&a, &t), want[i]);
    }
    /* 6 turns of 600ms make the lap of 3.6s. */
    CHECK_EQ(a.tried, 7u);
    CHECK_EQ(t, 4200u);
}

TEST_CASE(ppm_is_found_by_3_frames_and_kept)
{
    rxbus_auto_t a;
    uint32_t t = 0u;

    rxbus_auto_reset(&a);
    (void)step_ppm(&a, t, true, 0u, true);
    for (unsigned i = 0u; i < 5u; ++i) {
        (void)turn(&a, &t);
    }
    CHECK_EQ(rxbus_auto_bus(&a), RXBUS_PPM);
    CHECK_EQ(step_ppm(&a, t + 200u, true, 2u, false), RXBUS_PPM);
    CHECK_EQ(a.state, RXBUS_AUTO_TRYING);
    CHECK_EQ(step_ppm(&a, t + 300u, true, 3u, false), RXBUS_PPM);
    CHECK_EQ(a.state, RXBUS_AUTO_FOUND);
    /* Kept while it sends: no turn ends it. */
    CHECK_EQ(step_ppm(&a, t + 5000u, true, 90u, false), RXBUS_PPM);
}

TEST_CASE(an_iomcu_that_stops_taking_ppm_ends_the_search_on_it)
{
    rxbus_auto_t a;
    uint32_t t = 0u;

    rxbus_auto_reset(&a);
    (void)step_ppm(&a, t, true, 0u, true);
    for (unsigned i = 0u; i < 5u; ++i) {
        (void)turn(&a, &t);
    }
    CHECK_EQ(rxbus_auto_bus(&a), RXBUS_PPM);
    /* The link came up with an older IOmcu: the order has 5 buses. */
    CHECK_EQ(step(&a, t + 100u, true, 0u, true), RXBUS_SBUS);
    CHECK_EQ(rxbus_auto_bus(&a), RXBUS_SBUS);
    CHECK_EQ(a.start_ms, t + 100u);          /* S.BUS's turn begins now */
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
    RUN(a_return_to_the_bus_found_before_starts_from_zero_evidence);
    RUN(a_missing_input_changes_nothing_and_a_fall_of_the_bad_count_counts_from_zero);
    RUN(a_decoder_reset_inside_a_trial_counts_from_zero);
    RUN(random_receivers_never_find_a_silent_bus_and_every_bus_gets_a_trial);
    RUN(a_held_search_counts_no_time_and_loses_no_bus);
    RUN(frames_at_the_last_moment_of_the_dwell_still_find_the_bus);
    RUN(a_found_bus_is_lost_after_2000ms_of_silence_and_the_search_restarts);
    RUN(a_frame_in_the_silence_starts_its_count_again);
    RUN(the_32_bit_clock_wraps_inside_a_dwell_and_inside_a_silence);
    RUN(ppm_is_the_last_of_the_order_and_only_where_the_iomcu_takes_it);
    RUN(a_lap_with_ppm_asks_it_after_ex125_and_starts_again_at_sbus);
    RUN(ppm_is_found_by_3_frames_and_kept);
    RUN(an_iomcu_that_stops_taking_ppm_ends_the_search_on_it);
    return test_summary("rxbus_auto");
}
