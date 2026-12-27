/**
 * @file
 * @brief The servo node(9x)'s hardware layer (IOMCU_BOARD=rsn9): pad set-up,
 *        the VIN and RAIL sampler with its cutoff, the rail and port
 *        enables, both I2C buses, and the rsn9_hw_t the rail controller
 *        runs on.
 *
 * Built into every image; the functions exist on the rsn9 image only, and
 * main.c calls them under IOMCU_BOARD_RSN9.  The rules are the rsn9
 * integration notes' (section 10.1, F1 to F13); the arithmetic is in
 * shared/outputs/include/rsn9_pins.h and host-tested in
 * test_board_fix_rsn9.
 *
 * The rail controller (shared/rsn9/rsn9_rail.h) runs on rsn9_hw() from
 * iomcu_rsn9.c.  rsn9_hw()->rail_en() takes RAIL_EN high only on an A4
 * chip, with the sampler running, the watchdog enabled, no cut latched,
 * and the latest pair reading VIN at 8.0V or more and RAIL at 9.0V or
 * less, and answers false otherwise.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_IOMCU_RSN9_HW_H
#define RCBENCH_IOMCU_RSN9_HW_H

#include <stdbool.h>
#include <stdint.h>

#if defined(IOMCU_BOARD_RSN9) && IOMCU_BOARD_RSN9

#include "link_dev.h"
#include "rsn9_rail.h"

/**
 * @brief Every pad of the carrier set as section 10.1 asks, RAIL_EN and
 *        PORT_EN1 to 9 low, the LED off: the first statement of main().
 *
 * F2: GPIO 42 and 46 analogue, no pulls, input buffer off.  F3: CRIT_N's
 * pull-down on, GPIO 37 an input with its pull-down.  F4: no pulls on
 * GPIO 1, 4, 34, 39 and 36.  F5: 12mA on the four I2C pins.  F12: 12mA on
 * S1 to S9.  SW_FITTED an input with its pull-up; the pins not connected
 * inputs with their pull-downs.
 */
void rsn9_pins_off(void);

/**
 * @brief The chip's stepping read into IDENTITY registers 7 and 8, the
 *        PIO blocks at GPIO base 16, both I2C blocks at 400kHz, and the
 *        sampler started.
 *
 * @param identity  The IDENTITY registers.
 */
void rsn9_boot(uint16_t *identity);

/**
 * @brief Whether the chip is of a stepping before A4: nothing is driven.
 *
 * @return true on a refused chip.
 */
bool rsn9_chip_refused(void);

/**
 * @brief The link refuses every write that drives on a refused chip.
 *
 * @param d  The link device.
 */
void rsn9_link(link_dev_t *d);

/**
 * @brief STATUS's fault bits of the carrier: the chip's stepping.
 *
 * @return LINK_FAULT_* bits.
 */
uint16_t rsn9_faults(void);

/**
 * @brief RAIL_EN and every PORT_EN low: the gate's off edge.
 */
void rsn9_off(void);

/**
 * @brief Once a pass: the LED, and GPIO 37's pull-down by F3.
 *
 * @param now         The pass's clock, ms.
 * @param last_rx_ms  When the link last took a frame, ms; 0 before the first.
 */
void rsn9_pass(uint32_t now, uint32_t last_rx_ms);

/**
 * @brief Before a flash window, in which no interrupt runs: RAIL_EN low
 *        with RSN9_CUT_WINDOW latched while the rail is on, since the
 *        sampler's cutoff (F1) cannot act for up to 42ms.
 */
void rsn9_window(void);

/**
 * @brief The cut the sampler or a flash window latched, until the rail
 *        enable is called with false.
 *
 * @return RSN9_CUT_* bits.
 */
uint8_t rsn9_cut(void);

/**
 * @brief The board as the rail controller sees it.
 *
 * @return The hardware layer; ctx is not used.
 */
const rsn9_hw_t *rsn9_hw(void);

/**
 * @brief The POWER page's HB_PAUSE: the F8 requests counted and the last
 *        pause (rsn9_power_pause_reg()).
 *
 * @return The register; 0 before the first request.
 */
uint16_t rsn9_pause_reg(void);

/**
 * @brief The ADC_AVDD measured at bring-up: VIN and RAIL and the cutoff
 *        counts of F1 and F13 are worked out for it from now on.  Not kept
 *        over a restart.
 *
 * @param mv  ADC_AVDD, mV.
 * @return    false, nothing changed, outside RSN9_ADC_AVDD_MIN_MV to
 *            RSN9_ADC_AVDD_MAX_MV.
 */
bool rsn9_avdd_set(uint16_t mv);

/**
 * @brief The ADC_AVDD in force.
 *
 * @return mV; RSN9_ADC_AVDD_MV until rsn9_avdd_set().
 */
uint16_t rsn9_avdd(void);

/**
 * @brief The latest VIN_SENSE and RAIL_SENSE counts, as one pair.
 *
 * @param vin   Receives VIN_SENSE's count.
 * @param rail  Receives RAIL_SENSE's count.
 */
void rsn9_adc_raw(uint16_t *vin, uint16_t *rail);

/** @name rsn9_i2c_probe()'s answers
 *  @{ */
#define RSN9_PROBE_ACK      0  /**< the address acknowledged */
#define RSN9_PROBE_NACK    (-1) /**< no acknowledge */
#define RSN9_PROBE_TIMEOUT (-2) /**< the bus did not move: lines held low */
/** @} */

/**
 * @brief Whether an address acknowledges.  I2C1: a one-byte read, 1,050us
 *        at most; a timeout resets the block.  I2C0: a one-byte write of
 *        register pointer 00h through core 1's queue (sense_i2c_outside()),
 *        2,500us at most; a lost line, a timeout, a wait that ended
 *        without a result and a bus core 1 has not opened all answer
 *        RSN9_PROBE_TIMEOUT.
 *
 * @param bus   0 for I2C0, 1 for I2C1.
 * @param addr  7-bit address.
 * @return      RSN9_PROBE_ACK, RSN9_PROBE_NACK or RSN9_PROBE_TIMEOUT.
 */
int rsn9_i2c_probe(uint8_t bus, uint8_t addr);

/**
 * @brief RAIL_EN as driven.
 *
 * @return true while high.
 */
bool rsn9_rail_en_level(void);

/**
 * @brief Restarts of the sampler after a filled FIFO.
 *
 * @return The count since the start.
 */
uint32_t rsn9_resyncs(void);

#endif /* IOMCU_BOARD_RSN9 */

#endif /* RCBENCH_IOMCU_RSN9_HW_H */
