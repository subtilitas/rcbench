/**
 * @file
 * @brief The M5Stack Dial v1.1 in the names the Dial's files use
 *        (dial_board.h); the facts and pins are the node core's
 *        nc_board_m5dial.h.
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

/** @brief GPIO numbers (nc_board_m5dial.h). @{ */
#define DIAL_PIN_HOLD      NC_PIN_HOLD      /**< power latch */
#define DIAL_PIN_ENC_A     NC_PIN_ENC_A     /**< encoder channel A */
#define DIAL_PIN_ENC_B     NC_PIN_ENC_B     /**< encoder channel B */
#define DIAL_PIN_BTN       NC_PIN_BTN       /**< the screen button */
#define DIAL_PIN_STAMP_BTN NC_PIN_STAMP_BTN /**< the Stamp-S3A's button */
#define DIAL_PIN_BUZZER    NC_PIN_BUZZER    /**< buzzer */
#define DIAL_PIN_LCD_DC    NC_PIN_LCD_DC    /**< GC9A01 data/command */
#define DIAL_PIN_LCD_MOSI  NC_PIN_LCD_MOSI  /**< GC9A01 data */
#define DIAL_PIN_LCD_SCLK  NC_PIN_LCD_SCLK  /**< GC9A01 clock */
#define DIAL_PIN_LCD_CS    NC_PIN_LCD_CS    /**< GC9A01 chip select */
#define DIAL_PIN_LCD_RST   NC_PIN_LCD_RST   /**< GC9A01 reset */
#define DIAL_PIN_LCD_BL    NC_PIN_LCD_BL    /**< backlight */
#define DIAL_PIN_I2C_SDA   NC_PIN_I2C_SDA   /**< internal I2C data */
#define DIAL_PIN_I2C_SCL   NC_PIN_I2C_SCL   /**< internal I2C clock */
#define DIAL_PIN_TOUCH_INT NC_PIN_TOUCH_INT /**< FT3267 interrupt */
#define DIAL_PIN_MARK      NC_PIN_MARK      /**< the test hooks' mark */
/** @} */
