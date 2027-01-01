/**
 * @file
 * @brief The telemetry line's PIO program (protocols/btline/rp2350/btline.pio)
 *        in a model of the state machine: the bits of a poll, the moment the
 *        pad is let go, and every format's characters from a sender that is
 *        3% fast, right and 3% slow.
 *
 * The words of the program are held to fixtures/btline_words.txt, which a
 * firmware build holds pioasm's output to.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "btl_pio_model.h"

/* The wire bits of a character: what a sender of the format puts out. */
static uint32_t wire_bits(const btl_form_t *f, uint16_t value)
{
    uint32_t words[BTL_TX_WORDS] = { 0u };

    CHECK(btl_stream(f, &value, 1u, words) != 0u);
    return words[1] >> 1;
}

TEST_CASE(the_program_has_the_words_of_the_fixture)
{
    FILE *f = fopen(BTLINE_WORDS, "r");
    unsigned v;
    unsigned n = 0u;

    CHECK(f != NULL);
    CHECK_EQ(bm_len, BTL_PROGRAM_WORDS);
    CHECK(bm_len <= 20u);       /* the room tools/pio_budget.py reserves */
    while (f != NULL && fscanf(f, "%x", &v) == 1) {
        CHECK(n < bm_len);
        CHECK_EQ(bm_prog[n], v);
        ++n;
    }
    CHECK_EQ(n, bm_len);
    if (f != NULL) {
        fclose(f);
    }
}

TEST_CASE(a_poll_goes_out_bit_by_bit_and_the_pad_is_let_go)
{
    for (unsigned id = 0u; id < (unsigned)BTL_FORMS; ++id) {
        const btl_form_t *f = btl_form(id);
        /* Long enough to cross a word of the stream. */
        static const uint16_t k[5] = { 0x7Eu, 0x53u, 0x00u, 0xFFu, 0xA5u };
        const unsigned len = btl_char_bits(f);

        bm_reset(f, bm_send_pc);
        bm.n_tx = btl_stream(f, k, 5u, bm.tx);
        bm_run(16u * (5u * len + 4u));

        CHECK_EQ(bm_pad_at(0u), -1);
        /* `out y` at 0, the pad driven at 1, the idle bit from 2 on. */
        CHECK_EQ(bm_pad_at(1u), 1);
        for (unsigned c = 0u; c < 5u; ++c) {
            const uint32_t want = wire_bits(f, k[c]);

            for (unsigned b = 0u; b < len; ++b) {
                const uint64_t t = 2u + 16u * (1u + c * len + b);

                CHECK_EQ(bm_pad_at(t), (int)((want >> b) & 1u));
                CHECK_EQ(bm_pad_at(t + 15u), (int)((want >> b) & 1u));
            }
        }
        CHECK_EQ(bm.release, 2u + 16u * (1u + 5u * len));
        CHECK_EQ(bm_pad_at(bm.release), -1);
        CHECK_EQ(bm.n_rx, 0u);      /* its own bits are no answer */
    }
}

TEST_CASE(every_format_is_read_from_a_sender_three_percent_off)
{
    static const double k_len[] = { 16.0 * 0.97, 16.0, 16.0 * 1.03 };

    for (unsigned id = 0u; id < (unsigned)BTL_FORMS; ++id) {
        const btl_form_t *f = btl_form(id);
        const unsigned top = (1u << f->data) - 1u;
        const uint16_t k[6] = { 0u, (uint16_t)top, 0x55u, 0xAAu, 0x01u, 0x80u };

        for (unsigned s = 0u; s < 3u; ++s) {
            for (unsigned phase = 0u; phase < 8u; ++phase) {
                double t = 100.0 + phase / 8.0;

                bm_reset(f, bm_listen_pc);
                for (unsigned c = 0u; c < 6u; ++c) {        /* no pauses */
                    t = bm_send(t, wire_bits(f, k[c]), btl_char_bits(f),
                                k_len[s]);
                }
                bm_run((uint64_t)t + 400u);
                CHECK_EQ(bm.n_rx, 6u);
                for (unsigned c = 0u; c < bm.n_rx && c < 6u; ++c) {
                    const btl_char_t got = btl_decode(f, bm.rx[c]);

                    CHECK_EQ(got.value, k[c]);
                    CHECK(!got.parity && !got.framing);
                }
            }
        }
    }
}

