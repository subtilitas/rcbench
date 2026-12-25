/**
 * @file
 * @brief The helpers of shared/base beside SHA-256: the two CRC-32 (cyclic
 *        redundancy check) functions held to the published check value and
 *        to each other, and the numbers in bytes held to their written-out
 *        order.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "base_bytes.h"
#include "base_crc32.h"
#include "greatest.h"
#include "run_digest.h"

TEST_CASE(both_crc_32_give_the_published_value_whole_and_in_pieces)
{
    CHECK_EQ(base_crc32_fast(0u, "123456789", 9u), BASE_CRC32_CHECK);
    CHECK_EQ(base_crc32_small(0u, "123456789", 9u), BASE_CRC32_CHECK);
    CHECK_EQ(base_crc32_fast(base_crc32_small(0u, "1234", 4u), "56789", 5u),
             BASE_CRC32_CHECK);
    CHECK_EQ(base_crc32_fast(7u, NULL, 0u), 7u);
    CHECK_EQ(base_crc32_small(7u, NULL, 0u), 7u);
}

TEST_CASE(the_two_crc_32_agree_on_every_byte_and_on_random_ones)
{
    uint8_t b[300];

    for (unsigned v = 0; v < 256u; ++v) {
        b[0] = (uint8_t)v;
        CHECK_EQ(base_crc32_fast(0u, b, 1u), base_crc32_small(0u, b, 1u));
    }
    digest_seed = 7u;
    for (int i = 0; i < 2000; ++i) {
        const size_t n = digest_rnd(sizeof(b) + 1u);
        const uint32_t from = digest_rnd(1u << 24);
        for (size_t k = 0; k < n; ++k) {
            b[k] = (uint8_t)digest_rnd(256u);
        }
        CHECK_EQ(base_crc32_fast(from, b, n), base_crc32_small(from, b, n));
    }
}

TEST_CASE(numbers_read_in_the_order_named)
{
    static const uint8_t b[5] = { 0x00u, 0x81u, 0x92u, 0xA3u, 0xF4u };

    /* At an odd address. */
    CHECK_EQ(base_le16(b + 1), 0x9281u);
    CHECK_EQ(base_be16(b + 1), 0x8192u);
    CHECK_EQ(base_le32(b + 1), 0xF4A39281u);
}

TEST_CASE(numbers_write_in_the_order_named_and_hand_back_the_next_byte)
{
    static const uint8_t want[] = {
        0x34u, 0x12u,                                      /* le16 */
        0x78u, 0x56u, 0x34u, 0xF2u,                        /* le32 */
        0x08u, 0x07u, 0x06u, 0x05u, 0x04u, 0x03u, 0x02u, 0xF1u, /* le64 */
        0x12u, 0x34u,                                      /* be16 */
        0xF2u, 0x34u, 0x56u, 0x78u,                        /* be32 */
        0xEEu,
    };
    uint8_t b[sizeof(want)];
    uint8_t *p = b;

    memset(b, 0xEE, sizeof(b));
    p = base_put_le16(p, 0xABCD1234u);
    p = base_put_le32(p, 0xF2345678u);
    p = base_put_le64(p, 0xF102030405060708u);
    p = base_put_be16(p, 0xABCD1234u);
    p = base_put_be32(p, 0xF2345678u);
    CHECK_EQ((size_t)(p - b), sizeof(b) - 1u);
    CHECK(memcmp(b, want, sizeof(b)) == 0);
}

int main(void)
{
    RUN(both_crc_32_give_the_published_value_whole_and_in_pieces);
    RUN(the_two_crc_32_agree_on_every_byte_and_on_random_ones);
    RUN(numbers_read_in_the_order_named);
    RUN(numbers_write_in_the_order_named_and_hand_back_the_next_byte);
    return test_summary("base_helpers");
}
