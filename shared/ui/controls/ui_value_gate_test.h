/**
 * @file
 * @brief The test seam of ui_value_gate.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_value_gate.h"

/**
 * @brief For tests: the stamp the last ARM posted carried, so the next
 *        ui_value_new_ask() returns the one after it.
 * @param last The stamp taken as the last one given.
 */
void ui_value_ask_seed(uint32_t last);
