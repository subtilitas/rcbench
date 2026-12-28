/**
 * @file
 * @brief The PIO (programmable input/output) program of the PPM (pulse-position
 *         modulation) bus, run on the host (rxu_ppm in
 *         protocols/rxuart/rp2350/rxu_line.pio), and the readers that turn the
 *         words it pushes into slot widths: protocols/rxuart/rxu_edge.c and
 *         protocols/ppmin.
 *
 * The program is assembled from its source by the small assembler of
 * rxu_pio_model.h and run by its model of the state machine at divider 1
 * (150MHz): MOV from the pins, X, Y and the ISR; JMP on X != Y; PUSH NOBLOCK
 * into a 4-word receive FIFO, which drops a word it cannot take; the wrap.
 * A channel drains the FIFO and the test stamps each word with the 1us timer
 * at the cycle it was pushed.  The pin is read 2 system clock cycles after it
 * moves.  The assembled words are held to fixtures/rxu_ppm_words.txt, which
 * the firmware build holds pioasm's output to.
 *
 * Under test:
 *  - the words are the fixture's, 5, the loop wraps at the public label;
 *  - an idle line, high or low, pushes one word, the level at the start, and
 *    nothing after it;
 *  - a pulse of 20ns and one of 100ns are two words at every phase of the
 *    edge against the cycle, a gap too; the channel has each word 6 to 8 cycles after
 *    the edge (40ns to 53ns);
 *  - every word's bit 0 is the level after the edge, and the words alternate;
 *  - frames of 4, 8, 12 and 16 channels at 18ms, 22.5ms and 40ms, marks of
 *    100us, 300us and 500us, positive and negative, through the edge reader
 *    and the decoder: the slots within 1us of the ones sent, the mark, the
 *    polarity and the count;
 *  - a full receive FIFO drops the words after the 4th and the program goes
 *    on; a word missing from the ring is a resync of the decoder and the
 *    frames after it are shown again.
 *
 * Not tested here, because the host has no PIO: that the chip's input
 * synchroniser, MOV from the pins with an IN count of 1, PUSH NOBLOCK and the
 * DMA (direct memory access) handshakes behave as this model says, and the
 * latency of the DMA's write of the timer.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "ppmin.h"
#include "rxu_cfg.h"
#include "rxu_edge.h"
#include "rxu_ring.h"

#include "rxu_pio_model.h"

#define SYS_HZ 150000000u
#define CYC_NS (1e9 / (double)SYS_HZ)

static model_t m;
static rxu_ring_t ring;
static rxu_edge_t edge;
static uint32_t words[RXU_RING_ENTRIES];
static uint32_t stamps[RXU_RING_ENTRIES];

/* The model at 150MHz at divider 1; the channel takes every word. */
static void setup(bool idle)
{
    CHECK(assemble(RXU_LINE_PIO, "rxu_ppm"));
    m.div256 = 256u;
    m.sys_hz = SYS_HZ;
    m.rx_room = MAX_RX;
    m.n_ext = 0;
    m.ext0 = idle;
}

static void ext_edge(double ns, bool level)
{
    CHECK(m.n_ext < MAX_EXT);
    if (m.n_ext < MAX_EXT) {
        m.ext[m.n_ext].ns = ns;
        m.ext[m.n_ext].level = level;
        m.n_ext++;
    }
}

static void run_to(double end_ns)
{
    model_run(&m, (uint64_t)(end_ns / CYC_NS) + 300u);
}

/* The ring as the channels would have left it from the model's words, the
 * word at index @p skip left out when it is below the count. */
static void fill_ring(unsigned skip)
{
    unsigned n = 0;

    memset(words, 0, sizeof(words));
    memset(stamps, 0, sizeof(stamps));
    for (unsigned i = 0; i < m.n_rx; ++i) {
        if (i == skip) {
            continue;
        }
        words[n] = m.rx[i];
        stamps[n] = (uint32_t)((double)m.rx_at[i] * CYC_NS / 1000.0);
        ++n;
    }
    rxu_ring_init(&ring, false, stamps);
    rxu_edge_init(&edge);
}

