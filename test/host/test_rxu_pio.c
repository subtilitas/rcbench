/**
 * @file
 * @brief The PIO (programmable input/output) programs of the receiver line, run
 *         on the host (protocols/rxuart/rp2350/rxu_line.pio), and the reader
 *         that turns the words they push into bytes
 *         (protocols/rxuart/rxu_ring.c).
 *
 * The programs are assembled from their source by a small assembler for the
 * instructions they use, and run by a model of the state machine that steps
 * one state machine cycle at a time: JMP always, on X-- and the pin; WAIT on
 * the pin; SET of X; IN from the pins, X and NULL, shifting right; PUSH
 * NOBLOCK into a 4-word receive FIFO, which drops a word it cannot take;
 * delays; the wrap.  A channel drains the FIFO.  A cycle lasts the divider's
 * system clock cycles, fraction included, and the pin is read 2 system clock
 * cycles after it moves.  The assembled words are held to
 * fixtures/rxu_rx8_words.txt and rxu_rx9_words.txt, which the firmware build
 * holds pioasm's output to: the model runs what the chip runs.
 *
 * Under test:
 *  - 8N1 and 8E2: every byte value, at every phase of the start bit against
 *    the state machine's cycle, the bits where the words put them;
 *  - a sender 3% fast and 3% slow, 64 bytes with no gap between them, for
 *    both formats, and the limit past which it fails (8%);
 *  - 100000 baud 8E2 as S.BUS sends it, a whole frame through the reader,
 *    the parity bit checked by the reader, a byte with the wrong parity
 *    flagged;
 *  - a low stop bit: one word with the stop bit clear, the next byte good;
 *  - a line held low (an open S.BUS pin the pad holds low): one word, not a
 *    stream, and the next byte after it is good;
 *  - an idle line: no word; a low pulse shorter than a bit reads as a byte
 *    (the limit the README states);
 *  - the receive FIFO full with no channel: the words after the 4th dropped.
 *
 * Not tested here, because the host has no PIO: that the chip's input
 * synchroniser, WAIT, PUSH NOBLOCK, JMP PIN, the fractional divider, the
 * GPIO input override that inverts S.BUS, the pad's pulls and the DMA
 * (direct memory access) handshakes behave as this model says.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "rxu_cfg.h"
#include "rxu_ring.h"
#include "sbus.h"

#include "rxu_pio_model.h"

#define SYS_HZ 150000000u

static model_t m;
static rxu_clock_t clk;
static rxu_ring_t ring;
static uint32_t words[RXU_RING_ENTRIES];
static uint32_t stamps[RXU_RING_ENTRIES];

/* One state machine cycle as ns. */
static double cyc_ns(void)
{
    return (double)clk.div256 / 256.0 * 1e9 / (double)clk.sys_hz;
}

/* The model at 150MHz at a bus's baud: no wire change, the channel takes
 * every word. */
