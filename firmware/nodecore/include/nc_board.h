/**
 * @file nc_board.h
 * @brief The board a node core image is built for: one header per board
 *        holds its pins and facts, this one picks it from the project's
 *        Kconfig choice.
 *
 * | Kconfig                            | Header               | Board |
 * |------------------------------------|----------------------|-------|
 * | CONFIG_RCNODE_BOARD_C6_ZERO        | nc_board_c6zero.h    | Waveshare ESP32-C6-Zero |
 * | CONFIG_RCNODE_BOARD_ES3C28P        | nc_board_es3c28p.h   | LCDWIKI ES3C28P 2.8" ESP32-S3 |
 * | CONFIG_RCNODE_BOARD_WS185          | nc_board_ws185.h     | Waveshare ESP32-S3-Touch-LCD-1.85 |
 * | CONFIG_RCNODE_BOARD_WS169          | nc_board_ws169.h     | Waveshare ESP32-S3-Touch-LCD-1.69 |
 * | CONFIG_RCBENCH_DIAL_BOARD_M5DIAL   | nc_board_m5dial.h    | M5Stack Dial v1.1 |
 * | CONFIG_RCBENCH_DIAL_BOARD_K518     | nc_board_k518.h      | Guition JC3636K518C |
 *
 * Every board header defines NC_BOARD_NAME, NC_BOARD_LCD (NC_LCD_*),
 * NC_BOARD_TOUCH (NC_TOUCH_*), NC_BOARD_LATCH (1 where a GPIO holds the
 * board's power on), NC_PIN_BAT (-1 where no pin reads the cell) and
 * NC_BAT_DIVIDER, and its pins as NC_PIN_*.  A value naming a protocol
 * constant (RCNODE_BOARD_*, BLEOTA_KIND_*, DK_HW_*) expands where the
 * caller includes that protocol's header.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "sdkconfig.h"

/** @brief Display controllers. @{ */
#define NC_LCD_NONE    0  /**< no display */
#define NC_LCD_ILI9341 1  /**< ILI9341V, 4-wire SPI (serial peripheral interface) */
#define NC_LCD_GC9A01  2  /**< GC9A01, 4-wire SPI, round 240 x 240 */
#define NC_LCD_ST77916 3  /**< ST77916, QSPI (quad SPI), round 360 x 360 */
#define NC_LCD_ST7789  4  /**< ST7789V2, 4-wire SPI, 240 x 280 */
/** @} */

/** @brief Touch controllers. @{ */
#define NC_TOUCH_NONE   0  /**< no touch */
#define NC_TOUCH_FT5X06 1  /**< FT6336G or FT3267: the FT5x06 register map */
#define NC_TOUCH_CST816 2  /**< CST816S or CST816T */
/** @} */

#if CONFIG_RCNODE_BOARD_ES3C28P
#include "nc_board_es3c28p.h"
#elif CONFIG_RCNODE_BOARD_WS185
#include "nc_board_ws185.h"
#elif CONFIG_RCNODE_BOARD_WS169
#include "nc_board_ws169.h"
#elif CONFIG_RCNODE_BOARD_C6_ZERO
#include "nc_board_c6zero.h"
#elif CONFIG_RCBENCH_DIAL_BOARD_K518
#include "nc_board_k518.h"
#elif CONFIG_RCBENCH_DIAL_BOARD_M5DIAL
#include "nc_board_m5dial.h"
#else
#error "no board: set the project's board choice (main/Kconfig.projbuild)"
#endif

#ifndef NC_I2C_SHARED
/** @brief 1 where the touch controller and the role's sensors share one
 *         I2C bus that the node opens once; 0 where each opens its own. */
#define NC_I2C_SHARED 0
#endif

#ifndef NC_BAT_ATTEN
/** @brief The ADC's attenuation on the cell's pin (nc_power.c). */
#define NC_BAT_ATTEN ADC_ATTEN_DB_12
#endif
