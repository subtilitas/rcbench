/**
 * @file
 * @brief The PIO (programmable input/output) program of S.BUS out
 *         (protocols/sbus/rp2350/sbus_tx.pio) run on the host, and the pad it
 *         produces read back as a UART.
 *
 * The program is one instruction, `out pins, 1 [1]`, with autopull at 12
 * bits and the shift to the right.  The instruction's word is held to
 * fixtures/sbus_tx_words.txt, which the firmware build holds pioasm's output
 * to, and the settings the model relies on (12-bit threshold, right shift,
 * transmit FIFO joined, two cycles a bit) are read out of the program's own
 * text, so a change to the file fails here.
 *
 * The model steps one state machine cycle at a time: the instruction takes a
 * cycle and one delay cycle; autopull refills the output shift register from
 * an 8-word FIFO when 12 bits have gone, at no cost in cycles; with no word
 * the instruction stalls and the pad keeps its level.  A DMA channel offers
 * the words as the FIFO has room.  A cycle is the divider times 1/150MHz.
 *
 * Under test:
 *  - all 256 byte values in frames, back to back and 14000us apart, decoded
 *    from the pad by a UART written here from the line's definition
 *    (inverted 100000 baud 8E2): the bytes come back, no parity error, the
 *    stop bits high and every character 120us after the one before;
 *  - a frame takes 3000us from its first start bit to the end of its last
 *    stop bit, and the pad is low (idle) before, between and after frames;
 *  - the pad never shows a start bit that no word sent: it stays low from
 *    the reset of the model to the first word;
 *  - the clock 3% fast and 3% slow still decodes; 8% off does not (the limit
 *    the README states);
 *  - the words stop before the last: the pad stays at the idle level after a
 *    character that was started, so a frame that is not finished is a
 *    string of whole characters and a gap.
 *
 * Not tested here, because the host has no PIO: that the chip's autopull
 * costs no cycle, the fractional divider, the output enable and the DMA
 * handshake behave as this model says.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "sbus.h"

#define SYS_HZ 150000000.0
/* The clock divider the program's init computes: system clock over baud
 * times two cycles a bit. */
#define DIV (SYS_HZ / ((double)SBUS_BAUD * 2.0))

#define MAX_PAD 400000u

/* The program text and its instruction word. */
static char g_src[8192];
static unsigned g_word;

static void load(void)
{
    FILE *f = fopen(SBUS_TX_PIO, "rb");
    CHECK(f != NULL);
    if (f == NULL) {
        return;
    }
    const size_t n = fread(g_src, 1u, sizeof(g_src) - 1u, f);
    g_src[n] = '\0';
    (void)fclose(f);
    f = fopen(SBUS_TX_WORDS, "rb");
    CHECK(f != NULL);
    if (f == NULL) {
        return;
    }
    unsigned w = 0u, count = 0u, v;
    while (fscanf(f, "%x", &v) == 1) {
        w = v;
        ++count;
    }
    (void)fclose(f);
    CHECK_EQ(count, 1u);
    g_word = w;
}

/* The pad as the model leaves it: one level per state machine cycle. */
static unsigned char g_pad[MAX_PAD];
static unsigned g_pad_n;

/* One run: the @p n words offered by the DMA (a word at a time, when the FIFO
 * has room) from cycle @p start; the model runs until cycle @p cycles. */
static void run(const uint32_t *words, unsigned n, unsigned start,
                unsigned cycles)
{
    uint32_t fifo[8];
    unsigned fifo_n = 0u, next = 0u, count = 12u, delay = 0u;
    uint32_t osr = 0u;
    unsigned char pad = 0u;

    CHECK(cycles <= MAX_PAD);
    for (unsigned c = 0; c < cycles; ++c) {
        if (c >= start && next < n && fifo_n < 8u) {
            fifo[fifo_n++] = words[next++];
        }
        if (delay > 0u) {
            --delay;
        } else {
            if (count >= 12u) {                  /* autopull */
                if (fifo_n > 0u) {
                    osr = fifo[0];
                    for (unsigned i = 1; i < fifo_n; ++i) {
                        fifo[i - 1u] = fifo[i];
                    }
                    --fifo_n;
                    count = 0u;
                }
            }
            if (count < 12u) {                   /* out pins, 1 [1] */
                pad = (unsigned char)(osr & 1u);
                osr >>= 1;
                ++count;
                delay = 1u;
            }
        }
        g_pad[c] = pad;
    }
    g_pad_n = cycles;
}

