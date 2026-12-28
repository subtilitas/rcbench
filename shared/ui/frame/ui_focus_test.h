/**
 * @file
 * @brief The test seam of ui_focus.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_focus.h"

/**
 * @brief The focused item's tap point, the item brought into view first as
 *        a SELECT brings it: a list's row scrolled to and the items
 *        collected again.  A SELECT taps only a point inside the item's
 *        rectangle and inside where it can be seen; where the row cannot
 *        be brought into view it taps nothing.
 * @param out Receives it.
 * @return false while nothing would be tapped: no focus, SET, or the item
 *         out of sight.
 */
bool ui_focus_target(ui_focus_target_t *out);

/**
 * @brief The pixels the ring wrote in the last ui_focus_render_end(), for
 *        the frame-cost tests.
 * @return The count.
 */
uint32_t ui_focus_ring_writes(void);
