/**
 * @file
 * @brief The test seam of pnode_ctl.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "pnode_ctl.h"

/**
 * @brief Where the node stands.
 * @param c      The controller; NULL is PNODE_LINK_OFF.
 * @param now_ms The clock, ms, for the readings' age.
 * @return The state.
 */
pnode_link_t pnode_ctl_link(const pnode_ctl_t *c, uint32_t now_ms);
