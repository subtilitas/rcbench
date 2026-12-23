/**
 * @file panel_plane.h
 * @brief The planes on the panel: the render loop's side and the logger
 *        task's side of PLANE's card requests (panel_plane.c).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

/**
 * @brief The render loop's frame: an answer handed to the driver
 *        (plane_ctl.h), the driver ticked, a request handed to the logger.
 */
void panel_plane_frame(void);

/**
 * @brief Run the request handed over, on the logger task; nothing when none
 *        waits.
 */
void panel_plane_card_serve(void);

/**
 * @brief Whether a request is out: handed over and not answered.
 * @return true while one is.
 */
bool panel_plane_busy(void);
