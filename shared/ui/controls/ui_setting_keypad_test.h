/**
 * @file
 * @brief The test seam of ui_setting_keypad.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_setting_keypad.h"

/**
 * @brief The digits the keypad takes after the point for @p id.
 * @param id The setting.
 * @return As many as its step has, 0 to 3: 0 for a step of 1 or more, 1
 *         for 0.1, 2 for 0.05, 3 for 0.001; 0 for an id out of range.
 */
int ui_setting_keypad_decimals(setting_id_t id);

/**
 * @brief Whether the keypad of @p id carries the +/- key.
 * @param id The setting.
 * @return True for a number whose range reaches below 0, except a pin
 *         (unit "GPIO"), whose one value below 0 is -1, not set, which "-"
 *         reaches.  No setting of today's schema is signed; SERVO's TRIM,
 *         -200 to +200us, is a signed row of its own screen.
 */
bool ui_setting_keypad_signed(setting_id_t id);

/**
 * @brief The GPIOs Sensor SDA can have, from settings_sense_sda_valid().
 * @param buf Where the list goes.
 * @param n The size of @p buf in bytes.
 * @return @p buf, holding the pins in rising order with one space between
 *         ("0 4 6 14 16 18 20 26" for the Pico header), cut at the last pin
 *         that fits whole; "" for a NULL or empty @p buf.
 */
const char *ui_setting_keypad_sda_pins(char *buf, size_t n);

/**
 * @brief The GPIOs Tap pin can have, from settings_tap_pin_valid().
 * @param buf Where the list goes.
 * @param n The size of @p buf in bytes.
 * @return @p buf, holding the pins in rising order with one space between
 *         ("0 1 2 4 5 6 7 13 14 15 16 17 18 19 20 21 22" for the Pico
 *         header), cut at the last pin that fits whole; "" for a NULL or
 *         empty @p buf.
 */
const char *ui_setting_keypad_tap_pins(char *buf, size_t n);

/**
 * @brief The line a setting's keypad shows in place of the range after
 *        refusing @p v inside it.
 * @param id The setting.
 * @param v The value typed.
 * @param buf Where a text with numbers in it goes (the off gap's figures,
 *        the Sensor SDA pins).
 * @param n The size of @p buf in bytes; 64 holds every reason.  A
 *        smaller @p buf holds the text and as many whole pins as fit.
 * @return NULL for a value ui_setting_keypad_takes() takes; otherwise
 *         @p buf holding KEYPAD_WHY_OFF with the row's off_below,
 *         maximum and unit for a value between 0 and off_below, @p buf
 *         holding KEYPAD_WHY_SDA with the pins for a Sensor SDA pin the bus
 *         cannot have, KEYPAD_WHY_TAP with the pins for a Tap pin the
 *         module does not bring out, and KEYPAD_WHY_PDMINI for the other
 *         PD mini pin's GPIO, in the panel's language.
 */
const char *ui_setting_keypad_why(setting_id_t id, float v, char *buf,
                                  size_t n);

/**
 * @brief The notice an OK shows when the value stored is not the one typed:
 *        the setting's label, the value stored and the step, with the
 *        row's unit and decimals ("Dim after: 5min stored, steps of 5min.").
 * @param id  The setting, its value already stored.
 * @param buf Where the text goes.
 * @param n   The size of @p buf in bytes; 96 holds every row's.
 * @return @p buf; "" for a NULL or empty @p buf, and empty for an id out
 *         of range.
 */
const char *ui_setting_keypad_stored(setting_id_t id, char *buf, size_t n);
