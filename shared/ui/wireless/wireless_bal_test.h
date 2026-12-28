/**
 * @file
 * @brief The test seam of wireless_bal.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "wireless_bal.h"

/**
 * @brief The node's word for a view: OFF, STARTING, ... REPORTING.
 * @param v The view, NULL reads as OFF.
 * @param buf The text.  @param n Its size.  @param ink Receives its
 *        colour, may be NULL.
 * @return buf.
 */
const char *wireless_pane_bal_word(const bal_view_t *v, char *buf, size_t n,
                                   gfx_color_t *ink);
