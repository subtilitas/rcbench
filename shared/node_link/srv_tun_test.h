/**
 * @file
 * @brief The test seam of srv_tun.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "srv_tun.h"

/**
 * @brief Whether a write waits to go.
 * @param t The tunnel; NULL is not.
 * @return true in SRV_TUN_DUE.
 */
bool srv_tun_due(const srv_tun_t *t);

/**
 * @brief The writes a job of @p n frames takes at @p mtu.
 * @param n   The frames.
 * @param mtu The ATT MTU, 0 unknown (23).
 * @return ceil(n / rcnode_tun_n_for_mtu(mtu)); 0 when not one frame fits.
 */
uint16_t srv_tun_writes_for(uint16_t n, uint16_t mtu);
