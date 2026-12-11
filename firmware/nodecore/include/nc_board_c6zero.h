/**
 * @file nc_board_c6zero.h
 * @brief Waveshare ESP32-C6-Zero: the power and the balance node, on a
 *        LiPo cell through a CD42 charger board, asleep when idle.
 *
 * Included through nc_board.h only.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

/** @brief The board's name. */
#define NC_BOARD_NAME "Waveshare ESP32-C6-Zero"
/** @brief rcnode INFO's board byte. */
#define NC_BOARD_RCNODE RCNODE_BOARD_C6_ZERO
/** @brief The update kind of the power role. */
#define NC_BOARD_KIND_POWER BLEOTA_KIND_NODE_POWER
/** @brief No display, no touch. @{ */
#define NC_BOARD_LCD   NC_LCD_NONE   /**< display */
#define NC_BOARD_TOUCH NC_TOUCH_NONE /**< touch */
/** @} */
/** @brief The sleep policy runs: the board sleeps on its own. */
#define NC_BOARD_ALWAYS_ON 0
/** @brief No power latch: the cell feeds the board through the CD42. */
#define NC_BOARD_LATCH 0

/** @brief The BOOT key: GPIO9, the strapping pin the key pulls low; once
 *         the node runs, the confirming key of a firmware update over
 *         Bluetooth LE (firmware/devota). */
#define NC_PIN_BOOT 9
/** @brief The power role's I2C bus, 2.2kΩ pull-ups to 3.3V on the node.
 *         @{ */
#define NC_PIN_SDA 19  /**< GPIO19 */
#define NC_PIN_SCL 18  /**< GPIO18 */
/** @} */
/** @brief The battery divider's pin: GPIO3, ADC1 channel 3. */
#define NC_PIN_BAT 3
/** @brief The divider: BAT to 200kΩ to the pin, the pin to 200kΩ to GND. */
#define NC_BAT_DIVIDER 2

/** @brief The status LED: the board's WS2812 RGB LED, its data input on
 *         GPIO8 (firmware/node, node_led.c).  The board feeds the LED with
 *         no switch a GPIO controls, so it draws its own idle current
 *         whether lit or not, asleep or awake.  GPIO8 is a strapping pin:
 *         with GPIO9 high at reset (the BOOT key up) its level does not
 *         change the boot mode. */
#define NC_PIN_LED 8
/** @brief 1: the LED takes its bytes green, red, blue, the WS2812's
 *         order; 0: red, green, blue. */
#define NC_LED_GRB 1