/* The pad at time @p t_us (the model's cycle 5us at the nominal divider,
 * scaled by @p scale: the cycle is DIV * scale system clocks). */
static unsigned char pad_at(double t_us, double scale)
{
    const double cyc_us = DIV * scale / (SYS_HZ / 1e6);
    const long c = (long)(t_us / cyc_us);
    if (c < 0 || (unsigned long)c >= g_pad_n) {
        return 0u;
    }
    return g_pad[c];
}

/* A UART written from the line's definition: inverted, 100000 baud, start,
 * 8 data bits, even parity, two stop bits.  Decodes every character it finds
 * in the pad up to @p end_us, sampling mid-bit from the start edge; stores
 * the start time of each.  Returns the characters decoded, or -1 on a
 * framing or parity error. */
static int uart(double scale, double end_us, uint8_t *out, double *at,
                unsigned max)
{
    unsigned n = 0u;
    double t = 0.0;
    while (t < end_us) {
        if (pad_at(t, scale) == 0u) {         /* idle: low */
            t += 1.0;
            continue;
        }
        const double start = t;               /* a start bit: pad high */
        if (pad_at(start + 5.0, scale) == 0u) {
            return -1;
        }
        unsigned v = 0u, ones = 0u;
        for (unsigned b = 0; b < 8u; ++b) {
            /* the pad is the complement of the UART's level */
            const unsigned bit = pad_at(start + 10.0 * (1.5 + b), scale) == 0u;
            v |= bit << b;
            ones += bit;
        }
        const unsigned parity = pad_at(start + 10.0 * 9.5, scale) == 0u;
        if ((ones + parity) % 2u != 0u) {
            return -1;                         /* even parity */
        }
        if (pad_at(start + 10.0 * 10.5, scale) != 0u
            || pad_at(start + 10.0 * 11.5 - 1.0, scale) != 0u) {
            return -1;                         /* two stop bits */
        }
        if (n < max) {
            out[n] = (uint8_t)v;
            at[n] = start;
        }
        ++n;
        t = start + 10.0 * 11.0 + 5.0;         /* into the second stop bit */
    }
    return (int)n;
}

TEST_CASE(the_program_is_one_out_instruction_with_the_settings_the_model_runs)
{
    load();
    /* out pins, 1 [1]: OUT, delay 1, destination pins, 1 bit. */
    CHECK_EQ(g_word, 0x6101u);
    CHECK(strstr(g_src, "out pins, 1 [1]") != NULL);
    CHECK(strstr(g_src, "sm_config_set_out_shift(&c, true, true, 12)") != NULL);
    CHECK(strstr(g_src, "sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX)") != NULL);
    CHECK(strstr(g_src, "SBUS_TX_CYCLES_PER_BIT 2.0f") != NULL);
    CHECK(strstr(g_src, "(baud * SBUS_TX_CYCLES_PER_BIT)") != NULL);
    /* 150MHz over 200kHz: 750, an integer, so no fractional divider error. */
    CHECK_FEQ(DIV, 750.0);
}

static void send_frame_words(uint32_t *w, const uint8_t *bytes)
{
    CHECK(sbus_frame_words(bytes, w));
}

