/**
 * @file rpbb_dac.h
 * @brief The limit DAC of the rpbb board: MCP4728 at 60h on the PIO I2C
 *        bus DSDA GPIO34 / DSCL GPIO35 (PIO0, 100kHz), its four trip
 *        levels and their read-back (rpbb_limits.h).
 *
 * Every 1ms (core 0 main loop) the levels follow the targets and the
 * output voltages: ILIMk from the current trip (16.0A unless set lower),
 * VLIMk from rpbb_vlim_track() with the targets core 0's supervision
 * gives (rpbb_sup.h: the register target as final target, the running
 * or start target as present target).  When a code changes, a
 * Multi-Write of all four channels (VDD reference, gain 1, EEPROM
 * untouched) and a full read-back follow; every 100ms the read-back runs
 * again.  A converter whose two channels (A, B for converter 1; C, D for
 * converter 2) read back with the codes, the reference and the gain
 * written is armed: core 0 hands core 1 its trip state and its VOUT_PRE
 * trip level.  A NAK, a bus timeout or a difference disarms the
 * converters it concerns (a NAK or timeout both) and makes the next poll
 * write all four channels again; rpbb_dac_poll() reports which, for the
 * count of failures in a row (rpbb_sup_dac_result()).  LDAC is tied low
 * on the board, so each output follows at the acknowledge of its last
 * byte.
 *
 * At 100kHz a write takes about 1.25ms and a read-back about 2.3ms, so a
 * failed read-back is retried about 3.6ms after the last; three failures
 * in a row take about 11ms.  Each byte waits at most 300us for the PIO
 * state machine (mcp4728_i2c_rp2350.h); a stuck state machine counts as
 * a failed transfer and does not block core 0.
 *
 * A latch leaves the levels as they are (owner decision 2026-12-05).
 * During a discharge the ramp sets VLIM (rpbb_dac_set_vlim_override()).
 * The CC6905 zero is 1.650V until calibrated.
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
    bool verified;       /**< last read-back matched on all channels */
    bool armed[2];       /**< both channels of the converter read back */
    int32_t vlim_armed_mv[2]; /**< VLIM level of the last good read-back, mV */
    bool bus_ok;         /**< the PIO bus is set up */
    uint32_t writes;     /**< Multi-Writes sent */
    uint32_t naks;       /**< transfers without acknowledge */
    uint32_t mismatches; /**< read-backs that did not match */
    uint32_t timeouts;   /**< bus waits that ran out */
} rpbb_dac_state_t;

/**
 * @brief Set up the PIO bus; the first rpbb_dac_poll() writes the levels.
 * @return false when the PIO block had no free state machine or space
 */
bool rpbb_dac_init(void);

/**
 * @brief Follow the levels; writes and reads back as needed.
 * @param now_us time, us
 * @param failed set when a transfer ran: bit k for converter k's channels
 *               failed (NAK, timeout or a difference)
 * @return true when a write or read-back ran in this call
 */
bool rpbb_dac_poll(uint32_t now_us, uint8_t *failed);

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
 * @brief VLIM of converter @p conv set by the discharge ramp
 *        (rpbb_dis.h) in place of the tracking; -1 returns to the
 *        tracking, which starts over at the level of the targets.
 * @param conv 0 or 1
 * @param mv   VOUT_PRE trip level, mV, or -1
 */
void rpbb_dac_set_vlim_override(unsigned conv, int32_t mv);

/**
 * @brief The DAC state.
 * @param s copy
 */
void rpbb_dac_state(rpbb_dac_state_t *s);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_DAC_H */
