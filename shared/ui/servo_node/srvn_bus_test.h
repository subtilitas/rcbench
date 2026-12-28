/**
 * @file
 * @brief The test seam of srvn_bus.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "srvn_bus.h"

/**
 * @brief Whether READ ALL 9 skips port S @p k, and why: a BEC or its state
 *        not known, a throttle, no switch, no programming port, in this
 *        order.
 * @param in What it reads.  @param k 1 to 9.
 * @return SNB_RES_SKIP_*; SNB_RES_NONE when it reads the port.
 */
uint8_t snb_skip(const snb_in_t *in, unsigned k);
