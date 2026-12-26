/**
 * @file
 * @brief The servo node(9x)'s catalogue and roles, for the board table in
 *        out_bind.c.
 *
 * Private to shared/outputs: everything else reaches the board through
 * outbind_board() and outbind_roles(), and its own pins through
 * rsn9_pins.h.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_OUT_BOARD_RSN9_H
#define RCBENCH_OUT_BOARD_RSN9_H

#include "out_bind.h"

/** @brief Entries in outbind_rsn9_pins: the sensor bus's SCL and SDA, S1
 *         to S9 and IN1 to IN9. */
#define OUTBIND_RSN9_PIN_COUNT 20u

/** @brief The carrier's catalogue, in GPIO order. */
extern const outbind_pin_t outbind_rsn9_pins[OUTBIND_RSN9_PIN_COUNT];

/** @brief The pin of each role on the carrier. */
extern const outbind_roles_t outbind_rsn9_roles;

#endif /* RCBENCH_OUT_BOARD_RSN9_H */
