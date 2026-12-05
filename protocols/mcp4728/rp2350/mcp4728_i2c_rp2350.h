/**
 * @file mcp4728_i2c_rp2350.h
 * @brief RP2350 bus driver of the MCP4728: an I2C (Inter-Integrated
 *        Circuit) controller on one PIO (programmable input/output) state
 *        machine (mcp4728_i2c.pio), blocking, standard mode.
 *
 * Each byte takes 9 bit times plus the wait for its RX word: about 92us
 * at 100kHz; a write of all four channels (address and 12 bytes) about
 * 1.25ms, a full read (address and 24 bytes) about 2.3ms.  The calls
 * block the calling core for that long; the bus needs its own pull-ups.
 *
 * Bounded waits: each byte record (a START, 8 bits and the acknowledge
 * bit, 10.5 bit times) and each STOP waits at most 30 bit times for the
 * state machine, 300us at 100kHz.  The program has no clock stretching,
 * so a held line does not stop it; the bound covers a state machine that
 * no longer runs.  On a timeout the state machine restarts at its entry
 * with both lines released, and the call returns false.
 *
 * The interface carries no pico-sdk type, so it reads without the SDK.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef MCP4728_I2C_RP2350_H
#define MCP4728_I2C_RP2350_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief One bus. */
typedef struct {
    unsigned pio;     /**< PIO block index */
    unsigned sm;      /**< state machine */
    unsigned offset;  /**< program offset in the PIO block */
    unsigned sda;     /**< SDA GPIO */
    unsigned scl;     /**< SCL GPIO */
    uint32_t wait_us; /**< longest wait for one byte record, us */
    uint32_t timeouts; /**< waits that ran out */
    bool ok;          /**< set up */
} mcp4728_bus_t;

/**
 * @brief Load the program, claim a state machine and release both lines.
 *
 * For pins at GPIO32 and above on an RP2350B the PIO block's GPIO base
 * is set to 16, so the block reaches GPIO16 to GPIO47.
 *
 * @param b      bus
 * @param pio    PIO block index, 0 to 2
 * @param sda    SDA GPIO
 * @param scl    SCL GPIO
 * @param bit_hz bit rate, Hz (100000 for standard mode)
 * @return false when no state machine or program space was free
 */
bool mcp4728_bus_init(mcp4728_bus_t *b, unsigned pio, unsigned sda,
                      unsigned scl, uint32_t bit_hz);

/**
 * @brief START, address with write bit, @p n bytes, STOP.
 * @param b     bus
 * @param addr7 7-bit address
 * @param p     bytes
 * @param n     byte count
 * @return true when the address and every byte were acknowledged; on a
 *         NAK the transfer ends with STOP at once; false on a timeout
 */
bool mcp4728_bus_write(mcp4728_bus_t *b, uint8_t addr7,
                       const uint8_t *p, size_t n);

/**
 * @brief START, address with read bit, @p n bytes (each acknowledged but
 *        the last), STOP.
 * @param b     bus
 * @param addr7 7-bit address
 * @param p     bytes out
 * @param n     byte count, at least 1
 * @return true when the address was acknowledged; false on a timeout
 */
bool mcp4728_bus_read(mcp4728_bus_t *b, uint8_t addr7, uint8_t *p,
                      size_t n);

#ifdef __cplusplus
}
#endif

#endif /* MCP4728_I2C_RP2350_H */
