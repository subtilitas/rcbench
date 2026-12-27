/**
 * @file
 * @brief The SBUS_CTL page (shared/outputs/sbus_page.c): the flags a write
 *         sets, the counts a read returns and every refusal.
 *
 * Under test: the page starts with both flags clear; a write of FLAGS takes
 * 0 to 3 and refuses a bit above them with BAD_VALUE; a window that reaches
 * FRAMES or NOT_SENT is READ_ONLY and a window past the page BAD_RANGE, and
 * none of them changes the flags; a refused write leaves the flags as they
 * were, also the old value when a window of two carries a good first
 * register; a read of every window of the page returns the registers in
 * order, the counts as the caller gave them (modulo 65536 is the caller's:
 * 65535 reads as 65535); a read past the page leaves the output alone; the
 * flag byte holds CH17 in bit 0 and CH18 in bit 1 and nothing else; NULL
 * arguments change nothing.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_msg.h"
#include "link_pages_sbus.h"
#include "sbus.h"
#include "sbus_page.h"

TEST_CASE(the_page_starts_with_both_flags_clear)
{
    sbus_page_t p;
    memset(&p, 0xA5, sizeof(p));
    sbus_page_init(&p);
    CHECK_EQ(p.flags, 0u);
    CHECK_EQ(sbus_page_flag_byte(&p), 0u);
    sbus_page_init(NULL);
}

TEST_CASE(a_write_of_the_flags_takes_0_to_3_and_nothing_above)
{
    sbus_page_t p;
    sbus_page_init(&p);
    /* Bits 0 to 1 are the digital channels, bits 2 to 3 the scale (4.56): the
     * values 0 to 11 are taken, a scale of 3 and the bits above are not. */
    for (uint16_t v = 0u; v <= 11u; ++v) {
        CHECK_EQ(sbus_page_write(&p, 0u, 1u, &v, false), 0);
        CHECK_EQ(p.flags, v);
    }
    const uint16_t bad[] = { 12u, 13u, 14u, 15u, 0x10u, 0x100u, 0x8000u,
                             0xFFFFu, 0xFFFCu };
    uint16_t good = 2u;
    CHECK_EQ(sbus_page_write(&p, 0u, 1u, &good, false), 0);
    for (unsigned i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        CHECK_EQ(sbus_page_write(&p, 0u, 1u, &bad[i], false), LINK_NACK_BAD_VALUE);
        CHECK_EQ(p.flags, 2u);            /* the page as it was */
    }
}

TEST_CASE(the_counts_refuse_a_write_and_a_window_past_the_page_is_a_bad_range)
{
    sbus_page_t p;
    sbus_page_init(&p);
    const uint16_t v[3] = { 1u, 7u, 9u };
    /* FLAGS and FRAMES in one window: the whole window is refused. */
    CHECK_EQ(sbus_page_write(&p, 0u, 2u, v, false), LINK_NACK_READ_ONLY);
    CHECK_EQ(p.flags, 0u);
    CHECK_EQ(sbus_page_write(&p, 0u, 3u, v, false), LINK_NACK_READ_ONLY);
    CHECK_EQ(sbus_page_write(&p, 1u, 1u, v, false), LINK_NACK_READ_ONLY);
    CHECK_EQ(sbus_page_write(&p, 2u, 1u, v, false), LINK_NACK_READ_ONLY);
    CHECK_EQ(sbus_page_write(&p, 1u, 2u, v, false), LINK_NACK_READ_ONLY);
    CHECK_EQ(p.flags, 0u);
    /* A window over the counts and SERVO is refused whole. */
    CHECK_EQ(sbus_page_write(&p, 0u, 4u, v, false), LINK_NACK_READ_ONLY);
    CHECK_EQ(sbus_page_write(&p, 2u, 2u, v, false), LINK_NACK_READ_ONLY);
    /* Past the last register, whatever the first one holds. */
    CHECK_EQ(sbus_page_write(&p, 4u, 1u, v, false), LINK_NACK_BAD_RANGE);
    CHECK_EQ(sbus_page_write(&p, 3u, 2u, v, false), LINK_NACK_BAD_RANGE);
    CHECK_EQ(sbus_page_write(&p, 0u, 5u, v, false), LINK_NACK_BAD_RANGE);
    CHECK_EQ(sbus_page_write(&p, 255u, 1u, v, false), LINK_NACK_BAD_RANGE);
    CHECK_EQ(sbus_page_write(&p, 2u, 255u, v, false), LINK_NACK_BAD_RANGE);
    CHECK_EQ(p.flags, 0u);
    /* An empty window at the start is taken and changes nothing. */
    CHECK_EQ(sbus_page_write(&p, 0u, 0u, v, false), 0);
    CHECK_EQ(p.flags, 0u);
}