typedef struct {
    ppmin_frame_t f[16];
    unsigned n;
    ppmin_stats_t st;
} shown_t;

/* The words through the edge reader and the decoder. */
static void decode(unsigned skip, shown_t *out)
{
    static rxu_ev_t ev[2u * MAX_RX];
    unsigned entries = m.n_rx - (skip < m.n_rx ? 1u : 0u);
    const size_t got = (fill_ring(skip),
                        rxu_edge_take(&edge, &ring, words, stamps, entries, ev,
                                      2u * MAX_RX));
    ppmin_t d;

    CHECK_EQ(got, 2u * entries);
    out->n = 0;
    ppmin_init(&d);
    for (size_t i = 0; i + 1u < got; i += 2u) {
        const uint16_t delta = (uint16_t)(ev[i].byte
                                          | ((ev[i + 1u].byte & 0x7Fu) << 8));
        const bool level = (ev[i + 1u].byte & RXU_EDGE_LEVEL_BIT) != 0u;

        if (ppmin_edge(&d, level, delta, &out->f[out->n < 15u ? out->n : 15u])
            && out->n < 15u) {
            ++out->n;
        }
    }
    ppmin_stats(&d, &out->st);
}

/* One frame from @p *t ns: @p n slots, then the sync slot, the mark of
 * @p mark_us at the start of each slot.  @p idle is the level between marks. */
static void gen_frame(double *t, bool idle, const uint16_t *slot, unsigned n,
                      uint32_t sync_us, uint32_t mark_us)
{
    for (unsigned i = 0; i <= n; ++i) {
        const uint32_t us = i < n ? slot[i] : sync_us;

        ext_edge(*t, !idle);
        ext_edge(*t + (double)mark_us * 1000.0, idle);
        *t += (double)us * 1000.0;
    }
}

/* ------------------------------------------------------------------ cases */

static bool word_is(const char *want_hex, unsigned i)
{
    char buf[8];

    snprintf(buf, sizeof(buf), "%04x", prog[i]);
    return strcmp(buf, want_hex) == 0;
}

TEST_CASE(the_words_are_the_ones_the_firmware_build_checks)
{
    FILE *f;
    char line[32];
    unsigned n = 0;

    setup(false);
    f = fopen(RXU_PPM_WORDS, "r");
    CHECK(f != NULL);
    if (f == NULL) {
        return;
    }
    while (fgets(line, sizeof(line), f) != NULL) {
        if (line[0] == '\n' || line[0] == '\r') {
            continue;
        }
        CHECK(n < prog_len);
        if (n < prog_len) {
            CHECK_EQ((unsigned)strtoul(line, NULL, 16), prog[n]);
        }
        ++n;
    }
    fclose(f);
    CHECK_EQ(n, prog_len);
    CHECK_EQ(prog_len, 5u);
    /* changed: mov isr, x / push noblock / mov y, x, then the loop. */
    CHECK(word_is("a0c1", 0));
    CHECK(word_is("8000", 1));
    CHECK(word_is("a041", 2));
    CHECK(word_is("a020", 3));          /* mov x, pins */
    CHECK(word_is("00a0", 4));          /* jmp x != y, changed */
    CHECK_EQ(wrap_target, 3u);
    CHECK_EQ(wrap_at, 4u);
    CHECK_EQ(entry_at, 3u);
    /* No instruction sets a pin or a pin direction, and none drives the pad:
     * MOV into PINS would be dest 0; the program has dest x, y and isr. */
    for (unsigned i = 0; i < prog_len; ++i) {
        CHECK((prog[i] >> 13) != 7u);   /* no SET */
        CHECK((prog[i] >> 13) != 6u);   /* no OUT */
        if ((prog[i] >> 13) == 5u) {
            CHECK(((prog[i] >> 5) & 7u) != 0u);   /* MOV not into PINS */
        }
    }
}

