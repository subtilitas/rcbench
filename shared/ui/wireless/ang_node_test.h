/**
 * @file
 * @brief The test seam of ang_node.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ang_node.h"

/**
 * @brief Where the node stands at @p now_ms.
 * @param c      The controller; NULL is ANG_LINK_OFF.
 * @param now_ms The clock, ms.
 * @return The state.
 */
ang_link_t ang_node_link(const ang_node_t *c, uint32_t now_ms);

/**
 * @brief The last frame as the node sent it, without the panel's zero, and
 *        its age.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 * @param out    Receives it.
 * @param age_ms Receives its age, ms.
 * @return false, and nothing written, without a frame of the bound node,
 *         while OFF, or for a NULL argument.
 */
bool ang_node_frame(const ang_node_t *c, uint32_t now_ms, rcnode_ang_t *out,
                    uint32_t *age_ms);

/**
 * @brief An angle from a zero, wrapped into -18000 to 17999.
 * @param a    The angle, 0.01°.
 * @param zero The zero, 0.01°.
 * @return a - zero, 0.01°, wrapped.
 */
int16_t ang_node_from_zero(int16_t a, int16_t zero);
