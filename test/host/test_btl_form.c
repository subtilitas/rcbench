/**
 * @file
 * @brief The telemetry line's formats, divider and words
 *        (protocols/btline/btl_form.c).
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "btl_form.h"

TEST_CASE(the_formats_and_their_lengths)
{
    static const unsigned k_bits[BTL_FORMS] = { 10u, 10u, 10u, 13u, 12u };

    for (unsigned f = 0u; f < (unsigned)BTL_FORMS; ++f) {
        CHECK_EQ(btl_char_bits(btl_form(f)), k_bits[f]);
        CHECK(btl_push_bits(btl_form(f)) <= 11u);
    }
    CHECK(btl_form(BTL_FORMS) == NULL);
    CHECK_EQ(btl_chars_us(btl_form(BTL_57600_8N1_INV), 2u), 348u);
    CHECK_EQ(btl_chars_us(btl_form(BTL_57600_8N1_INV), 15u), 2605u);
    CHECK_EQ(btl_chars_us(btl_form(BTL_100000_8E2_INV), 1u), 120u);
}

TEST_CASE(the_divider_at_150mhz_and_what_is_refused)
{
    btl_clock_t c = { 1u, 1u };
    const btl_form_t *f = btl_form(BTL_57600_8N1_INV);

    for (unsigned i = 0u; i < (unsigned)BTL_FORMS; ++i) {
        CHECK(btl_clock(150000000u, btl_form(i), &c));
        CHECK(c.err_ppm <= 10u);
    }
    CHECK(btl_clock(150000000u, f, &c));
    CHECK_EQ(c.div256, 162u * 256u + 195u);
    CHECK(!btl_clock(0u, f, &c));
    CHECK(!btl_clock(150000000u, NULL, &c));
    CHECK(!btl_clock(150000000u, f, NULL));
    /* A divider of 4 is the smallest. */
    CHECK(btl_clock(57600u * 64u, f, &c));
    CHECK_EQ(c.div256, 1024u);
    CHECK(!btl_clock(57600u * 64u - 57600u, f, &c));
}

TEST_CASE(a_stream_has_an_idle_bit_and_the_characters)
{
    uint32_t w[BTL_TX_WORDS];
    static const uint16_t k_poll[2] = { 0x7Eu, 0x53u };
    static const uint16_t k_long[BTL_TX_MAX + 1u] = { 0x1FFu };

    CHECK_EQ(btl_stream(btl_form(BTL_57600_8N1_INV), k_poll, 2u, w), 2u);
    CHECK_EQ(w[0], 20u);
    /* idle 1, then 0 01111110 1 and 0 11001010 1, the first bit lowest. */
    CHECK_EQ(w[1], 1u | (0x2FCu << 1) | (0x2A6u << 11));
    /* Even parity: 0x07 has 3 ones, the parity bit is 1. */
    const uint16_t seven = 0x07u;
    CHECK_EQ(btl_stream(btl_form(BTL_100000_8E2_INV), &seven, 1u, w), 2u);
    CHECK_EQ(w[1], 1u | ((0x00Eu | (1u << 9) | (3u << 10)) << 1));
    /* Odd parity, 9 data bits: 0x100 has 1 one, the parity bit is 0. */
    const uint16_t nine = 0x100u;
    CHECK_EQ(btl_stream(btl_form(BTL_9600_9O2), &nine, 1u, w), 2u);
    CHECK_EQ(w[1], 1u | (((0x100u << 1) | (3u << 11)) << 1));
    /* A bit past the format is left out. */
    const uint16_t wide = 0x1FFu;
    CHECK_EQ(btl_stream(btl_form(BTL_19200_8N1), &wide, 1u, w), 2u);
    CHECK_EQ(w[1], 1u | (0x3FEu << 1));

    CHECK_EQ(btl_stream(btl_form(BTL_9600_9O2), k_long, BTL_TX_MAX, w),
             BTL_TX_WORDS);
    CHECK_EQ(btl_stream(btl_form(0u), k_long, BTL_TX_MAX + 1u, w), 0u);
    CHECK_EQ(btl_stream(btl_form(0u), k_long, 0u, w), 0u);
    CHECK_EQ(btl_stream(NULL, k_long, 1u, w), 0u);
    CHECK_EQ(btl_stream(btl_form(0u), NULL, 1u, w), 0u);
    CHECK_EQ(btl_stream(btl_form(0u), k_long, 1u, NULL), 0u);
}

TEST_CASE(every_value_comes_back_and_a_wrong_bit_is_marked)
{
    for (unsigned f = 0u; f < (unsigned)BTL_FORMS; ++f) {
        const btl_form_t *form = btl_form(f);
        const unsigned n = btl_push_bits(form);

        for (unsigned v = 0u; v < (1u << form->data); ++v) {
            const uint16_t one = (uint16_t)v;
            uint32_t w[BTL_TX_WORDS];

            (void)btl_stream(form, &one, 1u, w);
            /* Without the idle and the start bit, as the program samples. */
            const uint32_t word = (w[1] >> 2) << (32u - n);
            btl_char_t c = btl_decode(form, word);

            CHECK(c.value == v && !c.parity && !c.framing);
            c = btl_decode(form, word & 0x7FFFFFFFu);
            CHECK(c.value == v && c.framing);
            if (form->parity != (uint8_t)BTL_PARITY_NONE) {
                c = btl_decode(form, word ^ 0x40000000u);
                CHECK(c.value == v && c.parity && !c.framing);
            }
        }
    }
}

int main(void)
{
    RUN(the_formats_and_their_lengths);
    RUN(the_divider_at_150mhz_and_what_is_refused);
    RUN(a_stream_has_an_idle_bit_and_the_characters);
    RUN(every_value_comes_back_and_a_wrong_bit_is_marked);
    return test_summary("btl_form");
}
