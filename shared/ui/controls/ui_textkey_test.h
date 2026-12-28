/**
 * @file
 * @brief The test seam of ui_textkey.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_textkey.h"

/**
 * @brief The editor's key that types @p ch, and the layer it is on.
 * @param ch    A printable ASCII character but the space, 0x21 to 0x7E.
 * @param layer Takes the layer; NULL is allowed.
 * @return The key, 10 to UI_TK_DEL - 1; -1 for any other character.
 */
int ui_textkey_editor_key(char ch, ui_textkey_layer_t *layer);

/**
 * @brief The editor's key that leads from layer @p from towards layer
 *        @p to: UI_TK_SHIFT within the letters and within the marks,
 *        UI_TK_LAYER between the two.
 * @param from The layer shown.
 * @param to   The layer wanted.
 * @param next Takes the layer the key shows; NULL is allowed.
 * @return The key; -1 when @p from is @p to or either is out of range.
 */
int ui_textkey_editor_step(ui_textkey_layer_t from, ui_textkey_layer_t to,
                           ui_textkey_layer_t *next);

/**
 * @brief A key's label as a name keyboard shows it.
 * @param key The key.
 * @return The label, or "" for one out of range.
 */
const char *ui_textkey_label(int key);

/**
 * @brief A key's label as @p k shows it.
 * @param k   The keyboard.
 * @param key The key.
 * @return "*" for UI_TK_MARK in a search, "/" for UI_TK_DOT for a folder,
 *         the layer's character on a Wi-Fi keyboard and in the editor, ""
 *         for a blank key and the editor's digit row, the editor's ENTER,
 *         "<-", "->" and DONE, a file name's "<-" and "->", else
 *         ui_textkey_label().
 */
const char *ui_textkey_key_label(const ui_textkey_t *k, int key);

/**
 * @brief The face of the character keys: the largest of 20 x 36, 16 x 28,
 *        12 x 24 and 10 x 20 whose cell fits a character key with 4px on
 *        each side, else 8 x 16.  Over the WI-FI screen's 1008 x 484px a
 *        key is 93 x 71px and takes 20 x 36.
 * @param k The keyboard, opened.
 * @return The face; 8 x 16 for NULL.
 */
const gfx_font_t *ui_textkey_char_font(const ui_textkey_t *k);

/**
 * @brief The face of the word keys (the bottom row, DEL, and the Wi-Fi
 *        layer keys) in the language shown: the largest of 20 x 36,
 *        16 x 28, 12 x 24 and 10 x 20, never larger than
 *        ui_textkey_char_font(), in which every one of them fits its key
 *        with 4px each side, in every state it can show (SHOW and HIDE,
 *        ABC, abc, 123 and #+=), so the words of one keyboard share one face
 *        and a press does not change it; else 8 x 16.
 * @param k The keyboard, opened.
 * @return The face; 8 x 16 for NULL.
 */
const gfx_font_t *ui_textkey_word_font(const ui_textkey_t *k);
