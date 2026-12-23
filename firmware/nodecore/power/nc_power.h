/**
 * @file nc_power.h
 * @brief The node core's power hardware: the cell's ADC read through the
 *        board's divider (NC_PIN_BAT, NC_BAT_DIVIDER) and the power latch
 *        of the boards that have one (NC_BOARD_LATCH, NC_PIN_HOLD).  The
 *        decisions are shared/ncore's (ncore_policy.h).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "nc_board.h"

/** @brief Samples averaged per cell reading. */
#define NC_BAT_SAMPLES 16u

/**
 * @brief Set up the cell's ADC channel at 12dB with the curve-fitting
 *        calibration.  Does nothing on a board without a cell pin, and
 *        nothing once set up.
 */
void nc_bat_init(void);

/**
 * @brief One cell reading: NC_BAT_SAMPLES samples averaged, through the
 *        board's divider.  Any task may call it: a mutex takes one reading
 *        at a time.
 * @return the cell, mV; NCORE_BAT_ERR without the channel, without its
 *         calibration, or when a sample failed
 */
uint16_t nc_bat_read(void);

/**
 * @brief Hold the board's power on: the latch pin driven high.  Does
 *        nothing without a latch.
 */
void nc_power_hold(void);

/**
 * @brief Release the latch: on the cell the board goes dark; on USB it
 *        runs on (ncore_off_effect()).  Does nothing without a latch.
 */
void nc_power_release(void);
