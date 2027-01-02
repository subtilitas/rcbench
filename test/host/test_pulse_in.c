/**
 * @file
 * @brief The pulse input's ring reader and windowed rpm
 *        (protocols/pulse_in/pulse_in.c), on a ring the test writes as the
 *        DMA (direct memory access) channel does.
 *
 * Under test:
 *  - the conversions: microseconds and hold-off to ticks, magnets to pulses;
 *  - the range: 4Hz and 20kHz have a value, 3.9Hz and 20.5kHz have none, for
 *    1 to 84 pulses a turn;
 *  - the window: whole turns of 20ms or more, so unevenly spaced marks give
 *    the turn's rpm; at low speed the pulses of 250ms;
 *  - one missing and one double edge move the value by one pulse of the
 *    window and are gone once the window has passed them;
 *  - silence: a value at 250ms, QUIET after it, and the way back;
 *  - the counter's wrap at 114.5s, the ring's wrap, a lap of the ring before
 *    and after the first word, a dropped word, a call too late;
 *  - a slot the write position names before the memory has it.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "pulse_in.h"

#define HZ    ((double)PULSE_IN_TICK_HZ)
#define MS(n) ((uint64_t)(n) * 37500u)   /* ticks */

static pulse_in_t p;
static pulse_in_reading_t r;
static uint32_t ring[PULSE_IN_RING_WORDS];
static uint32_t wr;

static void fresh(void)
{
    memset(ring, 0, sizeof(ring));
    wr = 0u;
    pulse_in_init(&p);
}

/* The DMA writes the word of an edge at tick @p t. */
static void put(uint64_t t)
{
    ring[wr++ % PULSE_IN_RING_WORDS] = 0u - (uint32_t)t;
}

static pulse_in_state_t step(uint64_t now, uint32_t per_turn)
{
    CHECK(pulse_in_step(&p, ring, wr, now, false, per_turn, &r));
    return r.state;
}

/* Edges at @p hz from @p from up to @p to, a step every 20ms; the next
 * edge's tick comes back. */
static double feed(double from, uint64_t to, double hz, uint32_t per_turn)
{
    double t = from;
    uint64_t next = (uint64_t)from + MS(20);
    while (next <= to) {
        for (; t <= (double)next; t += HZ / hz) {
            put((uint64_t)t);
        }
        (void)step(next, per_turn);
        next += MS(20);
    }
    return t;
}

TEST_CASE(the_conversions_hold_at_their_limits)
{
    CHECK_EQ(pulse_in_ticks(0u), 0u);
    CHECK_EQ(pulse_in_ticks(2u), 75u);
    CHECK_EQ(pulse_in_ticks(1000000u), PULSE_IN_TICK_HZ);
    CHECK_EQ(pulse_in_hold_ticks(0u), 0u);
    CHECK_EQ(pulse_in_hold_ticks(1u), 1u);
    CHECK_EQ(pulse_in_hold_ticks(80u), 3u);
    CHECK_EQ(pulse_in_hold_ticks(81u), 4u);
    CHECK_EQ(pulse_in_hold_ticks(PULSE_IN_HOLD_MAX_NS), 938u);
    CHECK_EQ(pulse_in_hold_ticks(PULSE_IN_HOLD_MAX_NS + 1u), 0u);
    /* 14 magnets: 7 or 14 pulses, by what the sensor gives. */
    CHECK_EQ(pulse_in_per_turn(14u, 1u), 7u);
    CHECK_EQ(pulse_in_per_turn(14u, 2u), 14u);
    CHECK_EQ(pulse_in_per_turn(2u, 1u), 1u);
    CHECK_EQ(pulse_in_per_turn(84u, 2u), 84u);
    CHECK_EQ(pulse_in_per_turn(86u, 2u), 0u);
    CHECK_EQ(pulse_in_per_turn(0u, 1u), 0u);
    CHECK_EQ(pulse_in_per_turn(13u, 1u), 0u);
    CHECK_EQ(pulse_in_per_turn(14u, 0u), 0u);
    CHECK_EQ(pulse_in_per_turn(14u, 0xFFFFFFFFu), 0u);
}

