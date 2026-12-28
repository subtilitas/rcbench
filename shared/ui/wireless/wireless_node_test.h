/**
 * @file
 * @brief The test seam of wireless_node.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "wireless_node.h"

/**
 * @brief The text of a role as NODE ROLE shows it: its entry's name.
 * @param role RCNODE_ROLE_POWER, _BALANCE or _ANGLE.
 * @return The text; "?" for another role.
 */
const char *wln_role_word(uint8_t role);
