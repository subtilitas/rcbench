/**
 * @file nc_board_m5dial.h
 * @brief M5Stack Dial v1.1: the knob, an ESP32-S3FN8 (8MB flash, no PSRAM)
 *        with a GC9A01 round display, an FT3267 touch controller, a rotary
 *        encoder, a button, a buzzer and a power latch.
 *
 * Pins from the M5Stack Dial v1.1's documentation, confirmed against the
 * board support package and M5GFX (RESEARCH-DIAL.md, "Pin map").  The
 * battery's reading pin is named by no source and is not used.
 *
 * Included through nc_board.h only.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

/** @brief The board's name, for the console. */
#define NC_BOARD_NAME "M5Stack Dial v1.1"
/** @brief dialknob INFO's hardware value. */
#define NC_BOARD_DK_HW DK_HW_DIAL11
/** @brief The update kind: DEVOTA_ROLE() and BEGIN's kind. */
#define NC_BOARD_KIND BLEOTA_KIND_DIAL
/** @brief Display and touch. @{ */
#define NC_BOARD_LCD   NC_LCD_GC9A01   /**< display, 240 x 240 */
#define NC_BOARD_TOUCH NC_TOUCH_FT5X06 /**< touch: FT3267 */
/** @} */
/** @brief GPIO46 holds the board's power on (NC_PIN_HOLD). */
#define NC_BOARD_LATCH 1
/** @brief No pin reads the cell. @{ */
#define NC_PIN_BAT     (-1) /**< none */
#define NC_BAT_DIVIDER 1    /**< none */
/** @} */

/** @brief GPIO numbers. @{ */
#define NC_PIN_HOLD      46 /**< power latch: high keeps the Dial on */
#define NC_PIN_ENC_A     41 /**< encoder channel A */
#define NC_PIN_ENC_B     40 /**< encoder channel B */
#define NC_PIN_BTN       42 /**< the screen button, low when pressed */
#define NC_PIN_STAMP_BTN 0  /**< the Stamp-S3A's button, low when pressed;
                                 the download mode strap at reset */
#define NC_PIN_BUZZER    3  /**< buzzer, LEDC (LED controller) PWM */
#define NC_PIN_LCD_DC    4  /**< GC9A01 data/command */
#define NC_PIN_LCD_MOSI  5  /**< GC9A01 data */
#define NC_PIN_LCD_SCLK  6  /**< GC9A01 clock */
#define NC_PIN_LCD_CS    7  /**< GC9A01 chip select */
#define NC_PIN_LCD_RST   8  /**< GC9A01 reset, shared with the touch and
                                 RFID parts */
#define NC_PIN_LCD_BL    9  /**< backlight, LEDC PWM */
#define NC_PIN_I2C_SDA   11 /**< internal I2C: touch, RTC, RFID */
#define NC_PIN_I2C_SCL   12 /**< internal I2C clock */
#define NC_PIN_TOUCH_INT 14 /**< FT3267 interrupt, low on a touch */
#define NC_PIN_MARK      1  /**< PORT.B G1: the test hooks' 1ms mark */
/** @} */

/** @brief The display's frame, pixels. @{ */
#define NC_LCD_W 240  /**< width */
#define NC_LCD_H 240  /**< height */
/** @} */