static const rxu_cfg_t *setup(unsigned bus)
{
    const rxu_cfg_t *cfg = rxu_cfg_get(bus);

    CHECK(cfg != NULL);
    CHECK(rxu_clock(SYS_HZ, cfg->baud, &clk));
    m.div256 = clk.div256;
    m.sys_hz = clk.sys_hz;
    m.rx_room = MAX_RX;
    m.n_ext = 0;
    m.ext0 = true;              /* idle, as the state machine reads it */
    return cfg;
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

/* One character, its start bit at @p at ns, @p bit ns a bit.  @p stop is
 * the level of the first stop bit; @p bad_parity flips the parity bit of an
 * 8E2 character.  Returns when the character ends (after its last stop bit
 * of the format). */
static double ext_char(const rxu_cfg_t *cfg, double at, double bit,
                       uint8_t value, bool stop, bool bad_parity)
{
    unsigned ones = 0;
    double t = at;

    ext_edge(t, false);
    for (unsigned b = 0; b < 8u; ++b) {
        const bool v = ((value >> b) & 1u) != 0u;

        ones += v ? 1u : 0u;
        ext_edge(at + bit * (1 + b), v);
    }
    t = at + bit * 9;
    if (cfg->even) {
        ext_edge(t, ((ones & 1u) != 0u) != bad_parity);
        t += bit;
    }
    ext_edge(t, stop);
    t += bit * (cfg->even ? 2 : 1);
    ext_edge(t, true);
    return t;
}

/* The ring as the channel would have left it from the model's words, and
 * the bytes the reader takes from it. */
static size_t take_fmt(bool nine, rxu_ev_t *out, size_t max)
{
    for (unsigned i = 0; i < RXU_RING_ENTRIES; ++i) {
        words[i] = 0u;
        stamps[i] = 0u;
    }
    for (unsigned i = 0; i < m.n_rx; ++i) {
        words[i] = m.rx[i];
        stamps[i] = (uint32_t)((double)m.rx_at[i] * cyc_ns() / 1000.0);
    }
    rxu_ring_init(&ring, nine, stamps);
    return rxu_ring_take(&ring, words, stamps, m.n_rx, out, max);
}

static size_t take(rxu_ev_t *out, size_t max)
{
    return take_fmt(false, out, max);
}

static size_t take_nine(rxu_ev_t *out, size_t max)
{
    return take_fmt(true, out, max);
}

/* Run the model over @p chars characters of @p bit ns, the first start bit
 * at @p at, and return the cycles. */
static uint64_t cycles_for(double end_ns)
{
    return (uint64_t)(end_ns / cyc_ns()) + 300u;
}

static bool load_prog(const char *name)
{
    return assemble(RXU_LINE_PIO, name);
}

/* ------------------------------------------------------------------ cases */

static void words_equal_fixture(const char *name, const char *path)
{
    FILE *f;
    char line[32];
    unsigned n = 0;

    CHECK(load_prog(name));
    f = fopen(path, "r");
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
    CHECK_EQ(prog_len, 11u);
    CHECK(prog_len < 32u);
    CHECK_EQ(wrap_target, 0u);
    CHECK_EQ(wrap_at, prog_len - 1u);
    /* wait 0 pin 0 is the first instruction: the program rests on it. */
    CHECK_EQ(prog[0], 0x2020u);
    /* The delays that place the first sample and the loop's 16 cycles a bit. */
    CHECK_EQ((prog[1] >> 8) & 31u, 21u);
    CHECK_EQ((prog[3] >> 8) & 31u, 14u);
}

TEST_CASE(the_words_are_the_ones_the_firmware_build_checks)
{
    words_equal_fixture("rxu_rx8", RXU_RX8_WORDS);
    CHECK_EQ(prog[1] & 0x1Fu, 7u);          /* 8 data bits */
    words_equal_fixture("rxu_rx9", RXU_RX9_WORDS);
    CHECK_EQ(prog[1] & 0x1Fu, 8u);          /* 8 data bits and the parity */
}

TEST_CASE(a_byte_at_every_phase_and_every_value_8n1)
{
    const rxu_cfg_t *cfg = setup(RXU_BUS_IBUS);
    const double bit = 16.0 * cyc_ns();
    rxu_ev_t ev[4];

    CHECK(load_prog("rxu_rx8"));
    for (unsigned v = 0; v < 256u; ++v) {
        /* The start edge from 0 to 2 cycles off the grid in steps of 1/5. */
        const double at = 40.0 * cyc_ns() + (double)(v % 10u) * 0.2 * cyc_ns();

        m.n_ext = 0;
        ext_char(cfg, at, bit, (uint8_t)v, true, false);
        model_run(&m, cycles_for(at + 12.0 * bit));
        CHECK_EQ(m.n_rx, 1u);
        CHECK_EQ(m.dropped, 0u);
        CHECK_EQ(take(ev, 4u), 1u);
        CHECK_EQ(ev[0].byte, (uint8_t)v);
        CHECK_EQ(ev[0].flags, 0u);
        /* The data in bits 23 to 30, the stop bit in 31, nothing below. */
        CHECK_EQ(m.rx[0] & 0x007FFFFFu, 0u);
        CHECK_EQ(m.rx[0] >> 31, 1u);
        CHECK_EQ(m.rx[0] >> 23 & 0xFFu, v);
    }
}

TEST_CASE(a_byte_at_every_phase_and_every_value_8e2)
{
    const rxu_cfg_t *cfg = setup(RXU_BUS_SBUS);
    const double bit = 16.0 * cyc_ns();
    rxu_ev_t ev[4];

    CHECK(load_prog("rxu_rx9"));
    for (unsigned v = 0; v < 256u; ++v) {
        const double at = 40.0 * cyc_ns() + (double)(v % 10u) * 0.2 * cyc_ns();

        m.n_ext = 0;
        ext_char(cfg, at, bit, (uint8_t)v, true, false);
        model_run(&m, cycles_for(at + 13.0 * bit));
        CHECK_EQ(m.n_rx, 1u);
        CHECK_EQ(take_nine(ev, 4u), 1u);
        CHECK_EQ(ev[0].byte, (uint8_t)v);
        CHECK_EQ(ev[0].flags, 0u);
        CHECK_EQ(m.rx[0] & 0x003FFFFFu, 0u);
        CHECK_EQ(m.rx[0] >> 31, 1u);
        CHECK_EQ(m.rx[0] >> 22 & 0xFFu, v);
    }
}

/* 64 characters one after the other, the sender's bit time @p scale times
 * the nominal.  Returns how many came out right. */
static unsigned run_stream(unsigned bus, double scale, unsigned n,
                           unsigned gap_bits)
{
    const rxu_cfg_t *cfg = setup(bus);
    const double bit = 16.0 * cyc_ns() * scale;
    rxu_ev_t ev[80];
    double t = 40.0 * cyc_ns();
    unsigned good = 0;
    uint8_t sent[80];
    size_t got;

    CHECK(n <= 80u);
    CHECK(load_prog(cfg->even ? "rxu_rx9" : "rxu_rx8"));
    for (unsigned i = 0; i < n; ++i) {
        sent[i] = (uint8_t)(i * 37u + 11u);
        t = ext_char(cfg, t, bit, sent[i], true, false);
        t += bit * gap_bits;
    }
    model_run(&m, cycles_for(t));
    got = cfg->even ? take_nine(ev, 80u) : take(ev, 80u);
    for (size_t i = 0; i < got && i < n; ++i) {
        if (ev[i].byte == sent[i] && ev[i].flags == 0u) {
            ++good;
        }
    }
    return got == n ? good : 0u;
}

TEST_CASE(a_sender_3_percent_off_with_no_gap_8n1)
{
    CHECK_EQ(run_stream(RXU_BUS_IBUS, 1.0, 64u, 0u), 64u);
    CHECK_EQ(run_stream(RXU_BUS_IBUS, 1.03, 64u, 0u), 64u);
    CHECK_EQ(run_stream(RXU_BUS_IBUS, 0.97, 64u, 0u), 64u);
    CHECK_EQ(run_stream(RXU_BUS_CRSF, 1.03, 64u, 0u), 64u);
    CHECK_EQ(run_stream(RXU_BUS_CRSF, 0.97, 64u, 0u), 64u);
    CHECK_EQ(run_stream(RXU_BUS_EXBUS_FAST, 0.97, 64u, 0u), 64u);
}

TEST_CASE(an_expresslrs_sender_at_420000_baud_is_read_on_the_416666_line)
{
    /* The line is set to 416666 baud.  A sender at 420000 baud has bits
     * 416666 / 420000 = 0.9921 of the line's bit time: 0.79% short, inside
     * the 3% the reader holds. */
    const double fast = 416666.0 / 420000.0;

    CHECK_EQ(run_stream(RXU_BUS_CRSF, fast, 64u, 0u), 64u);
    CHECK_EQ(run_stream(RXU_BUS_CRSF, fast, 40u, 3u), 40u);
    CHECK_EQ(run_stream(RXU_BUS_CRSF, 1.0, 64u, 0u), 64u);
}

TEST_CASE(a_sender_3_percent_off_with_no_gap_8e2)
{
    CHECK_EQ(run_stream(RXU_BUS_SBUS, 1.0, 64u, 0u), 64u);
    CHECK_EQ(run_stream(RXU_BUS_SBUS, 1.03, 64u, 0u), 64u);
    CHECK_EQ(run_stream(RXU_BUS_SBUS, 0.97, 64u, 0u), 64u);
    /* 4% each way holds with the second stop bit's room. */
    CHECK_EQ(run_stream(RXU_BUS_SBUS, 1.04, 64u, 0u), 64u);
    CHECK_EQ(run_stream(RXU_BUS_SBUS, 0.96, 64u, 0u), 64u);
}

TEST_CASE(a_sender_8_percent_off_is_out_of_reach)
{
    CHECK(run_stream(RXU_BUS_IBUS, 1.08, 64u, 0u) < 64u);
    CHECK(run_stream(RXU_BUS_IBUS, 0.92, 64u, 0u) < 64u);
}

TEST_CASE(gaps_between_characters_do_not_matter)
{
    CHECK_EQ(run_stream(RXU_BUS_IBUS, 1.0, 40u, 1u), 40u);
    CHECK_EQ(run_stream(RXU_BUS_IBUS, 1.0, 40u, 7u), 40u);
    CHECK_EQ(run_stream(RXU_BUS_SBUS, 1.0, 40u, 3u), 40u);
}

TEST_CASE(an_sbus_frame_through_the_reader_with_its_parity_checked)
{
    const rxu_cfg_t *cfg = setup(RXU_BUS_SBUS);
    const double bit = 16.0 * cyc_ns();
    sbus_frame_t f;
    uint8_t buf[SBUS_FRAME_BYTES];
    rxu_ev_t ev[40];
    sbus_decoder_t dec;
    sbus_frame_t out;
    double t = 40.0 * cyc_ns();
    bool framed = false;
    size_t got;

    memset(&f, 0, sizeof(f));
    for (unsigned i = 0; i < SBUS_CHANNELS; ++i) {
        f.channel[i] = (uint16_t)(172u + i * 100u);
    }
    f.ch17 = true;
    CHECK(sbus_encode(&f, buf));
    CHECK(load_prog("rxu_rx9"));
    for (unsigned i = 0; i < SBUS_FRAME_BYTES; ++i) {
        t = ext_char(cfg, t, bit, buf[i], true, false);
    }
    model_run(&m, cycles_for(t));
    got = take_nine(ev, 40u);
    CHECK_EQ(got, (size_t)SBUS_FRAME_BYTES);
    sbus_decoder_reset(&dec);
    for (size_t i = 0; i < got; ++i) {
        CHECK_EQ(ev[i].byte, buf[i]);
        CHECK_EQ(ev[i].flags, 0u);
        framed = sbus_decode_byte(&dec, ev[i].byte, (uint32_t)i * 120u, &out)
                 || framed;
    }
    CHECK(framed);
    CHECK_EQ(out.channel[15], f.channel[15]);
    CHECK(out.ch17);
    CHECK_EQ(ring.parity, 0u);

    /* The same frame with the parity bit of byte 7 wrong. */
    m.n_ext = 0;
    t = 40.0 * cyc_ns();
    for (unsigned i = 0; i < SBUS_FRAME_BYTES; ++i) {
        t = ext_char(cfg, t, bit, buf[i], true, i == 7u);
    }
    model_run(&m, cycles_for(t));
    got = take_nine(ev, 40u);
    CHECK_EQ(got, (size_t)SBUS_FRAME_BYTES);
    for (size_t i = 0; i < got; ++i) {
        CHECK_EQ(ev[i].byte, buf[i]);
        CHECK_EQ(ev[i].flags, i == 7u ? RXU_EV_PARITY : 0u);
    }
    CHECK_EQ(ring.parity, 1u);
    CHECK_EQ(ring.framing, 0u);
}

TEST_CASE(a_low_stop_bit_is_one_word_with_the_stop_bit_clear_and_the_next_byte_is_good)
{
    const rxu_cfg_t *cfg = setup(RXU_BUS_IBUS);
    const double bit = 16.0 * cyc_ns();
    rxu_ev_t ev[4];
    double t = 40.0 * cyc_ns();

    CHECK(load_prog("rxu_rx8"));
    t = ext_char(cfg, t, bit, 0x5A, false, false);
    t = ext_char(cfg, t + bit, bit, 0xC3, true, false);
    model_run(&m, cycles_for(t));
    CHECK_EQ(m.n_rx, 2u);
    CHECK_EQ(m.rx[0] >> 31, 0u);
    CHECK_EQ(take(ev, 4u), 2u);
    CHECK_EQ(ev[0].byte, 0x5Au);
    CHECK_EQ(ev[0].flags, RXU_EV_FRAMING);
    CHECK_EQ(ev[1].byte, 0xC3u);
    CHECK_EQ(ev[1].flags, 0u);
    CHECK_EQ(ring.framing, 1u);
}

TEST_CASE(a_line_held_low_is_one_word_and_the_byte_after_it_is_good)
{
    const rxu_cfg_t *cfg = setup(RXU_BUS_SBUS);
    const double bit = 16.0 * cyc_ns();
    rxu_ev_t ev[8];
    const double low_at = 40.0 * cyc_ns();
    const double high_at = low_at + 200.0 * bit;
    double t;

    CHECK(load_prog("rxu_rx9"));
    /* An open S.BUS pad at about 2.2V, inverted: low for 200 bit times. */
    ext_edge(low_at, false);
    ext_edge(high_at, true);
    t = ext_char(cfg, high_at + 3.0 * bit, bit, 0x0F, true, false);
    model_run(&m, cycles_for(t));
    CHECK_EQ(m.n_rx, 2u);
    CHECK_EQ(take_nine(ev, 8u), 2u);
    CHECK_EQ(ev[0].byte, 0x00u);
    CHECK_EQ(ev[0].flags & RXU_EV_FRAMING, RXU_EV_FRAMING);
    CHECK_EQ(ev[1].byte, 0x0Fu);
    CHECK_EQ(ev[1].flags, 0u);
    /* The line low for the whole run: still one word. */
    m.n_ext = 0;
    ext_edge(low_at, false);
    model_run(&m, cycles_for(low_at + 5000.0 * bit));
    CHECK_EQ(m.n_rx, 1u);
}

TEST_CASE(an_idle_line_pushes_nothing_and_a_short_low_reads_as_a_byte)
{
    const rxu_cfg_t *cfg = setup(RXU_BUS_IBUS);
    const double bit = 16.0 * cyc_ns();
    rxu_ev_t ev[4];

    CHECK(load_prog("rxu_rx8"));
    model_run(&m, 100000u);
    CHECK_EQ(m.n_rx, 0u);
    /* A low pulse of a quarter bit, then idle: there is no filter in the
     * program, so it reads as 0xFF with its stop bit high.  The README lists
     * this. */
    ext_edge(40.0 * cyc_ns(), false);
    ext_edge(40.0 * cyc_ns() + 0.25 * bit, true);
    model_run(&m, cycles_for(40.0 * cyc_ns() + 12.0 * bit));
    CHECK_EQ(m.n_rx, 1u);
    CHECK_EQ(take(ev, 4u), 1u);
    CHECK_EQ(ev[0].byte, 0xFFu);
    CHECK_EQ(cfg->baud, 115200u);
}

TEST_CASE(a_full_fifo_drops_the_words_after_the_fourth_and_the_program_goes_on)
{
    const rxu_cfg_t *cfg = setup(RXU_BUS_IBUS);
    const double bit = 16.0 * cyc_ns();
    double t = 40.0 * cyc_ns();

    CHECK(load_prog("rxu_rx8"));
    m.rx_room = 0u;                 /* no channel */
    for (unsigned i = 0; i < 7u; ++i) {
        t = ext_char(cfg, t, bit, (uint8_t)(i + 1u), true, false);
    }
    model_run(&m, cycles_for(t));
    CHECK_EQ(m.n_rx, 0u);
    CHECK_EQ(m.dropped, 3u);
}

int main(void)
{
    RUN(the_words_are_the_ones_the_firmware_build_checks);
    RUN(a_byte_at_every_phase_and_every_value_8n1);
    RUN(a_byte_at_every_phase_and_every_value_8e2);
    RUN(an_expresslrs_sender_at_420000_baud_is_read_on_the_416666_line);
    RUN(a_sender_3_percent_off_with_no_gap_8n1);
    RUN(a_sender_3_percent_off_with_no_gap_8e2);
    RUN(a_sender_8_percent_off_is_out_of_reach);
    RUN(gaps_between_characters_do_not_matter);
    RUN(an_sbus_frame_through_the_reader_with_its_parity_checked);
    RUN(a_low_stop_bit_is_one_word_with_the_stop_bit_clear_and_the_next_byte_is_good);
    RUN(a_line_held_low_is_one_word_and_the_byte_after_it_is_good);
    RUN(an_idle_line_pushes_nothing_and_a_short_low_reads_as_a_byte);
    RUN(a_full_fifo_drops_the_words_after_the_fourth_and_the_program_goes_on);
    return test_summary("rxu_pio");
}
