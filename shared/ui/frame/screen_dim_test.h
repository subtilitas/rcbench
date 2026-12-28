/**
 * @file
 * @brief The test seam of screen_dim.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "screen_dim.h"

/**
 * @brief The first fact that keeps Dim after's minutes from running.
 * @param facts  this frame's facts; NULL waits as for no link
 * @return SHOT_IDLE, or the gate's first fact, never SHOT_WAIT_CARD_FAULT
 */
shot_wait_t screen_dim_wait(const shot_facts_t *facts);

/**
 * @brief Awake, nothing held, the minutes counted from @p now_ms.
 * @param d       the state
 * @param now_ms  the clock, ms
 */
void screen_dim_init(screen_dim_t *d, uint32_t now_ms);

/**
 * @brief Whether the backlight is dim.
 * @param d  the state
 * @return true between the step that dimmed it and the next wake
 */
bool screen_dim_is_dim(const screen_dim_t *d);
