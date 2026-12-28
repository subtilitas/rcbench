/**
 * @file
 * @brief The test seam of sensors_pane.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "sensors_pane.h"

/**
 * @brief The entry that holds a setting.
 * @param id The setting.
 * @return Its entry; -1 for a setting no entry holds.
 */
int sensors_pane_entry_of(setting_id_t id);