TEST_CASE(every_byte_value_comes_back_from_the_pad)
{
    load();
    uint8_t bytes[256];
    for (unsigned i = 0; i < 256u; ++i) {
        bytes[i] = (uint8_t)i;
    }
    /* 256 bytes as 10 frames of 25 and one of 6, offered back to back. */
    uint32_t words[256];
    for (unsigned i = 0; i < 256u; ++i) {
        words[i] = sbus_char_word(bytes[i]);
    }
    run(words, 256u, 3u, 256u * 24u + 200u);
    uint8_t got[300];
    double at[300];
    const int n = uart(1.0, (double)g_pad_n * 5.0, got, at, 300u);
    CHECK_EQ(n, 256);
    for (int i = 0; i < n && i < 256; ++i) {
        if (got[i] != bytes[i]) {
            T_FAIL("character %d: got 0x%02X, want 0x%02X", i, got[i],
                   bytes[i]);
            return;
        }
        if (i > 0) {
            /* 120us from one start bit to the next, no gap. */
            CHECK_NEAR(at[i] - at[i - 1], 120.0, 1.0);
        }
    }
}

TEST_CASE(a_frame_takes_3000us_and_the_pad_is_low_before_between_and_after)
{
    load();
    uint8_t bytes[SBUS_FRAME_BYTES];
    uint32_t w[SBUS_FRAME_BYTES];
    for (unsigned i = 0; i < SBUS_FRAME_BYTES; ++i) {
        bytes[i] = (uint8_t)(0xA5u ^ (i * 11u));
    }
    send_frame_words(w, bytes);
    /* One frame offered at 1000us (200 cycles) and the model run to 10ms. */
    run(w, SBUS_FRAME_BYTES, 200u, 2000u);
    for (unsigned c = 0; c < 200u; ++c) {
        CHECK_EQ(g_pad[c], 0u);               /* idle low before the frame */
    }
    uint8_t got[SBUS_FRAME_BYTES];
    double at[SBUS_FRAME_BYTES];
    CHECK_EQ(uart(1.0, 10000.0, got, at, SBUS_FRAME_BYTES), 25);
    CHECK(memcmp(got, bytes, sizeof(got)) == 0);
    /* First start bit at 1000us (the cycle after the offer), last stop bit
     * ends 3000us later. */
    CHECK_NEAR(at[0], 1000.0, 10.0);
    CHECK_NEAR(at[24] + 120.0 - at[0], 3000.0, 1.0);
    /* From the end of the last stop bit on: low. */
    const unsigned end = (unsigned)((at[24] + 120.0) / 5.0) + 1u;
    for (unsigned c = end; c < 2000u; ++c) {
        CHECK_EQ(g_pad[c], 0u);
    }
}

TEST_CASE(the_pad_stays_low_until_the_first_word_whatever_the_wait)
{
    load();
    const uint32_t w[1] = { sbus_char_word(0x55u) };
    run(w, 1u, 100000u, 100500u);
    for (unsigned c = 0; c < 100000u; ++c) {
        if (g_pad[c] != 0u) {
            T_FAIL("pad high at cycle %u before the first word", c);
            return;
        }
    }
}

TEST_CASE(a_clock_three_percent_off_either_way_still_decodes_and_eight_does_not)
{
    load();
    uint8_t bytes[SBUS_FRAME_BYTES];
    uint32_t w[SBUS_FRAME_BYTES];
    for (unsigned i = 0; i < SBUS_FRAME_BYTES; ++i) {
        bytes[i] = (uint8_t)(0x0Fu + i * 9u);
    }
    send_frame_words(w, bytes);
    run(w, SBUS_FRAME_BYTES, 4u, 800u);

    /* The receiver's own bit time is the nominal 10us; the sender's cycle
     * is scaled, which here means the pad is read at the scale. */
    static const struct { double scale; int want_ok; } k[] = {
        { 1.00, 1 }, { 0.97, 1 }, { 1.03, 1 }, { 0.92, 0 }, { 1.08, 0 },
    };
    for (unsigned i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        uint8_t got[SBUS_FRAME_BYTES + 8];
        double at[SBUS_FRAME_BYTES + 8];
        const int n = uart(k[i].scale, 3400.0, got, at,
                           SBUS_FRAME_BYTES + 8);
        const int ok = (n == (int)SBUS_FRAME_BYTES)
                       && memcmp(got, bytes, sizeof(bytes)) == 0;
        if (ok != k[i].want_ok) {
            T_FAIL("scale %.2f: decoded=%d, want %d", k[i].scale, ok,
                   k[i].want_ok);
        }
    }
}

