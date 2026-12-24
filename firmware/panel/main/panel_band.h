/**
 * @file panel_band.h
 * @brief The supply outputs the status band shows (band_supply.h): stepped
 *        by the tasks that own the links, read by the frame task.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>

#include "band_supply.h"
#include "srv_node.h"

/**
 * @brief Control task, at the supply's sample cadence: the SUPPLY screen's
 *        output, the PD mini's or the model's, and the ports' 5V.
 */
void panel_band_supply_step(void);

/**
 * @brief Control task: an OFF of the operator's was taken, so the chip does
 *        not take the output for one in a port's power cycle.
 */
void panel_band_supply_off(void);

/**
 * @brief `blec` task, before the controller's step: the servo node's rail.
 * @param c   The controller.
 * @param now The clock.
 */
void panel_band_node(const srv_node_t *c, uint32_t now);

/**
 * @brief Frame task: every output as last stepped.
 * @param out Receives BAND_SUPPLY_COUNT outputs.
 */
void panel_band_supply(band_supply_t *out);
