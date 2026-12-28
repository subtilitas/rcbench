/**
 * @file
 * @brief The test seam of wl_search.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "wl_search.h"

/**
 * @brief The device the screen shows.
 * @return The entry, NULL before the first wl_search_open().
 */
const wls_device_t *wl_search_device(void);

/**
 * @brief Whether the bind question is open.
 * @return True while it shows.
 */
bool wl_search_asking(void);

/**
 * @brief The device the open question binds.
 * @return Its copy as the tap took it; NULL with no question.
 */
const wls_dev_t *wl_search_asked(void);

/**
 * @brief Whether UNBIND takes its hold: the view names a bound device and
 *        no question is open.
 * @return True while it is drawn live.
 */
bool wl_search_unbind_ready(void);

/** @brief Repaint the screen on the next frame of each framebuffer. */
void wl_search_invalidate(void);
