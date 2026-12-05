/**
 * @file rpbb_dac.h
 * @brief The limit DAC of the rpbb board: MCP4728 at 60h on the PIO I2C
 *        bus DSDA GPIO34 / DSCL GPIO35 (PIO0, 100kHz), its four trip
 *        levels and their read-back (rpbb_limits.h).
 *
 * Every 1ms (core 0 main loop) the levels follow the targets and the
 * output voltages: ILIMk from the current trip (16.0A unless set lower),
 * VLIMk from rpbb_vlim_track().  When a code changes, a Multi-Write of
 * all four channels (VDD reference, gain 1, EEPROM untouched) and a full
 * read-back follow; every 100ms the read-back runs again.  A read-back
 * whose four input registers match the codes, the reference and the gain
 * arms both converters' trip lines on core 1 and hands it the VOUT_PRE
 * trip levels (rpbb_core1_set_levels_armed(), rpbb_core1_set_vtrip()); a
 * NAK or any difference disarms them and makes the next poll write all
 * four channels again.  LDAC is tied low on the board, so
 * each output follows at the acknowledge of its last byte.
 *
 * No converter runs in this image, so the targets are 0V: VLIM 1.50V,
 * ILIM 16.0A.  The CC6905 zero is 1.650V until calibrated.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_DAC_H
#define RPBB_DAC_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief State of the limit DAC for the console. */
typedef struct {
    uint16_t codes[4];   /**< codes written, A to D */
    int32_t ilim_ma[2];  /**< current trips, mA */
    int32_t vlim_mv[2];  /**< VOUT_PRE trip levels, mV */
    bool verified;       /**< last read-back matched */
    bool bus_ok;         /**< the PIO bus is set up */
    uint32_t writes;     /**< Multi-Writes sent */
    uint32_t naks;       /**< transfers without acknowledge */
    uint32_t mismatches; /**< read-backs that did not match */
} rpbb_dac_state_t;

/**
 * @brief Set up the PIO bus; the first rpbb_dac_poll() writes the levels.
 * @return false when the PIO block had no free state machine or space
 */
bool rpbb_dac_init(void);

/**
 * @brief Follow the levels; writes and reads back as needed.
 * @param now_us time, us
 */
void rpbb_dac_poll(uint32_t now_us);

/**
 * @brief Current trip of converter @p conv.
 * @param conv 0 or 1
 * @param ma   trip current, mA (above 16000 counts as 16000)
 */
void rpbb_dac_set_ilim(unsigned conv, int32_t ma);

/**
 * @brief Targets of converter @p conv for the VLIM order.
 * @param conv     0 or 1
 * @param final_mv final target, mV
 * @param now_mv   present (ramped) target, mV
 */
void rpbb_dac_set_target(unsigned conv, int32_t final_mv, int32_t now_mv);

/**
 * @brief The DAC state.
 * @param s copy
 */
void rpbb_dac_state(rpbb_dac_state_t *s);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_DAC_H */
