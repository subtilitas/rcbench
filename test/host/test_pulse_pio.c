/**
 * @file
 * @brief The pulse input's PIO (programmable input/output) program, run on
 *        the host (protocols/pulse_in/rp2350/pulse_cap.pio), and the reader
 *        behind it (protocols/pulse_in/pulse_in.c).
 *
 * The program is assembled from its source and run by the model of
 * pulse_pio_model.h, which fills a ring as the DMA (direct memory access)
 * channel does.  The assembled words are held to
 * fixtures/pulse_cap_words.txt, which is pioasm's output.
 *
 * Under test:
 *  - every decrement of X lies 4 cycles after the one before, over edges of
 *    every spacing and over the counter's wrap;
 *  - a stamp is the rise's cycle over 4, to one tick;
 *  - the hold-off: a low of 4H cycles is kept, one of 4H - 4 never, at every
 *    phase of the grid; a high pulse of 7 cycles is always seen;
 *  - chatter on both edges of a pulse gives one word a pulse, and a spike in
 *    a long low gives one more;
 *  - the start: a line that is high, or goes low, gives no word;
 *  - a DMA channel that does not run: 8 words stay, the rest sets RXSTALL,
 *    and the reader reports the loss;
 *  - 4Hz to 20kHz with jitter, chatter and narrow lows through the ring and
 *    the reader, the reader called every 20ms.
 *
 * The host has no PIO.  What the model takes from the RP2350 datasheet: the
 * 2-cycle input delay (11.5.6.3), the 8-word joined FIFO (11.5.3), a push
 * that drops (11.4.6.2), delay cycles after either way of a jump (11.4.2.2).
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "pulse_in.h"
#include "pulse_pio_model.h"

#define CPU_HZ 150000000ull
#define HOLD   188u                    /* 5us in ticks */
#define US(n)  ((uint64_t)(n) * 150u)  /* cycles */

static uint64_t rng = 0x9E3779B97F4A7C15ull;

static uint32_t rnd(uint32_t below)
{
    rng ^= rng << 13;
    rng ^= rng >> 7;
    rng ^= rng << 17;
    return (uint32_t)(rng >> 16) % below;
}

/* The tick a word stands for. */
static uint32_t tick(uint32_t word)
{
    return 0u - word;
}

TEST_CASE(the_program_is_the_10_words_pioasm_gives)
{
    CHECK(pm_assemble(PULSE_CAP_PIO));
    FILE *f = fopen(PULSE_CAP_WORDS, "r");
    CHECK(f != NULL);
    if (f == NULL) {
        return;
    }
    unsigned v, n = 0;
    while (fscanf(f, "%x", &v) == 1) {
        CHECK(n < pm_len);
        if (n < pm_len) {
            CHECK_EQ(pm_prog[n], v);
        }
        ++n;
    }
    fclose(f);
    CHECK_EQ(n, 10u);
    CHECK_EQ(pm_len, 10u);
    CHECK_EQ(pm_high, 2u);
    CHECK_EQ(pm_wrap_target, 7u);
    CHECK_EQ(pm_wrap, 9u);
    CHECK_EQ(pulse_in_hold_ticks(PULSE_IN_HOLD_NS), HOLD);
}

TEST_CASE(x_keeps_time_whatever_the_line_does)
{
    /* From 0 and from 1,000 ticks before the wrap, edges 1 cycle to 40us
     * apart. */
    for (unsigned from = 0; from < 2u; ++from) {
        const uint32_t x0 = from == 0u ? 0u : 1000u;
        pm_reset(3u, true, x0);
        uint64_t t = 50u;
        bool level = false;
        for (unsigned i = 0; i < 20000u; ++i) {
            pm_edge(t, level);
            level = !level;
            t += 1u + rnd(i % 3u == 0u ? 6000u : 40u);
        }
        pm_run(t);
        CHECK_EQ(pm.bad_dec, 0u);
        /* One decrement every 4 cycles from cycle 0. */
        CHECK_NEAR((double)(x0 - pm.x), (double)pm.cyc / 4.0, 1.5);
        CHECK(pm.pushed > 1000u);
    }
}

