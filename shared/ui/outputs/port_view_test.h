/**
 * @file
 * @brief The test seam of port_view.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "port_view.h"

/**
 * @brief The number the last ask carried.
 *
 * @return the number
 */
uint8_t port_view_ask_seq(void);