TEST_CASE(a_frame_cut_after_a_character_leaves_whole_characters_and_a_low_pad)
{
    load();
    uint8_t bytes[SBUS_FRAME_BYTES];
    uint32_t w[SBUS_FRAME_BYTES];
    for (unsigned i = 0; i < SBUS_FRAME_BYTES; ++i) {
        bytes[i] = (uint8_t)(0x30u + i);
    }
    send_frame_words(w, bytes);
    /* Only 7 of the 25 words reach the state machine. */
    run(w, 7u, 4u, 1200u);
    uint8_t got[SBUS_FRAME_BYTES];
    double at[SBUS_FRAME_BYTES];
    CHECK_EQ(uart(1.0, 6000.0, got, at, SBUS_FRAME_BYTES), 7);
    CHECK(memcmp(got, bytes, 7u) == 0);
    /* 7 characters end 840us after the first start; low after that. */
    const unsigned end = (unsigned)((at[6] + 120.0) / 5.0) + 1u;
    for (unsigned c = end; c < g_pad_n; ++c) {
        CHECK_EQ(g_pad[c], 0u);
    }
}

TEST_CASE(frames_14000us_apart_each_decode_with_the_idle_pad_between)
{
    load();
    uint8_t a[SBUS_FRAME_BYTES], b[SBUS_FRAME_BYTES];
    uint32_t w[2u * SBUS_FRAME_BYTES];
    for (unsigned i = 0; i < SBUS_FRAME_BYTES; ++i) {
        a[i] = (uint8_t)i;
        b[i] = (uint8_t)(255u - i);
    }
    /* The two frames are offered in two runs: the second 14000us after the
     * first, by running the model once over a joined timeline. */
    send_frame_words(w, a);
    send_frame_words(&w[SBUS_FRAME_BYTES], b);
    /* One run offers words continuously, so build the gap by running the
     * model twice and joining the pads. */
    static unsigned char first[MAX_PAD];
    run(w, SBUS_FRAME_BYTES, 0u, 14000u / 5u);
    memcpy(first, g_pad, g_pad_n);
    const unsigned n1 = g_pad_n;
    run(&w[SBUS_FRAME_BYTES], SBUS_FRAME_BYTES, 0u, 14000u / 5u);
    memcpy(&first[n1], g_pad, g_pad_n);
    memcpy(g_pad, first, n1 + g_pad_n);
    g_pad_n += n1;
    uint8_t got[2u * SBUS_FRAME_BYTES];
    double at[2u * SBUS_FRAME_BYTES];
    CHECK_EQ(uart(1.0, 28000.0, got, at, 2u * SBUS_FRAME_BYTES), 50);
    CHECK(memcmp(got, a, sizeof(a)) == 0);
    CHECK(memcmp(&got[SBUS_FRAME_BYTES], b, sizeof(b)) == 0);
    CHECK_NEAR(at[SBUS_FRAME_BYTES] - at[0], 14000.0, 10.0);
}

int main(void)
{
    RUN(the_program_is_one_out_instruction_with_the_settings_the_model_runs);
    RUN(every_byte_value_comes_back_from_the_pad);
    RUN(a_frame_takes_3000us_and_the_pad_is_low_before_between_and_after);
    RUN(the_pad_stays_low_until_the_first_word_whatever_the_wait);
    RUN(a_clock_three_percent_off_either_way_still_decodes_and_eight_does_not);
    RUN(a_frame_cut_after_a_character_leaves_whole_characters_and_a_low_pad);
    RUN(frames_14000us_apart_each_decode_with_the_idle_pad_between);
    return test_summary("sbus_pio");
}
