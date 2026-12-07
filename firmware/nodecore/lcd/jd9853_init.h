/*
 * SPDX-FileCopyrightText: 2022-2023 Espressif Systems (Shanghai) CO LTD
 * SPDX-License-Identifier: Apache-2.0
 */
/**
 * @file
 * @brief The JD9853 set-up of the Waveshare ESP32-C6-Touch-LCD-1.47's
 *        172 x 320 panel: 33 commands, the vendor's register writes from
 *        sleep out (0x11, then 120ms) to display on (0x29), RGB565 (0x3A =
 *        0x05) and the window of columns 34 to 205, rows 0 to 319.
 *
 * The bytes are those of vendor_specific_init_default[] in
 * esp_lcd_jd9853.c of Waveshare's ESP32-C6-Touch-LCD-1.47 repository
 * (github.com/waveshareteam/ESP32-C6-Touch-LCD-1.47,
 * examples/factory/components/esp_lcd_jd9853), which carries Espressif's
 * copyright and the Apache License 2.0 (NOTICE).  The waits are the
 * file's.  Whether the panel's picture under them matches the vendor's
 * demo (gamma, colours) has not run on hardware.  Included by jd9853.c.
 */
#pragma once

#include <stdint.h>

/** @brief One set-up command: its bytes and the wait after it. */
typedef struct {
    uint8_t cmd;       /**< the command */
    uint8_t len;       /**< its parameter bytes */
    uint8_t ms;        /**< the wait after it, ms */
    uint8_t data[32];  /**< the parameters */
} jd9853_cmd_t;

/** @brief The commands, in the order the panel takes them. */
static const jd9853_cmd_t k_jd9853_init[] = {
    { 0x11u, 0u, 120u, { 0 } },
    { 0xDFu, 2u, 0u, { 0x98u, 0x53u } },
    { 0xDFu, 2u, 0u, { 0x98u, 0x53u } },
    { 0xB2u, 1u, 0u, { 0x23u } },
    { 0xB7u, 4u, 0u, { 0x00u, 0x47u, 0x00u, 0x6Fu } },
    { 0xBBu, 6u, 0u, { 0x1Cu, 0x1Au, 0x55u, 0x73u, 0x63u, 0xF0u } },
    { 0xC0u, 2u, 0u, { 0x44u, 0xA4u } },
    { 0xC1u, 1u, 0u, { 0x16u } },
    { 0xC3u, 8u, 0u, { 0x7Du, 0x07u, 0x14u, 0x06u, 0xCFu, 0x71u, 0x72u,
                       0x77u } },
    { 0xC4u, 12u, 0u, { 0x00u, 0x00u, 0xA0u, 0x79u, 0x0Bu, 0x0Au, 0x16u,
                        0x79u, 0x0Bu, 0x0Au, 0x16u, 0x82u } },
    { 0xC8u, 32u, 0u, { 0x3Fu, 0x32u, 0x29u, 0x29u, 0x27u, 0x2Bu, 0x27u,
                        0x28u, 0x28u, 0x26u, 0x25u, 0x17u, 0x12u, 0x0Du,
                        0x04u, 0x00u, 0x3Fu, 0x32u, 0x29u, 0x29u, 0x27u,
                        0x2Bu, 0x27u, 0x28u, 0x28u, 0x26u, 0x25u, 0x17u,
                        0x12u, 0x0Du, 0x04u, 0x00u } },
    { 0xD0u, 5u, 0u, { 0x04u, 0x06u, 0x6Bu, 0x0Fu, 0x00u } },
    { 0xD7u, 2u, 0u, { 0x00u, 0x30u } },
    { 0xE6u, 1u, 0u, { 0x14u } },
    { 0xDEu, 1u, 0u, { 0x01u } },
    { 0xB7u, 5u, 0u, { 0x03u, 0x13u, 0xEFu, 0x35u, 0x35u } },
    { 0xC1u, 3u, 0u, { 0x14u, 0x15u, 0xC0u } },
    { 0xC2u, 2u, 0u, { 0x06u, 0x3Au } },
    { 0xC4u, 2u, 0u, { 0x72u, 0x12u } },
    { 0xBEu, 1u, 0u, { 0x00u } },
    { 0xDEu, 1u, 0u, { 0x02u } },
    { 0xE5u, 3u, 0u, { 0x00u, 0x02u, 0x00u } },
    { 0xE5u, 3u, 0u, { 0x01u, 0x02u, 0x00u } },
    { 0xDEu, 1u, 0u, { 0x00u } },
    { 0x35u, 1u, 0u, { 0x00u } },
    { 0x3Au, 1u, 0u, { 0x05u } },
    { 0x2Au, 4u, 0u, { 0x00u, 0x22u, 0x00u, 0xCDu } },
    { 0x2Bu, 4u, 0u, { 0x00u, 0x00u, 0x01u, 0x3Fu } },
    { 0xDEu, 1u, 0u, { 0x02u } },
    { 0xE5u, 3u, 0u, { 0x00u, 0x02u, 0x00u } },
    { 0xDEu, 1u, 0u, { 0x00u } },
    { 0x29u, 0u, 0u, { 0 } },
};
