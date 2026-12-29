/**
 * @file
 * @brief The test seam of srv_win.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "srv_win.h"

/**
 * @brief The length of the packet a slice at offset 0 starts: by its type,
 *        RCNODE_T_SRV_TANS's by its answers (byte 7), RCNODE_T_SRV_PAGE's
 *        by its registers (byte 10).
 * @param data The slice.
 * @param len  Its bytes.
 * @return The packet's bytes; 0 for a NULL or empty slice, an unknown
 *         type, a slice too short to hold the count, or a count the type
 *         does not take (SRV_TANS over 18 answers, SRV_PAGE over 32
 *         registers).
 */
size_t srv_asm_len(const uint8_t *data, size_t len);

/**
 * @brief Nothing pending, counts 0.
 * @param a The joiner; NULL does nothing.
 */
void srv_asm_init(srv_asm_t *a);

/**
 * @brief No packet, nothing counted.
 * @param m The model; NULL does nothing.
 */
void srv_win_init(srv_win_t *m);
