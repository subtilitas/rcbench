/**
 * @file
 * @brief The Pico header's catalogue, shape and pads, for the board table in
 *        out_bind.c.
 *
 * Private to shared/outputs: everything else reaches the board through
 * outbind_board().
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_OUT_BOARD_PICO_H
#define RCBENCH_OUT_BOARD_PICO_H

#include "out_bind.h"

/** @brief Entries in outbind_pico_pins: the module's 26 header pins. */
#define OUTBIND_PICO_PIN_COUNT 26u

/** @brief Entries in outbind_pico_pads: the header's other 14 pads. */
#define OUTBIND_PICO_PAD_COUNT 14u

/** @brief The header, in GPIO order. */
extern const outbind_pin_t outbind_pico_pins[OUTBIND_PICO_PIN_COUNT];

/** @brief The module's outline and pad grid. */
extern const outbind_shape_t outbind_pico_shape;

/** @brief The pads that are not pins, in pad order. */
extern const outbind_pad_t outbind_pico_pads[OUTBIND_PICO_PAD_COUNT];

#endif /* RCBENCH_OUT_BOARD_PICO_H */
