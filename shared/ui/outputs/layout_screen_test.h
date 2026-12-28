/**
 * @file
 * @brief The test seam of layout_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "layout_screen.h"

/** @brief Every framebuffer's picture is stale: draw again. */
void layout_screen_invalidate(void);