TEST_CASE(the_range_is_4hz_to_20khz_for_every_pulse_count)
{
    static const uint32_t per[] = { 1u, 2u, 7u, 14u, 41u, 84u };
    static const double rate[] = { 4.0, 5.3, 48.0, 51.0, 700.0, 4200.0,
                                   19999.0, 20000.0 };
    for (unsigned i = 0; i < sizeof(per) / sizeof(per[0]); ++i) {
        for (unsigned j = 0; j < sizeof(rate) / sizeof(rate[0]); ++j) {
            fresh();
            (void)feed(1000.0, MS(1021), rate[j], per[i]);
            CHECK_EQ(r.state, PULSE_IN_RUNS);
            CHECK_NEAR(r.chz / 100.0, rate[j], rate[j] * 1e-5 + 0.01);
            CHECK_NEAR(r.rpm, rate[j] * 60.0 / per[i],
                       rate[j] * 60.0 / per[i] * 1e-5 + 0.51);
            CHECK(r.window > 0u);
            CHECK_EQ(r.overruns, 0u);
        }
        /* Too slow: never a value. */
        fresh();
        for (uint64_t t = 1000u, now = MS(20); now < MS(3000); now += MS(20)) {
            for (; t <= now; t += (uint64_t)(HZ / 3.9)) {
                put(t);
            }
            CHECK(step(now, per[i]) != PULSE_IN_RUNS);
            CHECK_EQ(r.rpm, 0u);
        }
        /* Too fast: by the mean, and by a history under 20ms. */
        fresh();
        (void)feed(1000.0, MS(201), 20500.0, per[i]);
        CHECK_EQ(r.state, PULSE_IN_FAST);
        CHECK_EQ(r.chz, 0u);
        fresh();
        (void)feed(1000.0, MS(201), 40000.0, per[i]);
        CHECK_EQ(r.state, PULSE_IN_FAST);
        CHECK_EQ(r.rpm, 0u);
    }
}

TEST_CASE(a_value_needs_20ms_of_whole_turns)
{
    /* 1kHz, 7 pulses a turn: 3 turns are 21ms. */
    fresh();
    uint64_t t = MS(100);
    for (unsigned i = 0; i < 21u; ++i, t += MS(1)) {
        put(t);
        CHECK_EQ(step(t, 7u), PULSE_IN_WAIT);
    }
    put(t);
    CHECK_EQ(step(t, 7u), PULSE_IN_RUNS);
    CHECK_EQ(r.window, 21u);
    CHECK_EQ(r.chz, 100000u);
    CHECK_EQ(r.rpm, 8571u);
    CHECK_EQ(r.edges, 22u);
    CHECK_EQ(r.age_ms, 0u);
    /* The same edges with another pulse count. */
    CHECK_EQ(step(t + MS(3), 2u), PULSE_IN_RUNS);
    CHECK_EQ(r.window, 20u);
    CHECK_EQ(r.rpm, 30000u);
    CHECK_EQ(r.age_ms, 3u);
}

TEST_CASE(a_turn_longer_than_250ms_gives_the_pulses_that_fit)
{
    /* 50Hz, 14 pulses a turn: a turn is 280ms, 12 pulses are 240ms. */
    fresh();
    uint64_t t = MS(10);
    for (unsigned i = 0; i < 12u; ++i, t += MS(20)) {
        put(t);
        CHECK_EQ(step(t, 14u), PULSE_IN_WAIT);
    }
    put(t);
    CHECK_EQ(step(t, 14u), PULSE_IN_WAIT);       /* 240ms: a turn may end */
    CHECK_EQ(step(t + MS(10), 14u), PULSE_IN_RUNS);
    CHECK_EQ(r.window, 12u);
    CHECK_EQ(r.chz, 5000u);
    CHECK_EQ(r.rpm, 214u);
}

