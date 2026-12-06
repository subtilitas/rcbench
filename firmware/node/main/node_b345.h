/**
 * @file node_b345.h
 * @brief The balance role on an ADXL345 over SPI: the probe at start and
 *        the role's callbacks, which node_bal.c hands over to when the
 *        probe finds the part.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#include "node.h"

/**
 * @brief Looks for an ADXL345 on its SPI pins: DEVID reads 0xE5.  Without
 *        one, the bus and the pins are freed and the analogue path runs.
 *
 * @return true when the part answered; the bus stays set up for it.
 */
bool node_b345_probe(void);

/** @brief The balance role's callbacks for the ADXL345 (node_role_t). */
extern const node_role_t node_b345_role;
