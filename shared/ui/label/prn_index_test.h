/**
 * @file
 * @brief The test seam of prn_index.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "prn_index.h"

/**
 * @brief How well a device matches entry @p i (prn_match_lines()).
 * @param x   The index.
 * @param i   The entry.
 * @param adv The advertisement.
 * @return 0 for none, a refused entry or one out of range; else 1 to 7.
 */
unsigned prn_index_score(const prn_index_t *x, int i, const prn_adv_t *adv);
