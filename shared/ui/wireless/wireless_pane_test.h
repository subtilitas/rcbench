/**
 * @file
 * @brief The test seam of wireless_pane.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "wireless_pane.h"

/**
 * @brief The entry that holds a setting.
 * @param id The setting.
 * @return Its entry; -1 for a setting no entry holds.
 */
int wireless_pane_entry_of(setting_id_t id);

/**
 * @brief A Dial state in words, at most 25 cells.
 * @param v   The view.
 * @param buf Takes the words.
 * @param n   The size of @p buf, bytes.
 * @param ink Takes their colour; may be NULL.
 * @return @p buf; "" for no buffer.
 */
const char *wireless_pane_dial_word(const dial_view_t *v, char *buf,
                                    size_t n, gfx_color_t *ink);

/**
 * @brief The address setting a step of INA228 ADDRESS goes to: AUTO, then
 *        0x40 to 0x4F, then AUTO again; back the other way.
 * @param from The setting now; one out of range counts as AUTO.
 * @param dir  -1 or +1.
 * @return The next setting.
 */
uint8_t wireless_pane_pnode_addr_next(uint8_t from, int dir);

/**
 * @brief The choice a step of NODE RANGE goes to: AUTO, FINE, COARSE, then
 *        AUTO again; back the other way.
 * @param from The choice now; one rcnode_range_ok() refuses counts as AUTO.
 * @param dir  -1 or +1.
 * @return The next choice.
 */
uint8_t wireless_pane_pnode_range_next(uint8_t from, int dir);
