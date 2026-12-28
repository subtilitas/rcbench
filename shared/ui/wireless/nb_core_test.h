/**
 * @file
 * @brief The test seam of nb_core.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "nb_core.h"

/**
 * @brief The quality word of a report's flags and quality.
 * @param flags   RCNODE_BF_*.
 * @param quality %, 0 to 100.
 * @return The word, never NB_Q_NONE.
 */
nb_quality_t nb_quality(uint16_t flags, uint8_t quality);
