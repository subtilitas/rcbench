/**
 * @file
 * @brief The test seam of graph_key.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "graph_key.h"

/** @brief Every card forgets its run, as at power-on. */
void graph_key_reset(void);