TEST_CASE(uneven_marks_give_the_turn)
{
    /* 2 marks, 30% and 70% of a turn of 7ms: 8,571rpm at every edge. */
    fresh();
    uint64_t t = MS(1);
    for (unsigned i = 0; i < 60u; ++i) {
        put(t);
        if (step(t, 2u) == PULSE_IN_RUNS) {
            CHECK_EQ(r.rpm, 8571u);
            CHECK_EQ(r.window % 2u, 0u);
        } else {
            CHECK(i < 7u);
        }
        t += (i % 2u == 0u) ? 78750u : 183750u;
    }
}

/* 7 pulses a turn at 1kHz with edge 40 missing, or a second one 100us after
 * it: the largest error in permille, and the edges it lasted. */
static void fault(bool missing, double *worst, unsigned *lasted)
{
    fresh();
    *worst = 0.0;
    *lasted = 0u;
    for (unsigned i = 0; i < 120u; ++i) {
        const uint64_t t = MS(10 + i);
        if (i != 40u || !missing) {
            put(t);
        }
        if (i == 40u && !missing) {
            put(t + 3750u);
        }
        if (step(t + 4000u, 7u) != PULSE_IN_RUNS) {
            CHECK(i < 21u);
            continue;
        }
        const double err = (r.chz / 100.0 - 1000.0);
        const double size = err < 0 ? -err : err;
        *worst = size > *worst ? size : *worst;
        *lasted += size > 0.5 ? 1u : 0u;
    }
    CHECK_EQ(r.chz, 100000u);
}

TEST_CASE(one_missing_or_double_edge_costs_one_pulse_of_the_window)
{
    double worst;
    unsigned lasted;
    fault(true, &worst, &lasted);
    CHECK(worst > 40.0 && worst <= 1000.0 / 21.0 + 1.0);
    CHECK(lasted >= 20u && lasted <= 22u);
    fault(false, &worst, &lasted);
    CHECK(worst > 40.0 && worst <= 1000.0 / 19.0 + 1.0);
    CHECK(lasted >= 20u && lasted <= 29u);
}

TEST_CASE(silence_is_quiet_after_250ms_and_the_value_comes_back)
{
    fresh();
    /* None since the start: unknown first, then quiet. */
    CHECK_EQ(step(MS(250), 7u), PULSE_IN_WAIT);
    CHECK_EQ(step(MS(251), 7u), PULSE_IN_QUIET);
    CHECK_EQ(r.age_ms, 251u);
    (void)feed((double)MS(300), MS(400), 1000.0, 7u);
    CHECK_EQ(r.state, PULSE_IN_RUNS);
    const uint64_t last = p.t_last;
    CHECK_EQ(step(last + MS(250), 7u), PULSE_IN_RUNS);
    CHECK_EQ(r.age_ms, 250u);
    CHECK_EQ(step(last + MS(251), 7u), PULSE_IN_QUIET);
    CHECK_EQ(r.chz, 0u);
    CHECK_EQ(r.rpm, 0u);
    CHECK_EQ(r.window, 0u);
    /* The first edges after it are not measured against the ones before. */
    const uint64_t again = last + MS(260);
    put(again);
    CHECK_EQ(step(again, 1u), PULSE_IN_WAIT);
    put(again + MS(25));
    CHECK_EQ(step(again + MS(25), 1u), PULSE_IN_RUNS);
    CHECK_EQ(r.chz, 4000u);
    /* The same when no call fell into the pause. */
    put(again + MS(300));
    put(again + MS(325));
    CHECK_EQ(step(again + MS(325), 1u), PULSE_IN_RUNS);
    CHECK_EQ(r.window, 1u);
    CHECK_EQ(r.chz, 4000u);
    /* And a longer turn waits for its 250ms from the first edge after it. */
    put(again + MS(700));
    put(again + MS(725));
    CHECK_EQ(step(again + MS(725), 14u), PULSE_IN_WAIT);
}

