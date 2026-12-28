/**
 * @file
 * @brief The test seam of dial_ctl.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "dial_ctl.h"

/**
 * @brief Where the Dial stands.
 * @param c The controller; NULL is DIAL_LINK_OFF.
 * @return The state.
 */
dial_link_t dial_ctl_link(const dial_ctl_t *c);
