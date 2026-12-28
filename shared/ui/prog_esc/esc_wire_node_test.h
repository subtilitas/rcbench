/**
 * @file
 * @brief The test seam of esc_wire_node.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "esc_wire_node.h"

/**
 * @brief Why CONNECT on a page's node port is refused, the supply left
 *        out.
 * @param yge YGE's page, else ESC wire's.
 * @return The line, valid until the next call; NULL while it is taken,
 *         for a local target, and while the page's session holds the port.
 */
const char *esc_wire_node_why(bool yge);
