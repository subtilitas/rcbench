/**
 * @file
 * @brief The test seam of srv_bond.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "srv_bond.h"

/**
 * @brief PAIR NODE's 2s hold.
 * @param b      The bond.
 * @param now_ms The clock, ms.
 * @return true when the pairing started: a link, no pairing under way.
 */
bool srvb_pair(srvb_t *b, uint32_t now_ms);

/**
 * @brief SAME NUMBER's 2s hold.
 * @param b      The bond.
 * @param now_ms The clock, ms.
 * @return true in COMPARE.
 */
bool srvb_confirm(srvb_t *b, uint32_t now_ms);

/**
 * @brief NOT SAME's tap.
 * @param b      The bond.
 * @param now_ms The clock, ms.
 * @return true in COMPARE.
 */
bool srvb_refuse(srvb_t *b, uint32_t now_ms);
