/**
 * @file
 * @brief The test seam of plane_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "plane_screen.h"

/** @brief Repaint it on the next frame. */
void plane_screen_invalidate(void);

/** @brief The page showing. @return A plane_page_t. */
plane_page_t plane_screen_page(void);

/** @brief What covers it.
 *  @return A plane_pop_t, the one for none while nothing does. */
plane_pop_t plane_screen_pop(void);

/** @brief The position chosen on PLANE. @return It; PLANE_K_NONE without. */
plane_key_t plane_screen_chosen(void);

/** @brief Whether SCAN waits for labels. @return true until END SCAN. */
bool plane_screen_scanning(void);
