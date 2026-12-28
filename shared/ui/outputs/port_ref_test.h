/**
 * @file
 * @brief The test seam of port_ref.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "port_ref.h"

/**
 * @brief Whether @p r names a port that exists: its IOmcu matches its kind
 *        and its index is in range.
 * @param r The reference; NULL is not valid.
 * @return true when valid.
 */
bool port_ref_valid(const port_ref_t *r);

/**
 * @brief The full name of @p r: a node port with its board's GPIO,
 *        `SERVO NODE S3 GPIO 18` (`SERVO MODUL S3 GPIO 18`), or
 *        `SERVO NODE S3` where @p board names no GPIO; a local port as
 *        port_ref_compact() names it.
 * @param r     The reference.
 * @param board The node IOmcu's board, 0 when not known.
 * @param out   Receives the text; NULL writes nothing.
 * @param size  The bytes at @p out.
 * @return The length written.
 */
size_t port_ref_full(const port_ref_t *r, uint8_t board, char *out,
                     size_t size);