TEST_CASE(a_read_returns_the_registers_in_order_for_every_window)
{
    sbus_page_t p;
    sbus_page_init(&p);
    const uint16_t f = 3u;
    CHECK_EQ(sbus_page_write(&p, 0u, 1u, &f, false), 0);
    const uint16_t sv = 5u;
    CHECK_EQ(sbus_page_write(&p, 3u, 1u, &sv, false), 0);
    const uint16_t all[4] = { 3u, 65535u, 7u, 5u };
    for (uint8_t off = 0u; off < 4u; ++off) {
        for (uint8_t n = 0u; off + n <= 4u; ++n) {
            uint16_t out[5] = { 0xEEEEu, 0xEEEEu, 0xEEEEu, 0xEEEEu, 0xEEEEu };
            sbus_page_read(&p, 65535u, 7u, off, n, out);
            for (uint8_t i = 0u; i < n; ++i) {
                CHECK_EQ(out[i], all[off + i]);
            }
            CHECK_EQ(out[n], 0xEEEEu);       /* nothing past the window */
        }
    }
}

TEST_CASE(a_read_past_the_page_leaves_the_output_alone)
{
    sbus_page_t p;
    sbus_page_init(&p);
    uint16_t out[4] = { 11u, 22u, 33u, 44u };
    sbus_page_read(&p, 1u, 2u, 4u, 1u, out);
    sbus_page_read(&p, 1u, 2u, 3u, 2u, out);
    sbus_page_read(&p, 1u, 2u, 0u, 5u, out);
    sbus_page_read(&p, 1u, 2u, 255u, 255u, out);
    CHECK_EQ(out[0], 11u);
    CHECK_EQ(out[1], 22u);
    CHECK_EQ(out[2], 33u);
    CHECK_EQ(out[3], 44u);
    sbus_page_read(NULL, 1u, 2u, 0u, 1u, out);
    sbus_page_read(&p, 1u, 2u, 0u, 1u, NULL);
    CHECK_EQ(out[0], 11u);
}

TEST_CASE(servo_takes_0_to_16_alone_and_nothing_above)
{
    sbus_page_t p;
    sbus_page_init(&p);
    CHECK_EQ(p.servo, 0u);
    for (uint16_t v = 0u; v <= 16u; ++v) {
        CHECK_EQ(sbus_page_write(&p, 3u, 1u, &v, false), 0);
        CHECK_EQ(p.servo, v);
    }
    const uint16_t keep = 16u;
    const uint16_t bad[] = { 17u, 18u, 255u, 0x8000u, 0xFFFFu };
    for (unsigned i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        CHECK_EQ(sbus_page_write(&p, 3u, 1u, &bad[i], false), LINK_NACK_BAD_VALUE);
        CHECK_EQ(p.servo, keep);
    }
    /* FLAGS and SERVO are separate registers: neither write moves the other. */
    const uint16_t f = 2u;
    CHECK_EQ(sbus_page_write(&p, 0u, 1u, &f, false), 0);
    CHECK_EQ(p.servo, keep);
    CHECK_EQ(p.flags, 2u);
    sbus_page_init(&p);
    CHECK_EQ(p.servo, 0u);
}

TEST_CASE(the_flag_byte_puts_ch17_in_bit_0_and_ch18_in_bit_1)
{
    sbus_page_t p;
    sbus_page_init(&p);
    static const uint8_t want[4] = { 0x00u, SBUS_FLAG_CH17, SBUS_FLAG_CH18,
                                     SBUS_FLAG_CH17 | SBUS_FLAG_CH18 };
    for (uint16_t v = 0u; v < 4u; ++v) {
        CHECK_EQ(sbus_page_write(&p, 0u, 1u, &v, false), 0);
        CHECK_EQ(sbus_page_flag_byte(&p), want[v]);
        /* The failsafe and frame-lost bits are never set from here. */
        CHECK_EQ(sbus_page_flag_byte(&p) & (SBUS_FLAG_FAILSAFE
                                            | SBUS_FLAG_FRAME_LOST), 0u);
    }
    CHECK_EQ(sbus_page_flag_byte(NULL), 0u);
}

TEST_CASE(the_scale_is_flags_bits_2_to_3_and_leaves_the_digital_channels_alone)
{
    sbus_page_t p;
    uint16_t out = 0xDEADu;

    sbus_page_init(&p);
    CHECK_EQ(sbus_page_scale(&p), 0u);
    for (uint16_t scale = 0u; scale < (uint16_t)SBUS_SCALE_COUNT; ++scale) {
        for (uint16_t dig = 0u; dig < 4u; ++dig) {
            const uint16_t v = (uint16_t)((scale << LINK_SB_F_SCALE_SHIFT) | dig);

            CHECK_EQ(sbus_page_write(&p, 0u, 1u, &v, false), 0);
            CHECK_EQ(sbus_page_scale(&p), (uint8_t)scale);
            CHECK_EQ(sbus_page_flag_byte(&p), (uint8_t)dig);
            /* Read back as written, so the panel can compare. */
            sbus_page_read(&p, 0u, 0u, 0u, 1u, &out);
            CHECK_EQ(out, v);
        }
    }
    /* A scale of 3 is refused whatever the channels hold, and the page keeps
     * the scale it had. */
    const uint16_t keep = (uint16_t)(2u << LINK_SB_F_SCALE_SHIFT);

    CHECK_EQ(sbus_page_write(&p, 0u, 1u, &keep, false), 0);
    for (uint16_t dig = 0u; dig < 4u; ++dig) {
        const uint16_t bad = (uint16_t)((3u << LINK_SB_F_SCALE_SHIFT) | dig);

        CHECK_EQ(sbus_page_write(&p, 0u, 1u, &bad, false), LINK_NACK_BAD_VALUE);
        CHECK_EQ(sbus_page_scale(&p), 2u);
        CHECK_EQ(p.flags, keep);
    }
    /* A write of SERVO leaves the scale. */
    const uint16_t servo = 5u;

    CHECK_EQ(sbus_page_write(&p, 3u, 1u, &servo, false), 0);
    CHECK_EQ(sbus_page_scale(&p), 2u);
    CHECK_EQ(sbus_page_scale(NULL), 0u);
    sbus_page_init(&p);
    CHECK_EQ(sbus_page_scale(&p), 0u);
}