TEST_CASE(an_idle_line_pushes_one_word_the_level_at_the_start)
{
    for (unsigned high = 0; high < 2u; ++high) {
        setup(high != 0u);
        run_to(20e6);               /* 20ms: 3,000,000 cycles */
        CHECK_EQ(m.n_rx, 1u);
        CHECK_EQ(m.rx[0], high);
        /* The first sample is 3 words and a jump away. */
        CHECK(m.rx_at[0] <= 8u);
        CHECK_EQ(m.dropped, 0u);
    }
}

TEST_CASE(a_pulse_and_a_gap_of_20ns_and_of_100ns_are_two_words_at_every_phase)
{
    static const double width[] = { 20.0, 100.0 };

    for (unsigned w = 0; w < 2u; ++w) {
        for (unsigned ph = 0; ph < 64u; ++ph) {
            const double at = 1000.0 + (double)ph * CYC_NS / 16.0;

            setup(false);
            ext_edge(at, true);
            ext_edge(at + width[w], false);
            ext_edge(at + 5000.0, true);
            ext_edge(at + 5000.0 + width[w], false);
            run_to(at + 10000.0);
            CHECK_EQ(m.n_rx, 5u);       /* the start level and 4 edges */
            CHECK_EQ(m.rx[0], 0u);
            CHECK_EQ(m.rx[1], 1u);
            CHECK_EQ(m.rx[2], 0u);
            CHECK_EQ(m.rx[3], 1u);
            CHECK_EQ(m.rx[4], 0u);
        }
    }
}

TEST_CASE(a_word_comes_6_to_8_cycles_after_the_edge)
{
    uint64_t lo = ~0ull;
    uint64_t hi = 0;

    for (unsigned ph = 0; ph < 32u; ++ph) {
        const double at = 1000.0 + (double)ph * CYC_NS / 8.0;
        const double edge_cyc = at / CYC_NS;

        setup(false);
        ext_edge(at, true);
        run_to(at + 2000.0);
        CHECK_EQ(m.n_rx, 2u);
        {
            const uint64_t d = m.rx_at[1] - (uint64_t)edge_cyc;

            lo = d < lo ? d : lo;
            hi = d > hi ? d : hi;
        }
    }
    CHECK(lo >= 6u);
    CHECK(hi <= 8u);
}

TEST_CASE(a_full_fifo_drops_the_words_after_the_fourth_and_the_program_goes_on)
{
    setup(false);
    m.rx_room = 0u;                 /* no channel */
    for (unsigned i = 0; i < 7u; ++i) {
        ext_edge(1000.0 + 1000.0 * i, (i & 1u) == 0u);
    }
    run_to(10000.0);
    CHECK_EQ(m.n_rx, 0u);
    /* The start level and 7 edges are 8 words; 4 fit. */
    CHECK_EQ(m.dropped, 4u);
}

/* The widths of one run, checked: the frames shown carry the slots sent. */
static void check_frames(const shown_t *s, unsigned frames, const uint16_t *slot,
                         unsigned n, uint32_t sync_us, uint32_t mark_us,
                         bool negative)
{
    /* The first frame has no sync slot before it, the second locks the count,
     * the last has no rising edge after its sync slot. */
    CHECK_EQ(s->n, frames - 3u);
    for (unsigned k = 0; k < s->n; ++k) {
        const ppmin_frame_t *f = &s->f[k];
        uint32_t sum = sync_us;

        CHECK_EQ(f->n, n);
        CHECK_EQ(f->negative, negative);
        for (unsigned c = 0; c < n && c < f->n; ++c) {
            CHECK(abs((int)f->slot_us[c] - (int)slot[c]) <= 1);
            sum += slot[c];
        }
        CHECK(abs((int)f->mark_us - (int)mark_us) <= 1);
        /* A sync slot over 32767us plus the mark is cut by the interval's
         * 15 bits (the README of protocols/ppmin): the frame is a lower
         * bound. */
        CHECK(abs((int)f->frame_us - (int)sum) <= 2
              || (sync_us > PPMIN_DELTA_MAX - mark_us
                  && f->frame_us < sum));
    }
    CHECK_EQ(s->st.glitches, 0u);
    CHECK_EQ(s->st.missed_edges, 0u);
    CHECK_EQ(s->st.bad_slot, 0u);
    CHECK_EQ(s->st.bad_count, 0u);
}

