/**
 * @file
 * @brief The TCA9554 I/O expander's register codec (shared/sense/tca9554.c), as
 *         the Waveshare ESP32-S3-Touch-LCD-1.85 uses it: P0 the touch reset, P1
 *         the display reset, P2 the microSD card's chip select.
 *
 * The failures this is about: a reset pin made an output before its
 * Output Port bit is high, so the part pulses it low by accident; a level
 * change that clears another pin's bit; a write to the read-only Input
 * Port.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "tca9554.h"

#include <stdint.h>

TEST_CASE(power_on_state_is_every_pin_an_input_reading_high)
{
    tca9554_t t;
    tca9554_init(&t);
    CHECK_EQ(t.out, 0xFFu);
    CHECK_EQ(t.cfg, 0xFFu);
    CHECK_EQ(TCA9554_ADDR, 0x20u);
}

TEST_CASE(making_the_reset_pins_outputs_leaves_them_high)
{
    tca9554_t t;
    tca9554_wr_t w;
    tca9554_init(&t);
    CHECK(tca9554_outputs(&t, 0x07u, &w));     /* P0, P1, P2 */
    CHECK_EQ(w.reg, TCA9554_CFG);
    CHECK_EQ(w.val, 0xF8u);
    CHECK_EQ(t.out, 0xFFu);                   /* driven high at once */
    CHECK(tca9554_outputs(&t, 0x01u, &w));    /* again: no other change */
    CHECK_EQ(w.val, 0xF8u);
}

TEST_CASE(a_level_change_touches_its_own_bit_only)
{
    tca9554_t t;
    tca9554_wr_t w;
    tca9554_init(&t);
    CHECK(tca9554_level(&t, 1u, false, &w));  /* display reset low */
    CHECK_EQ(w.reg, TCA9554_OUT);
    CHECK_EQ(w.val, 0xFDu);
    CHECK(tca9554_level(&t, 0u, false, &w));  /* touch reset low */
    CHECK_EQ(w.val, 0xFCu);
    CHECK(tca9554_level(&t, 1u, true, &w));
    CHECK_EQ(w.val, 0xFEu);
    CHECK(tca9554_level(&t, 0u, true, &w));
    CHECK_EQ(w.val, 0xFFu);
    CHECK(tca9554_level(&t, 7u, false, &w));
    CHECK_EQ(w.val, 0x7Fu);
}

TEST_CASE(a_pin_over_7_or_a_null_argument_is_refused)
{
    tca9554_t t;
    tca9554_wr_t w = { 0xAAu, 0x55u };
    tca9554_init(&t);
    CHECK(!tca9554_level(&t, 8u, true, &w));
    CHECK_EQ(w.reg, 0xAAu);
    CHECK_EQ(t.out, 0xFFu);
    CHECK(!tca9554_level(NULL, 0u, true, &w));
    CHECK(!tca9554_level(&t, 0u, true, NULL));
    CHECK(!tca9554_outputs(NULL, 1u, &w));
    CHECK(!tca9554_outputs(&t, 1u, NULL));
    tca9554_init(NULL);                       /* does nothing */
}

TEST_CASE(input_bits_read_per_pin)
{
    CHECK(tca9554_pin_high(0x10u, 4u));       /* P4: IMU_INT1 */
    CHECK(!tca9554_pin_high(0x10u, 3u));
    CHECK(tca9554_pin_high(0x80u, 7u));
    CHECK(!tca9554_pin_high(0xFFu, 8u));
}

TEST_CASE(only_the_writable_registers_are_written)
{
    tca9554_wr_t w = { TCA9554_OUT, 0u };
    CHECK(tca9554_wr_ok(&w));
    w.reg = TCA9554_POL;
    CHECK(tca9554_wr_ok(&w));
    w.reg = TCA9554_CFG;
    CHECK(tca9554_wr_ok(&w));
    w.reg = TCA9554_IN;
    CHECK(!tca9554_wr_ok(&w));
    w.reg = 4u;
    CHECK(!tca9554_wr_ok(&w));
    CHECK(!tca9554_wr_ok(NULL));
}

int main(void)
{
    RUN(power_on_state_is_every_pin_an_input_reading_high);
    RUN(making_the_reset_pins_outputs_leaves_them_high);
    RUN(a_level_change_touches_its_own_bit_only);
    RUN(a_pin_over_7_or_a_null_argument_is_refused);
    RUN(input_bits_read_per_pin);
    RUN(only_the_writable_registers_are_written);
    return test_summary("tca9554");
}
