/**
 * @file
 * @brief The test seam of wifi_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "wifi_screen.h"

/** @brief Repaint on the next frame. */
void wifi_screen_invalidate(void);

/**
 * @brief Where the keyboard opens: the body less UI_MARGIN at its sides and
 *        top, ending 4px above the alert band, 1008 x 484px.
 * @return The area, in the screen's coordinates.
 */
gfx_rect_t wifi_screen_key_area(void);

/**
 * @brief The screen's keyboard, open or closed; for tests and the
 *        renderer, which check what a tap typed.
 * @return The keyboard.
 */
const ui_textkey_t *wifi_screen_textkey(void);

/**
 * @brief The line under the rows while a browser may write: the writes so
 *        far, in the singular for one.
 * @param out      takes the line
 * @param n        bytes of @p out
 * @param written  the writes this radio session
 */
void wifi_screen_writes_text(char *out, size_t n, unsigned written);

/**
 * @brief The lines the card's first sentence takes, WF_JOBS_1 and WF_JOBS_2
 *  joined by a space and wrapped once; for tests.
 *
 * @return the lines
 */
int wifi_screen_jobs_lines(void);

/** @brief Repaint PANEL UPDATE on the next frame. */
void update_screen_invalidate(void);
