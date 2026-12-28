/**
 * @file
 * @brief The test seam of ui_keypad.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_keypad.h"

/**
 * @brief The face of the digits and the point: the largest of 20 x 36,
 *        16 x 28, 12 x 24 and 10 x 20 whose cell fits a digit key with 6px
 *        on each side, else 8 x 16.  Over SUPPLY's 620 x 476px a key is
 *        145 x 76px and takes 20 x 36.
 * @param k The keypad, opened.
 * @return The face; 8 x 16 for NULL.
 */
const gfx_font_t *ui_keypad_digit_font(const ui_keypad_t *k);

/**
 * @brief The face of the word keys (DEL, CLR, CANCEL, OK, +/-) in the
 *        language shown: the largest of 20 x 36, 16 x 28, 12 x 24 and
 *        10 x 20, never larger than ui_keypad_digit_font(), in which every
 *        one of them fits its key with 6px each side, so the words of one
 *        keypad share one face; else 8 x 16.
 * @param k The keypad, opened.
 * @return The face; 8 x 16 for NULL.
 */
const gfx_font_t *ui_keypad_word_font(const ui_keypad_t *k);

/**
 * @brief The range line of the keypad's header: "3.30 to 21.00V", the
 *        unit joined to a symbol and after a space to a word
 *        (ui_unit_gap()), with the keypad's decimals.  A pin word
 *        (ui_unit_is_prefix()) leads: "GPIO 0 to 54".
 * @param k The keypad.
 * @param buf Takes the line.
 * @param n Bytes at @p buf.
 * @return @p buf; "" for a NULL @p k, @p buf or a zero @p n.
 */
const char *ui_keypad_range(const ui_keypad_t *k, char *buf, size_t n);