TEST_CASE(the_counters_wrap_changes_nothing)
{
    /* Quiet until 200ms before the wrap at 2^32 ticks, then 1kHz over it. */
    fresh();
    const uint64_t wrap = 1ull << 32;
    for (uint64_t now = MS(1000); now < wrap - MS(200); now += MS(1000)) {
        CHECK_EQ(step(now, 7u), PULSE_IN_QUIET);
    }
    double t = (double)(wrap - MS(200));
    uint64_t now = (uint64_t)t + MS(20);
    for (unsigned i = 0; i < 20u; ++i, now += MS(20)) {
        for (; t <= (double)now; t += 37500.0) {
            put((uint64_t)t);
        }
        (void)step(now, 7u);
        if (i >= 2u) {
            CHECK_EQ(r.state, PULSE_IN_RUNS);
            CHECK_EQ(r.chz, 100000u);
        }
    }
    CHECK_EQ(r.overruns, 0u);
    CHECK(p.t_last > wrap);
}

TEST_CASE(the_ring_wraps_and_a_lap_is_an_overrun)
{
    /* 400 words a step at 20kHz, 20 rounds of the ring. */
    fresh();
    double t = feed(1000.0, MS(1001), 20000.0, 14u);
    CHECK_EQ(r.state, PULSE_IN_RUNS);
    CHECK_EQ(r.overruns, 0u);
    CHECK(wr > 19u * PULSE_IN_RING_WORDS);
    CHECK_EQ(r.edges, wr);
    /* One word less than a round is taken whole. */
    for (unsigned i = 0; i < PULSE_IN_RING_WORDS - 1u; ++i, t += 1875.0) {
        put((uint64_t)t);
    }
    CHECK_EQ(step((uint64_t)t, 14u), PULSE_IN_RUNS);
    CHECK(!r.overrun);
    /* A whole round puts the write position back where it was. */
    for (unsigned i = 0; i < PULSE_IN_RING_WORDS; ++i, t += 1875.0) {
        put((uint64_t)t);
    }
    CHECK_EQ(step((uint64_t)t, 14u), PULSE_IN_WAIT);
    CHECK(r.overrun);
    CHECK_EQ(r.chz, 0u);
    CHECK_EQ(r.overruns, 1u);
    /* A round and a bit. */
    for (unsigned i = 0; i < PULSE_IN_RING_WORDS + 9u; ++i, t += 1875.0) {
        put((uint64_t)t);
    }
    CHECK_EQ(step((uint64_t)t, 14u), PULSE_IN_WAIT);
    CHECK_EQ(r.overruns, 2u);
    /* And the value comes back. */
    (void)feed(t, (uint64_t)t + MS(50), 20000.0, 14u);
    CHECK(!r.overrun);
    CHECK_EQ(r.state, PULSE_IN_RUNS);
    CHECK_EQ(r.chz, 2000000u);
}

TEST_CASE(a_lap_before_the_first_word_is_an_overrun)
{
    for (unsigned over = 0; over < 2u; ++over) {
        fresh();
        uint64_t t = 1000u;
        for (unsigned i = 0; i < PULSE_IN_RING_WORDS + over; ++i, t += 1875u) {
            put(t);
        }
        CHECK_EQ(step(t, 1u), PULSE_IN_WAIT);
        CHECK(r.overrun);
    }
}

TEST_CASE(a_dropped_word_ends_the_window)
{
    fresh();
    double t = feed(1000.0, MS(101), 1000.0, 7u);
    CHECK_EQ(r.state, PULSE_IN_RUNS);
    const uint64_t now = (uint64_t)t;
    put(now);
    CHECK(pulse_in_step(&p, ring, wr, now + 200u, true, 7u, &r));
    CHECK_EQ(r.state, PULSE_IN_WAIT);
    CHECK(r.overrun);
    /* An edge stamped before that call's time and written after its write
     * position is taken. */
    put(now + 190u);
    CHECK_EQ(step(now + MS(1), 7u), PULSE_IN_WAIT);
    CHECK(!r.overrun);
    CHECK_EQ(p.n, 1u);
    /* No edge after a loss is quiet 250ms later. */
    CHECK_EQ(step(now + MS(300), 7u), PULSE_IN_QUIET);
}

TEST_CASE(a_call_after_half_a_wrap_is_an_overrun)
{
    fresh();
    (void)feed(1000.0, MS(101), 1000.0, 7u);
    const uint64_t last = p.t_call;
    put(last + MS(10));
    CHECK_EQ(step(last + 0x7FFFFFFFu, 7u), PULSE_IN_QUIET);
    CHECK(!r.overrun);
    put(last + 0x7FFFFFFFu + MS(10));
    CHECK_EQ(step(last + 0x7FFFFFFFu + 0x80000000u, 7u), PULSE_IN_WAIT);
    CHECK(r.overrun);
}

