/**
 * @file
 * @brief The test seam of label_bitmap.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "label_bitmap.h"

/**
 * @brief Whether a roll can be printed, and its size in dots.
 * @param roll  the roll
 * @param w     out: dots across, or NULL
 * @param cols  out: image columns, or NULL
 * @return LABEL_OK, LABEL_NO_LABEL (a zero in the record), LABEL_TOO_SMALL
 *         or LABEL_TOO_LARGE
 */
label_err_t label_roll_check(const label_roll_t *roll, uint16_t *w,
                             uint16_t *cols);

/**
 * @brief Size the bitmap for @p roll in the buffer @c b->bits of
 *        @c b->cap bytes and clear it to white, in the T50M Pro's
 *        geometry.
 * @param b     the bitmap; @c bits and @c cap set by the caller
 * @param roll  the roll
 * @return LABEL_OK, a refusal of label_roll_check(), or LABEL_MEMORY
 */
label_err_t label_bmp_init(label_bmp_t *b, const label_roll_t *roll);

/**
 * @brief Bytes the bitmap of @p roll takes, 0 for a roll that is refused.
 * @param roll  the roll
 * @return @c cols * 48
 */
size_t label_bmp_bytes(const label_roll_t *roll);

/**
 * @brief Set the dot at reading (x, y) black; a dot outside the label is
 *        dropped.
 * @param b  the bitmap
 * @param x  from the left edge, dots
 * @param y  from the top edge, dots
 */
void label_px(label_bmp_t *b, int x, int y);

/**
 * @brief Whether the dot at reading (x, y) is black.
 * @param b  the bitmap
 * @param x  from the left edge, dots
 * @param y  from the top edge, dots
 * @return false outside the label
 */
bool label_px_at(const label_bmp_t *b, int x, int y);