/* A run of @p frames frames of @p n channels, slots from 700us to 700us +
 * @p spread, a frame length of @p frame_us. */
static void run_frames(unsigned n, uint32_t frame_us, uint32_t spread,
                       uint32_t mark_us, bool negative, unsigned frames)
{
    static shown_t s;
    uint16_t slot[16];
    uint32_t sum = 0;
    uint32_t sync;
    double t = 100000.0;

    for (unsigned i = 0; i < n; ++i) {
        slot[i] = (uint16_t)(PPMIN_SLOT_MIN_US
                             + (spread * i) / (n > 1u ? n - 1u : 1u));
        sum += slot[i];
    }
    CHECK(frame_us >= sum + PPMIN_SYNC_MIN_US);
    sync = frame_us - sum;
    setup(negative);
    for (unsigned k = 0; k < frames; ++k) {
        gen_frame(&t, negative, slot, n, sync, mark_us);
    }
    run_to(t);
    decode(m.n_rx + 1u, &s);
    check_frames(&s, frames, slot, n, sync, mark_us, negative);
}

TEST_CASE(frames_of_4_to_16_channels_at_each_length_mark_and_polarity)
{
    /* Widths from the shortest slot, 700us, to the longest, 2300us. */
    run_frames(8u, 22500u, 1600u, 300u, false, 6u);
    run_frames(8u, 22500u, 1600u, 300u, true, 6u);
    run_frames(4u, 18000u, 1600u, 100u, false, 6u);
    run_frames(4u, 40000u, 1600u, 500u, true, 5u);
    run_frames(12u, 40000u, 1600u, 300u, false, 5u);
    run_frames(12u, 40000u, 1600u, 100u, true, 5u);
    run_frames(16u, 40000u, 1600u, 500u, false, 5u);
    run_frames(16u, 40000u, 1600u, 300u, true, 5u);
    /* 16 channels at 18ms need short slots: 700us to 1200us. */
    run_frames(16u, 18000u, 500u, 300u, false, 6u);
    run_frames(16u, 18000u, 500u, 100u, true, 6u);
}

TEST_CASE(a_word_missing_from_the_ring_is_a_resync_and_the_frames_after_it_return)
{
    static shown_t s;
    uint16_t slot[8];
    double t = 100000.0;

    for (unsigned i = 0; i < 8u; ++i) {
        slot[i] = (uint16_t)(1000u + 100u * i);
    }
    setup(false);
    for (unsigned k = 0; k < 10u; ++k) {
        gen_frame(&t, false, slot, 8u, 12000u, 300u);
    }
    run_to(t);
    /* The 2nd frame's 5th edge: entry 1 (the start level) + 18 + 5. */
    decode(1u + 18u + 5u, &s);
    CHECK(s.st.missed_edges >= 1u);
    /* The frame with the missing edge is dropped; the others are shown. */
    CHECK(s.n >= 4u);
    CHECK(s.n <= 7u);
    for (unsigned k = 0; k < s.n; ++k) {
        CHECK_EQ(s.f[k].n, 8u);
        CHECK(abs((int)s.f[k].slot_us[7] - 1700) <= 1);
    }
}

int main(void)
{
    RUN(the_words_are_the_ones_the_firmware_build_checks);
    RUN(an_idle_line_pushes_one_word_the_level_at_the_start);
    RUN(a_pulse_and_a_gap_of_20ns_and_of_100ns_are_two_words_at_every_phase);
    RUN(a_word_comes_6_to_8_cycles_after_the_edge);
    RUN(a_full_fifo_drops_the_words_after_the_fourth_and_the_program_goes_on);
    RUN(frames_of_4_to_16_channels_at_each_length_mark_and_polarity);
    RUN(a_word_missing_from_the_ring_is_a_resync_and_the_frames_after_it_return);
    return test_summary("rxu_ppm_pio");
}
