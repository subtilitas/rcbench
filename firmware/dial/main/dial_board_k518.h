/**
 * @file
 * @brief The Guition JC3636K518C knob in the names the Dial's files use
 *        (dial_board.h); the facts and pins are the node core's
 *        nc_board_k518.h.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "nc_board.h"

/** @brief INFO's hardware value. */
#define DIAL_BOARD_HW   NC_BOARD_DK_HW
/** @brief The update kind: DEVOTA_ROLE() and BEGIN's kind. */
#define DIAL_BOARD_KIND NC_BOARD_KIND
/** @brief The board's name, for the console. */
#define DIAL_BOARD_NAME NC_BOARD_NAME

/** @brief GPIO numbers (nc_board_k518.h). @{ */
#define DIAL_PIN_BOOT      NC_PIN_BOOT      /**< BOOT */
#define DIAL_PIN_BATT      NC_PIN_BAT       /**< the cell's divider */
#define DIAL_PIN_ENC_CCW   NC_PIN_ENC_CCW   /**< encoder, anticlockwise */
#define DIAL_PIN_ENC_CW    NC_PIN_ENC_CW    /**< encoder, clockwise */
#define DIAL_PIN_TOUCH_INT NC_PIN_TOUCH_INT /**< CST816S interrupt */
#define DIAL_PIN_TOUCH_RST NC_PIN_TOUCH_RST /**< CST816S reset */
#define DIAL_PIN_I2C_SDA   NC_PIN_I2C_SDA   /**< I2C data */
#define DIAL_PIN_I2C_SCL   NC_PIN_I2C_SCL   /**< I2C clock */
#define DIAL_PIN_LCD_SCLK  NC_PIN_LCD_SCLK  /**< ST77916 QSPI clock */
#define DIAL_PIN_LCD_CS    NC_PIN_LCD_CS    /**< ST77916 chip select */
#define DIAL_PIN_LCD_D0    NC_PIN_LCD_D0    /**< ST77916 QSPI data 0 */
#define DIAL_PIN_LCD_D1    NC_PIN_LCD_D1    /**< ST77916 QSPI data 1 */
#define DIAL_PIN_LCD_D2    NC_PIN_LCD_D2    /**< ST77916 QSPI data 2 */
#define DIAL_PIN_LCD_D3    NC_PIN_LCD_D3    /**< ST77916 QSPI data 3 */
#define DIAL_PIN_LCD_RST   NC_PIN_LCD_RST   /**< ST77916 reset */
#define DIAL_PIN_LCD_BL    NC_PIN_LCD_BL    /**< backlight */
/** @} */

/** @brief The display's size in pixels. */
#define DIAL_K518_LCD_SIZE NC_LCD_SIZE
