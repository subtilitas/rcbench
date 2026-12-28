/**
 * @file
 * @brief The test seam of rio.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "rio.h"

/**
 * @brief Carry @p n frames as one job in the current mode, for a session
 *        that packs frames itself (18 a write).  Counts as rio_step()'s
 *        jobs do.
 * @param r   The context.
 * @param f   The frames, 1 to SRV_TUN_JOB_MAX.
 * @param n   Their count.
 * @param ans Receives the answers.
 * @param got Receives their count.
 * @return srv_tun_status_t; SRV_TUN_NOT_SENT without the link or for a
 *         NULL argument.
 */
uint8_t rio_frames(rio_t *r, const rcnode_tun_frame_t *f, uint16_t n,
                   rcnode_tun_frame_t *ans, uint16_t *got);
