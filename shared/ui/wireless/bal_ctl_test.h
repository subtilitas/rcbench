/**
 * @file
 * @brief The test seam of bal_ctl.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "bal_ctl.h"

/**
 * @brief Where the node stands at @p now_ms.
 * @param c      The controller; NULL is BAL_LINK_OFF.
 * @param now_ms The clock, ms.
 * @return The state.
 */
bal_link_t bal_ctl_link(const bal_ctl_t *c, uint32_t now_ms);
