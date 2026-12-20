/*
 * The SBUS_CTL page (shared/outputs/sbus_page.c): the flags a write sets, the
 * counts a read returns and every refusal.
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
    for (uint16_t v = 0u; v <= 3u; ++v) {
        CHECK_EQ(sbus_page_write(&p, 0u, 1u, &v), 0);
        CHECK_EQ(p.flags, v);
    }
    const uint16_t bad[] = { 4u, 5u, 8u, 0x100u, 0x8000u, 0xFFFFu, 0xFFFCu };
    uint16_t good = 2u;
    CHECK_EQ(sbus_page_write(&p, 0u, 1u, &good), 0);
    for (unsigned i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        CHECK_EQ(sbus_page_write(&p, 0u, 1u, &bad[i]), LINK_NACK_BAD_VALUE);
        CHECK_EQ(p.flags, 2u);            /* the page as it was */
    }
}

TEST_CASE(the_counts_refuse_a_write_and_a_window_past_the_page_is_a_bad_range)
{
    sbus_page_t p;
    sbus_page_init(&p);
    const uint16_t v[3] = { 1u, 7u, 9u };
    /* FLAGS and FRAMES in one window: the whole window is refused. */
    CHECK_EQ(sbus_page_write(&p, 0u, 2u, v), LINK_NACK_READ_ONLY);
    CHECK_EQ(p.flags, 0u);
    CHECK_EQ(sbus_page_write(&p, 0u, 3u, v), LINK_NACK_READ_ONLY);
    CHECK_EQ(sbus_page_write(&p, 1u, 1u, v), LINK_NACK_READ_ONLY);
    CHECK_EQ(sbus_page_write(&p, 2u, 1u, v), LINK_NACK_READ_ONLY);
    CHECK_EQ(sbus_page_write(&p, 1u, 2u, v), LINK_NACK_READ_ONLY);
    CHECK_EQ(p.flags, 0u);
    /* A window over the counts and SERVO is refused whole. */
    CHECK_EQ(sbus_page_write(&p, 0u, 4u, v), LINK_NACK_READ_ONLY);
    CHECK_EQ(sbus_page_write(&p, 2u, 2u, v), LINK_NACK_READ_ONLY);
    /* Past the last register, whatever the first one holds. */
    CHECK_EQ(sbus_page_write(&p, 4u, 1u, v), LINK_NACK_BAD_RANGE);
    CHECK_EQ(sbus_page_write(&p, 3u, 2u, v), LINK_NACK_BAD_RANGE);
    CHECK_EQ(sbus_page_write(&p, 0u, 5u, v), LINK_NACK_BAD_RANGE);
    CHECK_EQ(sbus_page_write(&p, 255u, 1u, v), LINK_NACK_BAD_RANGE);
    CHECK_EQ(sbus_page_write(&p, 2u, 255u, v), LINK_NACK_BAD_RANGE);
    CHECK_EQ(p.flags, 0u);
    /* An empty window at the start is taken and changes nothing. */
    CHECK_EQ(sbus_page_write(&p, 0u, 0u, v), 0);
    CHECK_EQ(p.flags, 0u);
}

TEST_CASE(a_read_returns_the_registers_in_order_for_every_window)
{
    sbus_page_t p;
    sbus_page_init(&p);
    const uint16_t f = 3u;
    CHECK_EQ(sbus_page_write(&p, 0u, 1u, &f), 0);
    const uint16_t sv = 5u;
    CHECK_EQ(sbus_page_write(&p, 3u, 1u, &sv), 0);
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
        CHECK_EQ(sbus_page_write(&p, 3u, 1u, &v), 0);
        CHECK_EQ(p.servo, v);
    }
    const uint16_t keep = 16u;
    const uint16_t bad[] = { 17u, 18u, 255u, 0x8000u, 0xFFFFu };
    for (unsigned i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        CHECK_EQ(sbus_page_write(&p, 3u, 1u, &bad[i]), LINK_NACK_BAD_VALUE);
        CHECK_EQ(p.servo, keep);
    }
    /* FLAGS and SERVO are separate registers: neither write moves the other. */
    const uint16_t f = 2u;
    CHECK_EQ(sbus_page_write(&p, 0u, 1u, &f), 0);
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
        CHECK_EQ(sbus_page_write(&p, 0u, 1u, &v), 0);
        CHECK_EQ(sbus_page_flag_byte(&p), want[v]);
        /* The failsafe and frame-lost bits are never set from here. */
        CHECK_EQ(sbus_page_flag_byte(&p) & (SBUS_FLAG_FAILSAFE
                                            | SBUS_FLAG_FRAME_LOST), 0u);
    }
    CHECK_EQ(sbus_page_flag_byte(NULL), 0u);
}

TEST_CASE(null_arguments_are_refused_and_change_nothing)
{
    sbus_page_t p;
    sbus_page_init(&p);
    uint16_t v = 1u;
    CHECK_EQ(sbus_page_write(&p, 0u, 1u, &v), 0);
    CHECK_EQ(sbus_page_write(NULL, 0u, 1u, &v), LINK_NACK_BAD_RANGE);
    CHECK_EQ(sbus_page_write(&p, 0u, 1u, NULL), LINK_NACK_BAD_RANGE);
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
    RUN(null_arguments_are_refused_and_change_nothing);
    return test_summary("sbus_page");
}
