/**
 * @file
 * @brief The test seam of ui_shot.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_shot.h"

/**
 * @brief Whether a picture is held, waiting or on the popup.
 * @return true from the capture to CANCEL or a save that worked
 */
bool ui_shot_held(void);

/**
 * @brief The picture, for tests.
 * @return its pixels, or NULL with none held
 */
const gfx_color_t *ui_shot_image(void);

/**
 * @brief The preview, for tests.
 * @return its pixels, or NULL with none held
 */
const gfx_color_t *ui_shot_preview(void);

/**
 * @brief The name as typed, for tests and the popup.
 * @return the name without its extension
 */
const char *ui_shot_name(void);

/**
 * @brief The text the popup's status line shows, for tests.
 * @return the text, "" for none
 */
const char *ui_shot_status(void);

/**
 * @brief The popup's keyboard, for tests.
 * @return the keyboard
 */
const ui_textkey_t *ui_shot_keyboard(void);

/**
 * @brief Where a key of the popup's keyboard is, for tests.
 * @param key  the key (ui_textkey.h)
 * @return its rectangle in body coordinates
 */
gfx_rect_t ui_shot_key_rect(int key);
