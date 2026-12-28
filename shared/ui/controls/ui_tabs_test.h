/**
 * @file
 * @brief The test seam of ui_tabs.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_tabs.h"

/**
 * @brief The face the tabs' labels are drawn in now.
 * @param t The tabs.
 * @return The 10 x 20 face or UI_FONT_LABEL, as UI_TABS_LABEL_H says;
 *         UI_FONT_LABEL for NULL or no tab.
 */
const gfx_font_t *ui_tabs_font(const ui_tabs_t *t);
