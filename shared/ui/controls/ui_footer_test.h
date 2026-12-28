/**
 * @file
 * @brief The test seam of ui_footer.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_footer.h"

/**
 * @brief The slot under a point of the body.
 * @param x The point's x, px.
 * @param y Its y, px.
 * @return The slot; -1 off every slot.
 */
int ui_footer_hit(int x, int y);