TEST_CASE(a_slot_not_written_yet_waits_for_the_next_call)
{
    /* On the cleared ring, and a round later on an old word. */
    fresh();
    uint64_t t = MS(1);
    for (unsigned round = 0; round < 2u; ++round) {
        for (unsigned i = 0; i < 30u; ++i, t += MS(1)) {
            put(t);
        }
        const uint32_t slot = wr % PULSE_IN_RING_WORDS;
        const uint32_t old = ring[slot];
        put(t);                              /* the position has moved ... */
        const uint32_t word = ring[slot];
        ring[slot] = old;                    /* ... the memory has not */
        CHECK_EQ(step(t, 7u), PULSE_IN_RUNS);
        CHECK(!r.overrun);
        CHECK_EQ(r.edges, wr - 1u);
        CHECK_EQ(r.chz, 100000u);
        ring[slot] = word;
        CHECK_EQ(step(t + 100u, 7u), PULSE_IN_RUNS);
        CHECK_EQ(r.edges, wr);
        CHECK_EQ(r.chz, 100000u);
        t += MS(1);
        while (wr < PULSE_IN_RING_WORDS + 40u && round == 0u) {
            for (unsigned i = 0; i < 20u; ++i, t += MS(1)) {
                put(t);
            }
            (void)step(t, 7u);
        }
    }
}

TEST_CASE(an_edge_a_little_ahead_of_the_callers_clock_is_taken)
{
    fresh();
    for (unsigned i = 0; i < 40u; ++i) {
        put(MS(1 + i));
        (void)step(MS(1 + i) - 75u, 7u);      /* 2us behind */
        CHECK_EQ(r.edges, i + 1u);
        CHECK_EQ(r.age_ms, 0u);
    }
    CHECK_EQ(r.state, PULSE_IN_RUNS);
    CHECK_EQ(r.chz, 100000u);
}

TEST_CASE(wrong_arguments_are_refused_and_take_nothing)
{
    fresh();
    put(1000u);
    CHECK(!pulse_in_step(NULL, ring, wr, 2000u, false, 1u, &r));
    CHECK(!pulse_in_step(&p, NULL, wr, 2000u, false, 1u, &r));
    CHECK(!pulse_in_step(&p, ring, wr, 2000u, false, 1u, NULL));
    CHECK(!pulse_in_step(&p, ring, wr, 2000u, false, 0u, &r));
    CHECK(!pulse_in_step(&p, ring, wr, 2000u, false, 85u, &r));
    CHECK_EQ(p.edges, 0u);
    pulse_in_init(NULL);
    CHECK(pulse_in_step(&p, ring, wr, 2000u, false, 84u, &r));
    CHECK_EQ(r.edges, 1u);
}

int main(void)
{
    RUN(the_conversions_hold_at_their_limits);
    RUN(the_range_is_4hz_to_20khz_for_every_pulse_count);
    RUN(a_value_needs_20ms_of_whole_turns);
    RUN(a_turn_longer_than_250ms_gives_the_pulses_that_fit);
    RUN(uneven_marks_give_the_turn);
    RUN(one_missing_or_double_edge_costs_one_pulse_of_the_window);
    RUN(silence_is_quiet_after_250ms_and_the_value_comes_back);
    RUN(the_counters_wrap_changes_nothing);
    RUN(the_ring_wraps_and_a_lap_is_an_overrun);
    RUN(a_lap_before_the_first_word_is_an_overrun);
    RUN(a_dropped_word_ends_the_window);
    RUN(a_call_after_half_a_wrap_is_an_overrun);
    RUN(a_slot_not_written_yet_waits_for_the_next_call);
    RUN(an_edge_a_little_ahead_of_the_callers_clock_is_taken);
    RUN(wrong_arguments_are_refused_and_take_nothing);
    return test_summary("pulse_in");
}
