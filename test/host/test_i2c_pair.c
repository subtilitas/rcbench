/**
 * @file
 * @brief The I2C pin pair rule, three times over: the link's
 *         link_sn_pins_pair() (shared/link/include/link_pages_sense.h), the
 *         queue driver's i2c_txq_block_pair()
 *         (protocols/i2c_txq/rp2350/i2c_txq_block.h) and the TPS55285 target
 *         driver's tps55285_i2c_rp2350_pair() (protocols/tps55285/rp2350).
 *
 * Each protocol folder carries its own copy, so this suite holds all three to
 * the RP2350's GPIO function table.
 *
 *
 * Under test: every SDA and SCL from 0 to 63 against the table written out
 * here (F3: GPIO n is I2C (n / 2) mod 2, SDA for an even n, SCL for an odd
 * one, GPIO 0 to 47); the pairs named in the rule's comment; every pair
 * the old rule (SCL = SDA + 1) took still taken; the block the drivers
 * pick; every board's SDA and SCL roles a pair; board 4's pair, GPIO 4 and
 * GPIO 1, taken by all three.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>

#include "greatest.h"

#include "i2c_txq_block.h"
#include "link_pages_sense.h"
#include "out_bind.h"
#include "tps55285_i2c_rp2350.h"

/** @brief The function table's I2C column: -1 none, else block * 2 + SCL. */
static int f3(unsigned gpio)
{
    if (gpio >= 48u) {
        return -1;
    }
    static const int k_row[4] = { 0, 1, 2, 3 };   /* I2C0 SDA, SCL, I2C1 SDA, SCL */
    return k_row[gpio % 4u];
}

/** @brief The table's verdict on one pair: block, or -1. */
static int table_pair(unsigned sda, unsigned scl)
{
    const int a = f3(sda);
    const int b = f3(scl);
    if (a < 0 || b < 0 || (a & 1) != 0 || (b & 1) != 1 || (a >> 1) != (b >> 1)) {
        return -1;
    }
    return a >> 1;
}

TEST_CASE(all_three_rules_are_the_function_table)
{
    for (unsigned sda = 0; sda < 64u; ++sda) {
        for (unsigned scl = 0; scl < 64u; ++scl) {
            const int want = table_pair(sda, scl);
            if (link_sn_pins_pair(sda, scl) != (want >= 0)
                || i2c_txq_block_pair(sda, scl, 48u) != want
                || tps55285_i2c_rp2350_pair(sda, scl) != want) {
                T_FAIL("SDA %u SCL %u: table %d", sda, scl, want);
            }
        }
    }
    /* The chip's limit is the driver's caller's: 30 GPIOs on an RP2350A. */
    CHECK_EQ(i2c_txq_block_pair(28u, 29u, 30u), 0);
    CHECK_EQ(i2c_txq_block_pair(28u, 31u, 30u), -1);
    CHECK(!link_sn_pins_pair(65535u, 0u));
    CHECK(!link_sn_pins_pair(48u, 49u));
}

TEST_CASE(the_named_pairs_and_the_old_rule)
{
    CHECK(link_sn_pins_pair(16u, 17u));
    CHECK(link_sn_pins_pair(4u, 1u));
    CHECK(link_sn_pins_pair(0u, 5u));
    CHECK(!link_sn_pins_pair(2u, 1u));
    CHECK(!link_sn_pins_pair(1u, 0u));
    CHECK(!link_sn_pins_pair(0u, 0u));
    CHECK_EQ(i2c_txq_block_pair(4u, 1u, 48u), 0);
    CHECK_EQ(i2c_txq_block_pair(18u, 19u, 48u), 1);
    CHECK_EQ(tps55285_i2c_rp2350_pair(2u, 7u), 1);
    /* Every pair SCL = SDA + 1 took is still one. */
    for (unsigned sda = 0; sda + 1u < 48u; sda += 2u) {
        CHECK(link_sn_pins_pair(sda, sda + 1u));
        CHECK_EQ(i2c_txq_block_pair(sda, sda + 1u, 48u), (int)((sda >> 1) & 1u));
    }
}

TEST_CASE(every_boards_sensor_pins_are_a_pair)
{
    unsigned boards = 0u;
    for (uint16_t id = 0; id < 16u; ++id) {
        const outbind_roles_t *r = outbind_roles(id);
        if (r == NULL) {
            continue;
        }
        ++boards;
        if (r->sda != OUTBIND_NO_GPIO || r->scl != OUTBIND_NO_GPIO) {
            CHECK(link_sn_pins_pair(r->sda, r->scl));
            CHECK(i2c_txq_block_pair(r->sda, r->scl, 48u) >= 0);
        }
        if (r->sda2 != OUTBIND_NO_GPIO || r->scl2 != OUTBIND_NO_GPIO) {
            CHECK(link_sn_pins_pair(r->sda2, r->scl2));
        }
    }
    CHECK_EQ(boards, 3u);                   /* rbmod, rsn, rsn9 */
    const outbind_roles_t *r9 = outbind_roles(OUTBIND_BOARD_RSN9);
    CHECK(r9 != NULL && r9->sda == 4u && r9->scl == 1u);
}

int main(void)
{
    RUN(all_three_rules_are_the_function_table);
    RUN(the_named_pairs_and_the_old_rule);
    RUN(every_boards_sensor_pins_are_a_pair);
    return test_summary("i2c_pair");
}
