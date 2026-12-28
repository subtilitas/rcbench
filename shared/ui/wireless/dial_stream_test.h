/**
 * @file
 * @brief The test seam of dial_stream.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "dial_stream.h"

/**
 * @brief Clamp the model's fields into their packets' ranges.
 * @param m The model; NULL does nothing.
 * @return Whether a field was out of its range.
 */
bool dial_model_clamp(dial_model_t *m);
