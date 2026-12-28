/**
 * @file
 * @brief The test seam of label_layout.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "label_layout.h"

/**
 * @brief Draw a servo label for @p roll into @p out.
 * @param roll  the loaded roll
 * @param t     the id and DUT NAME
 * @param out   the bitmap; @c bits and @c cap set by the caller
 * @param info  out: what was drawn, and the room for the QR matrix
 * @return LABEL_OK; a refusal of label_bmp_init(); LABEL_QR for an empty id
 *         or one past version 3; LABEL_TOO_SMALL for a module under 4 dots
 */
label_err_t label_layout(const label_roll_t *roll, const label_text_t *t,
                         label_bmp_t *out, label_info_t *info);

/**
 * @brief Draw the test label: the code of `RCBENCH TEST`, the lines
 *        `RCBENCH`, @p version and the roll as `40x30mm`.
 * @param roll     the loaded roll
 * @param version  the firmware version, as `0.23.17`
 * @param out      the bitmap; @c bits and @c cap set by the caller
 * @param info     out: what was drawn
 * @return as label_layout()
 */
label_err_t label_layout_test(const label_roll_t *roll, const char *version,
                              label_bmp_t *out, label_info_t *info);

/**
 * @brief Whether module (mx, my) of the drawn code is dark.
 * @param info  the layout's result
 * @param mx    column, 0 left, without the quiet zone
 * @param my    row, 0 top
 * @return false outside the matrix
 */
bool label_qr_module(const label_info_t *info, int mx, int my);
