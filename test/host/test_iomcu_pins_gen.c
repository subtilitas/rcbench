/**
 * @file
 * @brief The pins the IOmcu image for the RP2350-CAN module wired by hand
 *         (board 1) reserves at boot (iomcu_pins.h) against that board's
 *         catalogue: iomcu_pins_check.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "iomcu_pins_check.h"

int main(void)
{
    iomcu_pins_check_run();
    return test_summary("iomcu_pins_gen");
}