TEST_CASE(a_stamp_is_the_rise_to_one_tick)
{
    pm_reset(HOLD, true, 0u);
    uint64_t at[400];
    uint64_t t = 1000u;
    for (unsigned i = 0; i < 400u; ++i) {
        pm_edge(t, false);
        t += US(10) + rnd(1000u);
        pm_edge(t, true);
        at[i] = t;
        t += US(3) + rnd(1000u);
    }
    pm_run(t + 1000u);
    CHECK_EQ(pm.pushed, 400u);
    for (unsigned i = 0; i < 400u; ++i) {
        /* Seen 2 to 5 cycles after it: the synchroniser and the grid. */
        const double late = 4.0 * tick(pm.ring[i]) - (double)at[i];
        CHECK(late >= 0.0 && late <= 8.0);
    }
}

TEST_CASE(the_hold_off_is_exact_to_one_step_of_the_grid)
{
    for (unsigned phase = 0; phase < 4u; ++phase) {
        for (unsigned low = 4u * HOLD - 12u; low <= 4u * HOLD + 12u; ++low) {
            pm_reset(HOLD, true, 0u);
            pm_edge(1000u + phase, false);
            pm_edge(1000u + phase + low, true);
            pm_run(3000u);
            if (low >= 4u * HOLD) {
                CHECK_EQ(pm.pushed, 1u);
            } else if (low <= 4u * HOLD - 4u) {
                CHECK_EQ(pm.pushed, 0u);
            }
        }
    }
}

TEST_CASE(a_high_pulse_of_7_cycles_is_always_seen)
{
    /* After a low of any length from the hold-off on. */
    for (unsigned low = 4u * HOLD; low < 4u * HOLD + 40u; ++low) {
        pm_reset(HOLD, true, 0u);
        pm_edge(1001u, false);
        pm_edge(1001u + low, true);
        pm_edge(1001u + low + 7u, false);
        pm_run(4000u);
        CHECK_EQ(pm.pushed, 1u);
    }
}

/* One pulse at @p t: a rise and a fall @p high cycles on, each with up to
 * 6 false pairs of edges within 4us.  The first high is long enough to be
 * seen, 7 cycles. */
static void chattering_pulse(uint64_t t, uint64_t high)
{
    for (unsigned half = 0; half < 2u; ++half) {
        uint64_t c = half == 0u ? t : t + high;
        const bool to = half == 0u;
        const unsigned pairs = rnd(7u);
        for (unsigned i = 0; i < pairs; ++i) {
            pm_edge(c, to);
            c += 7u + rnd(39u);
            pm_edge(c, !to);
            c += 1u + rnd(45u);
        }
        pm_edge(c, to);
    }
}

TEST_CASE(chatter_on_both_edges_gives_one_word_a_pulse)
{
    pm_reset(HOLD, false, 0u);
    for (unsigned i = 0; i < 500u; ++i) {
        chattering_pulse(US(50) * (i + 1u), US(20));
    }
    pm_run(US(50) * 502u);
    CHECK_EQ(pm.pushed, 500u);
    for (unsigned i = 1; i < 500u; ++i) {
        /* 50us are 1,875 ticks; the first rise of the chatter counts. */
        CHECK_NEAR(tick(pm.ring[i]) - tick(pm.ring[i - 1u]), 1875, 2);
    }
}

TEST_CASE(a_spike_in_a_long_low_counts)
{
    pm_reset(HOLD, true, 0u);
    pm_edge(US(10), false);
    pm_edge(US(30), true);           /* 100ns */
    pm_edge(US(30) + 15u, false);
    pm_edge(US(50), true);
    pm_run(US(60));
    CHECK_EQ(pm.pushed, 2u);
}

TEST_CASE(the_start_level_is_no_pulse)
{
    pm_reset(HOLD, true, 0u);
    pm_run(US(100));
    CHECK_EQ(pm.pushed, 0u);
    pm_reset(HOLD, false, 0u);
    pm_run(US(100));
    CHECK_EQ(pm.pushed, 0u);
    pm_edge(US(101), true);
    pm_run(US(110));
    CHECK_EQ(pm.pushed, 1u);
}

/* One pass of the reader, as the firmware makes it. */
static pulse_in_reading_t pass(pulse_in_t *p, uint32_t per_turn)
{
    pulse_in_reading_t r;
    const bool dropped = pm.dropped;
    pm.dropped = false;
    CHECK(pulse_in_step(p, pm.ring, pm.pushed,
                        pulse_in_ticks(pm.cyc / 150u), dropped, per_turn, &r));
    return r;
}