TEST_CASE(an_answer_right_behind_the_release_is_read)
{
    const btl_form_t *f = btl_form(BTL_57600_8N1_INV);
    const uint16_t poll[2] = { 0x7Eu, 0x53u };
    const uint64_t release = 2u + 16u * 21u;

    /* The first start bit from 2 cycles behind the release on. */
    for (unsigned gap = 2u; gap < 20u; ++gap) {
        bm_reset(f, bm_send_pc);
        bm.n_tx = btl_stream(f, poll, 2u, bm.tx);
        (void)bm_send(bm_send((double)(release + gap), wire_bits(f, 0x10u),
                              10u, 16.0),
                      wire_bits(f, 0xBCu), 10u, 16.0);
        bm_run(release + 1000u);
        CHECK_EQ(bm.release, release);
        CHECK_EQ(bm.n_rx, 2u);
        CHECK_EQ(btl_decode(f, bm.rx[0]).value, 0x10u);
        CHECK_EQ(btl_decode(f, bm.rx[1]).value, 0xBCu);
    }
}

TEST_CASE(a_spike_shorter_than_half_a_bit_is_no_character)
{
    const btl_form_t *f = btl_form(BTL_19200_8N1);

    for (unsigned w = 1u; w <= 6u; ++w) {
        bm_reset(f, bm_listen_pc);
        bm_edge(50.0, false);
        bm_edge(50.0 + w, true);
        (void)bm_send(300.0, wire_bits(f, 0x42u), 10u, 16.0);
        bm_run(800u);
        CHECK_EQ(bm.n_rx, 1u);
        CHECK_EQ(btl_decode(f, bm.rx[0]).value, 0x42u);
    }
}

TEST_CASE(a_line_held_low_is_one_character_with_a_low_stop_bit)
{
    const btl_form_t *f = btl_form(BTL_100000_8E2_INV);

    bm_reset(f, bm_listen_pc);
    bm_edge(50.0, false);
    bm_edge(5000.0, true);
    (void)bm_send(5100.0, wire_bits(f, 0x42u), 12u, 16.0);
    bm_run(5600u);
    CHECK_EQ(bm.n_rx, 2u);
    CHECK(btl_decode(f, bm.rx[0]).framing);
    CHECK_EQ(btl_decode(f, bm.rx[1]).value, 0x42u);
    CHECK(!btl_decode(f, bm.rx[1]).framing);
}

TEST_CASE(a_line_that_rests_at_the_busy_level_gives_nothing)
{
    bm_reset(btl_form(BTL_57600_8N1_INV), bm_listen_pc);
    bm.outside = false;
    bm_run(20000u);
    CHECK_EQ(bm.n_rx, 0u);
}

TEST_CASE(a_full_fifo_stalls_and_says_so)
{
    const btl_form_t *f = btl_form(BTL_57600_8N1_INV);
    double t = 100.0;

    bm_reset(f, bm_listen_pc);
    bm.dma_dead = true;
    for (unsigned c = 0u; c < 4u; ++c) {
        t = bm_send(t, wire_bits(f, 0x11u), 10u, 16.0);
    }
    bm_run((uint64_t)t + 100u);
    CHECK(!bm.stalled);
    (void)bm_send(t + 200.0, wire_bits(f, 0x11u), 10u, 16.0);
    bm_run((uint64_t)t + 600u);
    CHECK(bm.stalled);
}

int main(void)
{
    if (!bm_assemble(BTLINE_PIO)) {
        printf("FAIL  %s does not assemble\n", BTLINE_PIO);
        return 1;
    }
    RUN(the_program_has_the_words_of_the_fixture);
    RUN(a_poll_goes_out_bit_by_bit_and_the_pad_is_let_go);
    RUN(every_format_is_read_from_a_sender_three_percent_off);
    RUN(an_answer_right_behind_the_release_is_read);
    RUN(a_spike_shorter_than_half_a_bit_is_no_character);
    RUN(a_line_held_low_is_one_character_with_a_low_stop_bit);
    RUN(a_line_that_rests_at_the_busy_level_gives_nothing);
    RUN(a_full_fifo_stalls_and_says_so);
    return test_summary("btl_pio");
}
