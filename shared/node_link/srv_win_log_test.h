/**
 * @file
 * @brief The test seam of srv_win_log.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "srv_win_log.h"

/**
 * @brief One packet's window into @p out, every port's: its number, the
 *        current and voltage sample bits and the figures.
 * @param out Receives it; have is true.  NULL does nothing.
 * @param w   The packet; NULL gives a row without a window.
 */
void srv_win_log_take(log_node_t *out, const rcnode_srv_win_t *w);
