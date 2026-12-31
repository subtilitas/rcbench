/**
 * @file
 * @brief The browser simulator's example bench: the rbmod carrier V2 with
 *        its outputs, one servo, a PD mini, a card and a servo node, handed
 *        to the screens from the screenshots' fixtures.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "ui_screen.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Put the example in force: after settings_init() and
 *         ui_router_init(). */
void sim_example_init(void);

/** @brief Whether the example is in force.
 *  @return true then */
bool sim_example_on(void);

/**
 * @brief The band's status with the example's IOmcu: the link up and its
 *        capabilities.  Nothing changes while the example is off.
 * @param st the status to change
 */
void sim_example_status(ui_bench_status_t *st);

/**
 * @brief Once a frame: the servo's port and binding to SERVO, the node's
 *        window to SERVO NODE, the bench's state to the card task.
 * @param now_ms the clock, ms
 * @param armed  the bench is ARMED
 */
void sim_example_frame(uint32_t now_ms, bool armed);

#ifdef __cplusplus
}
#endif
