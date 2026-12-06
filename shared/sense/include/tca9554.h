/**
 * @file
 * @brief The TI TCA9554 8-bit I2C I/O expander: its register codec.
 *
 * Written from TI's datasheet SCPS233 (TCA9554, TCA9554A).  Four
 * registers (Table 8-3): 0 Input Port (read only), 1 Output Port, 2
 * Polarity Inversion, 3 Configuration.  A Configuration bit of 1 makes the
 * pin an input, 0 an output.  At power-on every pin is an input and the
 * Output Port reads FFh, so a pin made an output drives high until written
 * low (Table 8-3 defaults).  Address 0x20 with A2 to A0 on GND
 * (Table 8-1); the Waveshare ESP32-S3-Touch-LCD-1.85 Rev2.1 ties all three
 * to GND (U11, schematic sheet 1).
 *
 * The codec holds the Output and Configuration registers as written and
 * gives each change as one register write {reg, value}; the caller sends
 * it.  It writes nothing by itself.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TCA9554_ADDR      0x20u  /**< A2 to A0 on GND */
#define TCA9554_PINS      8u     /**< P0 to P7 */

/** @brief Registers, Table 8-3. */
enum {
    TCA9554_IN  = 0x00,  /**< Input Port, read only */
    TCA9554_OUT = 0x01,  /**< Output Port, FFh at power-on */
    TCA9554_POL = 0x02,  /**< Polarity Inversion, 00h at power-on */
    TCA9554_CFG = 0x03,  /**< Configuration: 1 input, FFh at power-on */
};

/** @brief The registers as written since tca9554_init(). */
typedef struct {
    uint8_t out;  /**< Output Port */
    uint8_t cfg;  /**< Configuration */
} tca9554_t;

/** @brief One register write: the register and its value. */
typedef struct {
    uint8_t reg;  /**< TCA9554_OUT or TCA9554_CFG */
    uint8_t val;  /**< the value */
} tca9554_wr_t;

/**
 * @brief The registers as the part holds them after power-on: every pin an
 *        input, the Output Port FFh.
 *
 * @param t The state.
 */
void tca9554_init(tca9554_t *t);

/**
 * @brief Make pins outputs; the others stay as they were.
 *
 * @param t The state.
 * @param mask The pins, bit n for Pn.
 * @param wr Receives the Configuration write.
 * @return false for a NULL argument.
 */
bool tca9554_outputs(tca9554_t *t, uint8_t mask, tca9554_wr_t *wr);

/**
 * @brief Set one output's level.
 *
 * @param t The state.
 * @param pin 0 to 7.
 * @param high true drives it high.
 * @param wr Receives the Output Port write.
 * @return false for a NULL argument or a pin over 7.
 */
bool tca9554_level(tca9554_t *t, unsigned pin, bool high, tca9554_wr_t *wr);

/**
 * @brief One pin's level in an Input Port reading.
 *
 * @param in The Input Port byte.
 * @param pin 0 to 7.
 * @return true when the pin reads high; false for a pin over 7.
 */
bool tca9554_pin_high(uint8_t in, unsigned pin);

/**
 * @brief Whether a write's bytes are a valid register write: a register the
 *        part takes writes on.
 *
 * @param wr The write.
 * @return true for TCA9554_OUT, TCA9554_POL or TCA9554_CFG.
 */
bool tca9554_wr_ok(const tca9554_wr_t *wr);

#ifdef __cplusplus
}
#endif
