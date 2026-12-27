/**
 * @file
 * @brief The servo node(9x) (board 4): an RP2354B (RP2350B die, 2MB flash in
 *        the package) soldered on the servo node's carrier, every
 *        lead on a fixed GPIO.
 *
 * The catalogue holds the 9 servo outputs, the 9 receiver inputs and the
 * sensor bus I2C0 (SDA GPIO 4, SCL GPIO 1), 20 pins.  Every other GPIO is
 * an on-board signal (rsn9_pins.h): the link to the display, the
 * heartbeat, I2C1, the rail's and the ports' enables, the two analogue
 * inputs, the strap and the LED.  A pin the catalogue leaves out is
 * reserved by outbind_reserved_mask(), so the servo outputs and the sensor
 * bus are the only pins a page may name, and the roles hold each to its
 * own page.
 *
 * Pads: the number printed beside each header row, 1 to 9.  J600 (servo
 * outputs) and J700 (receiver inputs) both print the channel number, so
 * S3 and IN3 are both pad 3.  GPIO 1 and 4 carry their J826 pin numbers,
 * 2 (SCL) and 3 (SDA).  The board carries no shape and no pad list.
 *
 * The SENSE bus is I2C0, one I2C block's pair (link_sn_pins_pair()).  Core
 * 1's queue runs it, and the rail controller's transactions on it go
 * through that queue ahead of SENSE's (firmware/iomcu/src/sense_i2c.c).
 * The three INA3221s (0x40 to 0x42, ports 1 to 9, 20mΩ shunts) are fitted
 * and watch S1 to S9, as on board 3, read only: their Configuration,
 * critical limits and Mask/Enable are the rail controller's (shared/rsn9),
 * and SENSE reads their shunt and bus registers and nothing else
 * (roles.ina.ro).  The J826 module's INA228 is SENSE's, as on the other
 * boards.  The roles name no PD mini and no tap: the HUSB238 and the
 * TPS55285 are the rail controller's.
 *
 * Source: rsn9 integration notes, sections 4.4 and 10.1.
 *
 * SPDX-License-Identifier: MIT
 */

#include "out_board_rsn9.h"

#include <stddef.h>

#include "link_pages_sense_map.h"
#include "rsn9_pins.h"

const outbind_pin_t outbind_rsn9_pins[OUTBIND_RSN9_PIN_COUNT] = {
    {  1, 2, false, OUTBIND_HOLD_NONE, NULL },  /* SENSE SCL, I2C0, J826 pin 2 */
    {  4, 3, false, OUTBIND_HOLD_NONE, NULL },  /* SENSE SDA, I2C0, J826 pin 3 */
    { 16, 2, false, OUTBIND_HOLD_NONE, NULL },  /* S2, PWM slice 0 channel A */
    { 17, 2, true,  OUTBIND_HOLD_NAMED, "RX IN2" },
    { 18, 3, false, OUTBIND_HOLD_NONE, NULL },  /* S3, slice 1 channel A */
    { 19, 3, true,  OUTBIND_HOLD_NAMED, "RX IN3" },
    { 20, 1, false, OUTBIND_HOLD_NONE, NULL },  /* S1, slice 2 channel A */
    { 21, 1, true,  OUTBIND_HOLD_NAMED, "RX IN1" },
    { 22, 5, false, OUTBIND_HOLD_NONE, NULL },  /* S5, slice 3 channel A */
    { 23, 5, true,  OUTBIND_HOLD_NAMED, "RX IN5" },
    { 24, 4, false, OUTBIND_HOLD_NONE, NULL },  /* S4, slice 4 channel A */
    { 25, 4, true,  OUTBIND_HOLD_NAMED, "RX IN4" },
    { 26, 6, false, OUTBIND_HOLD_NONE, NULL },  /* S6, slice 5 channel A */
    { 27, 6, true,  OUTBIND_HOLD_NAMED, "RX IN6" },
    { 28, 7, false, OUTBIND_HOLD_NONE, NULL },  /* S7, slice 6 channel A */
    { 29, 7, true,  OUTBIND_HOLD_NAMED, "RX IN7" },
    { 30, 8, false, OUTBIND_HOLD_NONE, NULL },  /* S8, slice 7 channel A */
    { 31, 8, true,  OUTBIND_HOLD_NAMED, "RX IN8" },
    { 32, 9, false, OUTBIND_HOLD_NONE, NULL },  /* S9, slice 8 channel A */
    { 33, 9, true,  OUTBIND_HOLD_NAMED, "RX IN9" },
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
    .sda        = (uint8_t)RSN9_PIN_I2C0_SDA,
    .scl        = (uint8_t)RSN9_PIN_I2C0_SCL,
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
    .ina        = {
        .on    = true,
        .part  = 0u,
        .parts = (uint8_t)RSN9_INA_COUNT,
        .watch = { (uint8_t)LINK_SM_WATCH_OUT(0u), (uint8_t)LINK_SM_WATCH_OUT(1u),
                   (uint8_t)LINK_SM_WATCH_OUT(2u), (uint8_t)LINK_SM_WATCH_OUT(3u),
                   (uint8_t)LINK_SM_WATCH_OUT(4u), (uint8_t)LINK_SM_WATCH_OUT(5u),
                   (uint8_t)LINK_SM_WATCH_OUT(6u), (uint8_t)LINK_SM_WATCH_OUT(7u),
                   (uint8_t)LINK_SM_WATCH_OUT(8u) },
        /* Channel k is port k + 1 (0x40 CH1 to CH3, then 0x41, 0x42). */
        .feeds = { 1ull << 20, 1ull << 16, 1ull << 18, 1ull << 24, 1ull << 22,
                   1ull << 26, 1ull << 28, 1ull << 30, 1ull << 32 },
        .shunt_dmohm = (uint16_t)RSN9_SHUNT_DMOHM,
        .crit_ma     = 0u,      /* the rail controller writes the limits */
        .limit_ma    = 0u,
        .ro          = true,
    },
    .conns       = k_conns,
    .conn_count  = (uint8_t)(sizeof(k_conns) / sizeof(k_conns[0])),
    .others      = k_others,
    .other_count = (uint8_t)(sizeof(k_others) / sizeof(k_others[0])),
};
