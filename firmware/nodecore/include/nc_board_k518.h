/**
 * @file nc_board_k518.h
 * @brief Guition JC3636K518C knob: an ESP32-S3R8 (8MB octal PSRAM in the
 *        package) with 16MB flash, an ST77916 round display of 360 x 360
 *        pixels over QSPI, a CST816S touch controller, a two-line encoder
 *        without a push switch, a DRV2605 haptic driver with an LRA (linear
 *        resonant actuator), and a LiPo cell behind a slide switch.
 *
 * Pins from Guition's Arduino demo (esp_panel_board_custom_conf.h of
 * demo_arduino/JC3636K518) and from community firmware for this board; no
 * schematic of Guition's was read for this file.
 *
 * The encoder's lines are measured: a detent pulls the line of its
 * direction low alone (shared/dial/include/dk518_enc.h).
 *
 * Included through nc_board.h only.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

/** @brief The board's name, for the console. */
#define NC_BOARD_NAME "Guition JC3636K518C"
/** @brief dialknob INFO's hardware value. */
#define NC_BOARD_DK_HW DK_HW_K518
/** @brief The update kind: DEVOTA_ROLE() and BEGIN's kind. */
#define NC_BOARD_KIND BLEOTA_KIND_DIAL_K518
/** @brief Display and touch. @{ */
#define NC_BOARD_LCD   NC_LCD_ST77916  /**< display, 360 x 360 */
#define NC_BOARD_TOUCH NC_TOUCH_CST816 /**< touch: CST816S at 0x15 */
/** @} */
/** @brief The CST816S's reset pulse and start, and its auto sleep off
 *         (nc_touch.h). @{ */
#define NC_TP_RST_LOW_MS  10 /**< the reset low, ms */
#define NC_TP_RST_WAIT_MS 50 /**< before the first read, ms */
#define NC_TP_NO_SLEEP    1  /**< a sleeping part gives no I2C answer */
#define NC_TP_LONG_TOUCH  1  /**< no reset of the part's own during a touch:
                                  the 5s and 10s holds of the button */
/** @} */
/** @brief No power latch: a slide switch cuts the cell. */
#define NC_BOARD_LATCH 0
/** @brief The cell through a 10k/10k divider, ADC1 channel 0. @{ */
#define NC_PIN_BAT     1 /**< GPIO1 */
#define NC_BAT_DIVIDER 2 /**< 10kΩ over 10kΩ */
/** @} */

/** @brief GPIO numbers. @{ */
#define NC_PIN_BOOT      0  /**< BOOT, behind the pinhole beside USB-C;
                                 the download mode strap at reset */
#define NC_PIN_ENC_CCW   7  /**< encoder: one low pulse per
                                 anticlockwise detent */
#define NC_PIN_ENC_CW    8  /**< encoder: one low pulse per clockwise
                                 detent */
#define NC_PIN_TP_INT    9  /**< CST816S interrupt, not used */
#define NC_PIN_TP_RST    10 /**< CST816S reset, low active */
#define NC_PIN_I2C_SDA   11 /**< I2C: touch (0x15) and DRV2605 (0x5A) */
#define NC_PIN_I2C_SCL   12 /**< I2C clock */
#define NC_PIN_LCD_SCLK  13 /**< ST77916 QSPI clock */
#define NC_PIN_LCD_CS    14 /**< ST77916 chip select */
#define NC_PIN_LCD_D0    15 /**< ST77916 QSPI data 0 */
#define NC_PIN_LCD_D1    16 /**< ST77916 QSPI data 1 */
#define NC_PIN_LCD_D2    17 /**< ST77916 QSPI data 2 */
#define NC_PIN_LCD_D3    18 /**< ST77916 QSPI data 3 */
#define NC_PIN_LCD_RST   21 /**< ST77916 reset, low active */
#define NC_PIN_HAPTIC_EN 38 /**< DRV2605 enable on V1.0 boards, high on;
                                 V2.0 ties it to 3.3V and uses GPIO38 for
                                 the UART to the ESP32-U4WDH */
#define NC_PIN_LCD_BL    47 /**< backlight, LEDC PWM, high on */
/** @} */

/** @brief The display's size in pixels. */
#define NC_LCD_SIZE 360
/** @brief The display's frame, pixels. @{ */
#define NC_LCD_W NC_LCD_SIZE  /**< width */
#define NC_LCD_H NC_LCD_SIZE  /**< height */
/** @} */
