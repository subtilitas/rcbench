/**
 * @file
 * @brief The rsn9 carrier (board 4): an RP2354B (RP2350B die, 2MB flash in
 *        the package) soldered on the remote servo node's carrier, every
 *        lead on a fixed GPIO.
 *
 * The catalogue holds the 9 servo outputs and the 9 receiver inputs, 18
 * pins.  Every other GPIO is an on-board signal (rsn9_pins.h): the link to
 * the display, the heartbeat, both I2C buses, the rail's and the ports'
 * enables, the two analogue inputs, the strap and the LED.  A pin the
 * catalogue leaves out is reserved by outbind_reserved_mask(), so the
 * servo outputs are the only pins a page may name.
 *
 * Pads: the number printed beside each header row, 1 to 9.  J600 (servo
 * outputs) and J700 (receiver inputs) both print the channel number, so
 * S3 and IN3 are both pad 3.  The board carries no shape and no pad list.
 *
 * The roles name no SENSE bus, no PD mini and no tap: I2C0 (SDA GPIO 4,
 * SCL GPIO 1) is no pair of link_sn_pins_pair()'s, and the INA3221s, the
 * HUSB238 and the TPS55285 are the rail controller's (shared/rsn9).
 *
 * Source: rsn9 integration notes, sections 4.4 and 10.1.
 *
 * SPDX-License-Identifier: MIT
 */

#include "out_board_rsn9.h"

#include <stddef.h>

#include "rsn9_pins.h"

const outbind_pin_t outbind_rsn9_pins[OUTBIND_RSN9_PIN_COUNT] = {
    { 16, 2, false, NULL },             /* S2, PWM slice 0 channel A */
    { 17, 2, true,  "RX IN2" },
    { 18, 3, false, NULL },             /* S3, slice 1 channel A */
    { 19, 3, true,  "RX IN3" },
    { 20, 1, false, NULL },             /* S1, slice 2 channel A */
    { 21, 1, true,  "RX IN1" },
    { 22, 5, false, NULL },             /* S5, slice 3 channel A */
    { 23, 5, true,  "RX IN5" },
    { 24, 4, false, NULL },             /* S4, slice 4 channel A */
    { 25, 4, true,  "RX IN4" },
    { 26, 6, false, NULL },             /* S6, slice 5 channel A */
    { 27, 6, true,  "RX IN6" },
    { 28, 7, false, NULL },             /* S7, slice 6 channel A */
    { 29, 7, true,  "RX IN7" },
    { 30, 8, false, NULL },             /* S8, slice 7 channel A */
    { 31, 8, true,  "RX IN8" },
    { 32, 9, false, NULL },             /* S9, slice 8 channel A */
    { 33, 9, true,  "RX IN9" },
};

/** @brief S1 to S9 on J600: one position each, on the servo rail through
 *         the port's switch and shunt. */
static const outbind_conn_t k_conns[] = {
    { "S1", (uint8_t)OUTBIND_CONN_OUT, 1u, { 20u }, { "SERVO RAIL" } },
    { "S2", (uint8_t)OUTBIND_CONN_OUT, 1u, { 16u }, { "SERVO RAIL" } },
    { "S3", (uint8_t)OUTBIND_CONN_OUT, 1u, { 18u }, { "SERVO RAIL" } },
    { "S4", (uint8_t)OUTBIND_CONN_OUT, 1u, { 24u }, { "SERVO RAIL" } },
    { "S5", (uint8_t)OUTBIND_CONN_OUT, 1u, { 22u }, { "SERVO RAIL" } },
    { "S6", (uint8_t)OUTBIND_CONN_OUT, 1u, { 26u }, { "SERVO RAIL" } },
    { "S7", (uint8_t)OUTBIND_CONN_OUT, 1u, { 28u }, { "SERVO RAIL" } },
    { "S8", (uint8_t)OUTBIND_CONN_OUT, 1u, { 30u }, { "SERVO RAIL" } },
    { "S9", (uint8_t)OUTBIND_CONN_OUT, 1u, { 32u }, { "SERVO RAIL" } },
};

/** @brief The receiver inputs and the other connectors and nets. */
static const outbind_other_t k_others[] = {
    { "J700", "RX IN1",     { 21u, OUTBIND_NO_GPIO } },
    { "J700", "RX IN2",     { 17u, OUTBIND_NO_GPIO } },
    { "J700", "RX IN3",     { 19u, OUTBIND_NO_GPIO } },
    { "J700", "RX IN4",     { 25u, OUTBIND_NO_GPIO } },
    { "J700", "RX IN5",     { 23u, OUTBIND_NO_GPIO } },
    { "J700", "RX IN6",     { 27u, OUTBIND_NO_GPIO } },
    { "J700", "RX IN7",     { 29u, OUTBIND_NO_GPIO } },
    { "J700", "RX IN8",     { 31u, OUTBIND_NO_GPIO } },
    { "J700", "RX IN9",     { 33u, OUTBIND_NO_GPIO } },
    { "J820", "LINK UART",  { (uint8_t)RSN9_PIN_UART_TX,
                              (uint8_t)RSN9_PIN_UART_RX } },
    { "J821", "HEARTBEAT",  { (uint8_t)RSN9_PIN_HEARTBEAT, OUTBIND_NO_GPIO } },
    { "J826", "SENSOR I2C", { (uint8_t)RSN9_PIN_I2C0_SDA,
                              (uint8_t)RSN9_PIN_I2C0_SCL } },
    { "",     "RAIL EN",    { (uint8_t)RSN9_PIN_RAIL_EN, OUTBIND_NO_GPIO } },
};

const outbind_roles_t outbind_rsn9_roles = {
    .out        = RSN9_OUT_PINS_INIT,
    .prog       = { OUTBIND_NO_GPIO, OUTBIND_NO_GPIO, OUTBIND_NO_GPIO,
                    OUTBIND_NO_GPIO },
    .sda        = OUTBIND_NO_GPIO,
    .scl        = OUTBIND_NO_GPIO,
    .sda2       = OUTBIND_NO_GPIO,
    .scl2       = OUTBIND_NO_GPIO,
    .pd_tx      = OUTBIND_NO_GPIO,
    .pd_rx      = OUTBIND_NO_GPIO,
    .tap        = OUTBIND_NO_GPIO,
    .prog_5v_en = OUTBIND_NO_GPIO,
    .heartbeat  = (uint8_t)RSN9_PIN_HEARTBEAT,
    .prog_on_outs  = true,
    .prog_dshot    = true,
    .supply_max_mv = 8400u,     /* the converter's REF clamp, F13 */
    .no_encoder    = true,
    .ina        = { .on = false },
    .conns       = k_conns,
    .conn_count  = (uint8_t)(sizeof(k_conns) / sizeof(k_conns[0])),
    .others      = k_others,
    .other_count = (uint8_t)(sizeof(k_others) / sizeof(k_others[0])),
};
