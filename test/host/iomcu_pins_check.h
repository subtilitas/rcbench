/**
 * @file
 * @brief The pin sets the IOmcu image reserves at boot, held against the board
 *         catalogue (shared/outputs/out_bind.c) of the board the including
 *         suite defines.
 *
 * The suite defines the board's IOMCU_BOARD_* macro before it includes this
 * header, so iomcu_pins.h hands over that board's IOMCU_RESERVED_PINS and
 * IOMCU_BEAT_PIN as the firmware compiles them.
 *
 *
 * main.c reserves outbind_reserved_mask() | IOMCU_RESERVED_PINS.  A pin the
 * catalogue lists as free and IOMCU_RESERVED_PINS holds is refused to every
 * page at boot, whatever the catalogue says.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "greatest.h"

#include "iomcu_pins.h"
#include "out_bind.h"

#define PINS_BIT(pin) ((uint64_t)1u << (pin))

/* No pin the catalogue lists as free is in the firmware's reserved set. */
TEST_CASE(firmware_reserves_no_free_catalogue_pin)
{
    const outbind_pin_t *pins = outbind_pins(IOMCU_BOARD_ID);
    const uint8_t n = outbind_pin_count(IOMCU_BOARD_ID);
    CHECK(pins != NULL);
    CHECK(n > 0u);
    for (uint8_t i = 0; pins != NULL && i < n; ++i) {
        if (!pins[i].reserved
            && (IOMCU_RESERVED_PINS & PINS_BIT(pins[i].gpio)) != 0u) {
            T_FAIL("GPIO %u is free in the catalogue and reserved by the "
                   "firmware", (unsigned)pins[i].gpio);
        }
    }
}

/* The heartbeat input is reserved by both sets. */
TEST_CASE(the_heartbeat_pin_is_reserved)
{
    CHECK((IOMCU_RESERVED_PINS & PINS_BIT(IOMCU_BEAT_PIN)) != 0u);
    CHECK((outbind_reserved_mask(IOMCU_BOARD_ID)
           & PINS_BIT(IOMCU_BEAT_PIN)) != 0u);
}

/* Both sets leave the pins a catalogue lists as free to the pages. */
TEST_CASE(the_union_leaves_the_free_pins_free)
{
    const uint64_t all = outbind_reserved_mask(IOMCU_BOARD_ID)
                         | IOMCU_RESERVED_PINS;
    uint64_t free_pins = 0u;
    const outbind_pin_t *pins = outbind_pins(IOMCU_BOARD_ID);
    for (uint8_t i = 0; i < outbind_pin_count(IOMCU_BOARD_ID); ++i) {
        if (!pins[i].reserved) {
            free_pins |= PINS_BIT(pins[i].gpio);
        }
    }
    CHECK(free_pins != 0u);
    CHECK_EQ(all & free_pins, 0u);
}

/** Run the cases above. */
static void iomcu_pins_check_run(void)
{
    RUN(firmware_reserves_no_free_catalogue_pin);
    RUN(the_heartbeat_pin_is_reserved);
    RUN(the_union_leaves_the_free_pins_free);
}