TEST_CASE(a_dma_that_stands_still_loses_words_and_the_reader_says_so)
{
    pulse_in_t p;
    pulse_in_init(&p);
    pm_reset(HOLD, false, 0u);
    pm.dma_lat = 0u;
    for (unsigned i = 0; i < 1000u; ++i) {
        pm_edge(US(100) * (i + 1u), true);
        pm_edge(US(100) * (i + 1u) + US(50), false);
    }
    pm_run(US(850));
    CHECK_EQ(pm.n_fifo, 8u);
    CHECK(!pm.dropped);
    pm_run(US(950));
    CHECK_EQ(pm.n_fifo, 8u);
    CHECK(pm.dropped);
    pm.dma_lat = 12u;
    for (unsigned i = 0; i < 8u; ++i) {
        pm.ready[i] = 0u;
    }
    pm_run(US(1020));
    pulse_in_reading_t r = pass(&p, 7u);
    CHECK(r.overrun);
    CHECK_EQ(r.state, PULSE_IN_WAIT);
    pm_run(US(50000));
    r = pass(&p, 7u);
    CHECK(!r.overrun);
    CHECK_EQ(r.state, PULSE_IN_RUNS);
    CHECK_NEAR(r.chz, 1000000, 20);
}

/* Pulses at @p hz for @p ms, jitter up to @p jit_us either way, the low
 * @p low_pct of a period, through the ring; every value within @p tol of
 * the rate. */
static void through(double hz, unsigned ms, uint32_t per_turn, unsigned jit_us,
                    unsigned low_pct, double tol)
{
    pulse_in_t p;
    pulse_in_init(&p);
    pm_reset(HOLD, true, 0u);
    const double per = (double)CPU_HZ / hz;
    const uint64_t end = US(ms * 1000ull);
    for (unsigned i = 1; (double)i * per < (double)end; ++i) {
        const double j = jit_us == 0u ? 0.0
                         : (double)rnd(300u * jit_us) - 150.0 * jit_us;
        const double rise = (double)i * per + j;
        pm_edge((uint64_t)(rise - per * low_pct / 100.0), false);
        pm_edge((uint64_t)rise, true);
    }
    unsigned values = 0;
    for (uint64_t t = US(20000); t <= end; t += US(20000)) {
        pm_run(t);
        const pulse_in_reading_t r = pass(&p, per_turn);
        CHECK(!r.overrun);
        if (r.state == PULSE_IN_RUNS) {
            ++values;
            CHECK_NEAR(r.chz / 100.0, hz, hz * tol + 0.01);
            CHECK_NEAR(r.rpm, hz * 60.0 / per_turn,
                       hz * 60.0 / per_turn * tol + 0.51);
        } else {
            CHECK(t <= US(520000));
        }
    }
    CHECK(values > 0u);
    CHECK_EQ(pm.bad_dec, 0u);
}

TEST_CASE(four_hertz_to_twenty_kilohertz_come_out_right)
{
    CHECK_EQ(pm_len, 10u);
    through(4.0, 1000u, 1u, 0u, 50u, 0.0001);
    through(4.0, 1000u, 14u, 0u, 50u, 0.0001);
    through(60.0, 600u, 1u, 0u, 50u, 0.0001);
    through(980.0, 200u, 7u, 0u, 50u, 0.0001);
    through(20000.0, 120u, 14u, 0u, 50u, 0.0001);
    through(20000.0, 120u, 84u, 0u, 50u, 0.0001);
    /* The low 12% of the period: 6us at 20kHz, over the hold-off. */
    through(20000.0, 60u, 1u, 0u, 12u, 0.0001);
    /* The 42us of a 24kHz PWM (pulse-width modulation) either way: 84us in
     * 20ms at the worst. */
    through(1000.0, 400u, 7u, 42u, 50u, 0.0043);
    /* 5us either way at 20kHz. */
    through(20000.0, 100u, 14u, 5u, 50u, 0.0006);
}

int main(void)
{
    RUN(the_program_is_the_10_words_pioasm_gives);
    RUN(x_keeps_time_whatever_the_line_does);
    RUN(a_stamp_is_the_rise_to_one_tick);
    RUN(the_hold_off_is_exact_to_one_step_of_the_grid);
    RUN(a_high_pulse_of_7_cycles_is_always_seen);
    RUN(chatter_on_both_edges_gives_one_word_a_pulse);
    RUN(a_spike_in_a_long_low_counts);
    RUN(the_start_level_is_no_pulse);
    RUN(a_dma_that_stands_still_loses_words_and_the_reader_says_so);
    RUN(four_hertz_to_twenty_kilohertz_come_out_right);
    return test_summary("pulse_pio");
}
