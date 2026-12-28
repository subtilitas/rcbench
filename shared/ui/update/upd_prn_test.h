/**
 * @file
 * @brief The test seam of upd_prn.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "upd_prn.h"

/** @brief Whether the hold may run now. @return false while grey */
bool upd_prn_live(void);

/**
 * @brief The band's line for the grey hold.
 * @return the text, or NULL while the hold is live
 */
const char *upd_prn_reason(void);

/**
 * @brief The row's line.
 * @param out takes the line
 * @param n   bytes of @p out
 * @return true when the line is a failure: the warning colour
 */
bool upd_prn_line(char *out, size_t n);

/**
 * @brief The hold's label.
 * @param out takes the label
 * @param n   bytes of @p out
 */
void upd_prn_label(char *out, size_t n);
