/**
 * @file
 * @brief The Pico header's catalogue, shape and pads: a module of the Pico
 *        form factor, wired by hand.  The rbmod carrier holds the same module
 *        and shares the shape and the pads.
 *
 * SPDX-License-Identifier: MIT
 */

#include "out_board_pico.h"

#include <stddef.h>

#include "link_pages.h"

/**
 * @brief The header, in GPIO order.
 *
 * GP23 to GP25 and GP29 are missing because the Pico form factor does not bring
 * them out: on the module GP23 is the MODE pin of the MP28164 power converter,
 * GP24 senses VBUS, GP25 drives LED1 and GP29 senses VSYS.
 * outbind_reserved_mask() reserves every pin the catalogue leaves out, so those
 * four and every number from GP30 up are refused.  The pad numbers are the ones
 * printed on the board so an operator counting pads and an operator reading
 * GPIOs arrive at the same pin.
 *
 * The reserved six are the IOmcu's: GP3 carries the safety heartbeat
 * in from the panel, and GP8 to GP12 are the CAN (Controller Area Network)
 * controller's interrupt and its SPI (Serial Peripheral Interface) bus.
 * firmware/iomcu/include/iomcu_pins.h assigns the same pins for the drivers
 * that use them; the IOmcu reserves the union of both, so the two
 * disagreeing costs a pin rather than the safety line.
 */
const outbind_pin_t outbind_pico_pins[OUTBIND_PICO_PIN_COUNT] = {
    {  0,  1, false, OUTBIND_HOLD_NONE, NULL },
    {  1,  2, false, OUTBIND_HOLD_NONE, NULL },
    {  2,  4, false, OUTBIND_HOLD_NONE, NULL },
    {  3,  5, true,  OUTBIND_HOLD_HEARTBEAT, "heartbeat" },
    {  4,  6, false, OUTBIND_HOLD_NONE, NULL },
    {  5,  7, false, OUTBIND_HOLD_NONE, NULL },
    {  6,  9, false, OUTBIND_HOLD_NONE, NULL },
    {  7, 10, false, OUTBIND_HOLD_NONE, NULL },
    {  8, 11, true,  OUTBIND_HOLD_CAN, "CAN INT" },
    {  9, 12, true,  OUTBIND_HOLD_CAN, "CAN CS" },
    { 10, 14, true,  OUTBIND_HOLD_CAN, "CAN SCK" },
    { 11, 15, true,  OUTBIND_HOLD_CAN, "CAN MOSI" },
    { 12, 16, true,  OUTBIND_HOLD_CAN, "CAN MISO" },
    { 13, 17, false, OUTBIND_HOLD_NONE, NULL },
    { 14, 19, false, OUTBIND_HOLD_NONE, NULL },
    { 15, 20, false, OUTBIND_HOLD_NONE, NULL },
    { 16, 21, false, OUTBIND_HOLD_NONE, NULL },
    { 17, 22, false, OUTBIND_HOLD_NONE, NULL },
    { 18, 24, false, OUTBIND_HOLD_NONE, NULL },
    { 19, 25, false, OUTBIND_HOLD_NONE, NULL },
    { 20, 26, false, OUTBIND_HOLD_NONE, NULL },
    { 21, 27, false, OUTBIND_HOLD_NONE, NULL },
    { 22, 29, false, OUTBIND_HOLD_NONE, NULL },
    { 26, 31, false, OUTBIND_HOLD_NONE, NULL },
    { 27, 32, false, OUTBIND_HOLD_NONE, NULL },
    { 28, 34, false, OUTBIND_HOLD_NONE, NULL },
};

/**
 * @brief The Pico form factor: 51.00 x 21.00mm, forty pads on 2.54mm, twenty
 *        a side, pad 1 at the bottom left with the numbers running away from
 *        it.
 *
 * The outline's own numbers.  The board drawing the IOmcu serves
 * places its pads on the same grid, and the picker refuses a drawing that
 * does not (board_drawing_agrees()).
 */
const outbind_shape_t outbind_pico_shape = {
    5100u, 2100u, 254u, 161u, 20u, (uint8_t)LINK_SH_BOTTOM_LEFT,
};

/**
 * @brief The pads that are not pins, in pad order.
 *
 * VSYS carries no voltage here because it does not have one: it is the input
 * rail and follows whatever feeds it, which on the bring-up module is USB
 * and on a bench could be anything. A number that is only sometimes true is
 * worse on this screen than no number.
 */
const outbind_pad_t outbind_pico_pads[OUTBIND_PICO_PAD_COUNT] = {
    {  3, LINK_PAD_GROUND, 0  },
    {  8, LINK_PAD_GROUND, 0  },
    { 13, LINK_PAD_GROUND, 0  },
    { 18, LINK_PAD_GROUND, 0  },
    { 23, LINK_PAD_GROUND, 0  },
    { 28, LINK_PAD_GROUND, 0  },
    { 30, LINK_PAD_OTHER,  0  },   /* RUN */
    { 33, LINK_PAD_GROUND, 0  },
    { 35, LINK_PAD_POWER,  33 },   /* VREF, the ADC reference */
    { 36, LINK_PAD_POWER,  33 },   /* 3V3 */
    { 37, LINK_PAD_OTHER,  0  },   /* 3V3_EN */
    { 38, LINK_PAD_GROUND, 0  },
    { 39, LINK_PAD_POWER,  0  },   /* VSYS: an input, not a fixed rail */
    { 40, LINK_PAD_POWER,  50 },   /* VBUS */
};
