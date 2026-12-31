/**
 * @file
 * @brief The browser simulator's PLANE card.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The slot: empty, or with the example's card.
 * @param example the example is in force
 */
void sim_plane_init(bool example);

/** @brief Once a frame: PLANE's request, if one waits, run on the card. */
void sim_plane_frame(void);

#ifdef __cplusplus
}
#endif
