/**
 * @file
 * @brief The test seam of carrier_rev.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "carrier_rev.h"

/**
 * @brief The tab of a version as last drawn.
 * @param rev OUTBIND_RBMOD_V1 or OUTBIND_RBMOD_V2
 * @return its rectangle, screen coordinates
 */
gfx_rect_t carrier_rev_rect(uint8_t rev);
