/**
 * @file
 * @brief The pins the IOmcu image for the servo node (board 3) reserves at boot
 *         (iomcu_pins.h) against that board's catalogue: iomcu_pins_check.h.
 *
 * SPDX-License-Identifier: MIT
 */
#define IOMCU_BOARD_RSN 1
#include "iomcu_pins_check.h"

int main(void)
{
    iomcu_pins_check_run();
    return test_summary("iomcu_pins_rsn");
}