TEST_CASE(a_scale_change_is_busy_while_armed_and_the_rest_of_flags_is_not)
{
    sbus_page_t p;
    const uint16_t futaba_ch17 = LINK_SB_F_CH17;
    const uint16_t frsky = (uint16_t)(1u << LINK_SB_F_SCALE_SHIFT);
    const uint16_t radiolink = (uint16_t)(2u << LINK_SB_F_SCALE_SHIFT);

    sbus_page_init(&p);
    CHECK_EQ(sbus_page_write(&p, 0u, 1u, &futaba_ch17, true), 0);
    /* ARMED: another scale is BUSY and nothing is stored, with the channels
     * it came with. */
    for (uint16_t dig = 0u; dig < 4u; ++dig) {
        const uint16_t v = (uint16_t)(frsky | dig);

        CHECK_EQ(sbus_page_write(&p, 0u, 1u, &v, true), LINK_NACK_BUSY);
        CHECK_EQ(p.flags, futaba_ch17);
        CHECK_EQ(sbus_page_scale(&p), 0u);
    }
    /* The channels alone, and the scale as it stands, are taken. */
    const uint16_t ch18 = LINK_SB_F_CH18;

    CHECK_EQ(sbus_page_write(&p, 0u, 1u, &ch18, true), 0);
    CHECK_EQ(sbus_page_flag_byte(&p), SBUS_FLAG_CH18);
    /* A refusal of the value goes before the BUSY. */
    const uint16_t three = (uint16_t)(3u << LINK_SB_F_SCALE_SHIFT);

    CHECK_EQ(sbus_page_write(&p, 0u, 1u, &three, true), LINK_NACK_BAD_VALUE);
    CHECK_EQ(sbus_page_write(&p, 0u, 1u, &three, false), LINK_NACK_BAD_VALUE);
    /* SAFE: the change goes in. */
    CHECK_EQ(sbus_page_write(&p, 0u, 1u, &frsky, false), 0);
    CHECK_EQ(sbus_page_scale(&p), 1u);
    /* ARMED again: the same scale, with other channels, is taken; the next
     * scale is BUSY; SERVO is not a scale. */
    const uint16_t frsky_ch17 = (uint16_t)(frsky | LINK_SB_F_CH17);
    const uint16_t servo = 4u;

    CHECK_EQ(sbus_page_write(&p, 0u, 1u, &frsky_ch17, true), 0);
    CHECK_EQ(sbus_page_write(&p, 0u, 1u, &radiolink, true), LINK_NACK_BUSY);
    CHECK_EQ(sbus_page_scale(&p), 1u);
    CHECK_EQ(sbus_page_write(&p, 3u, 1u, &servo, true), 0);
    CHECK_EQ(sbus_page_write(&p, 0u, 1u, &radiolink, false), 0);
    CHECK_EQ(sbus_page_scale(&p), 2u);
}

TEST_CASE(null_arguments_are_refused_and_change_nothing)
{
    sbus_page_t p;
    sbus_page_init(&p);
    uint16_t v = 1u;
    CHECK_EQ(sbus_page_write(&p, 0u, 1u, &v, false), 0);
    CHECK_EQ(sbus_page_write(NULL, 0u, 1u, &v, false), LINK_NACK_BAD_RANGE);
    CHECK_EQ(sbus_page_write(&p, 0u, 1u, NULL, false), LINK_NACK_BAD_RANGE);
    CHECK_EQ(p.flags, 1u);
}

int main(void)
{
    RUN(the_page_starts_with_both_flags_clear);
    RUN(a_write_of_the_flags_takes_0_to_3_and_nothing_above);
    RUN(the_counts_refuse_a_write_and_a_window_past_the_page_is_a_bad_range);
    RUN(a_read_returns_the_registers_in_order_for_every_window);
    RUN(a_read_past_the_page_leaves_the_output_alone);
    RUN(servo_takes_0_to_16_alone_and_nothing_above);
    RUN(the_flag_byte_puts_ch17_in_bit_0_and_ch18_in_bit_1);
    RUN(the_scale_is_flags_bits_2_to_3_and_leaves_the_digital_channels_alone);
    RUN(a_scale_change_is_busy_while_armed_and_the_rest_of_flags_is_not);
    RUN(null_arguments_are_refused_and_change_nothing);
    return test_summary("sbus_page");
}
