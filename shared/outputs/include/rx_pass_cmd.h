/**
 * @file
 * @brief The command a receiver's pulse is: the arithmetic the IOmcu's
 *        pass-through (rx_pass.c) feeds an output with, and the panel's list of
 *        driven outputs (shared/ui/receiver/rx_pass_map.c) shows.  A header of its own,
 *        so the panel's screens take it without the pass-through.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RX_PASS_CMD_H
#define RCBENCH_RX_PASS_CMD_H

#include <stdbool.h>
#include <stdint.h>

#include "outputs.h"

/** @brief The value of a receiver pulse that is the command 0, us. */
#define RX_PASS_US_MIN 1000u
/** @brief The value of a receiver pulse that is the command OUT_SPAN, us. */
#define RX_PASS_US_MAX 2000u

/**
 * @brief The command a receiver pulse is: its width over 1000us to 2000us as
 *        0 to OUT_SPAN, clamped, and reversed when asked.
 *
 * @param us      The receiver's pulse, us.
 * @param reverse OUT_SPAN minus the command.
 * @return The command, 0 to OUT_SPAN.
 */
static inline uint16_t rx_pass_command(uint16_t us, bool reverse)
{
    uint16_t c = 0u;

    if (us > RX_PASS_US_MIN) {
        c = (uint16_t)(us - RX_PASS_US_MIN);
        if (c > OUT_SPAN) {
            c = (uint16_t)OUT_SPAN;
        }
    }
    return reverse ? (uint16_t)(OUT_SPAN - c) : c;
}

#endif /* RCBENCH_RX_PASS_CMD_H */
