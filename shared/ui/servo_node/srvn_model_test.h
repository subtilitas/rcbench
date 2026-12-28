/**
 * @file
 * @brief The test seam of srvn_model.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "srvn_model.h"

/**
 * @brief The channels that drive a pulse now: ARMED, a source other than
 *        OFF (or not known), and the port powered or fed by its own BEC
 *        (every port while the rail packet is not current: a BEC is then
 *        not known).
 * @param v The view; NULL reads 0.
 * @return Bit k channel k.
 */
uint16_t srvn_live(const srv_view_t *v);
