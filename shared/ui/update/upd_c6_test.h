/**
 * @file
 * @brief The test seam of upd_c6.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "upd_c6.h"

/**
 * @brief The versions' line.
 * @param v   the view
 * @param out the line
 * @param n   bytes of @p out
 */
void upd_c6_line(const upd_c6_view_t *v, char *out, size_t n);
