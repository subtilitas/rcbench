/**
 * @file f5b_replay.h
 * @brief An F5B motor run as 20ms windows of the power node, for the
 *        display node's graph suites and golden images.
 *
 * The run: a 10S pack at 40.26V at rest, 195.7A 0.402s after the throttle,
 * falling to 107.5A at 1.548s, -24.9A at the cut (1.799s), 0A from 1.899s;
 * the voltage sags to 34.30V and recovers to 39.42V.  The points were read
 * by hand from a LogView plot posted on rc-network.de (thread "Abstimmung
 * eines F5B Antriebs", 2019-04-20), about ±2A and ±0.05V reading error;
 * between them the values are linear.  Before the throttle the pack rests
 * at 0A and 40.26V; after the last point the values hold.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>

#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Samples in one window: 17 at 1130µs. */
#define F5B_SAMPLES 17

/** @brief The highest current of the run, mA, at F5B_PEAK_MS. @{ */
#define F5B_PEAK_MA 195700
#define F5B_PEAK_MS    402
/** @} */

/**
 * @brief The current at a time.
 * @param t_us µs from the throttle; negative before it.
 * @return µA.
 */
int32_t f5b_ua(int64_t t_us);

/**
 * @brief The bus voltage at a time.
 * @param t_us µs from the throttle.
 * @return mV.
 */
int32_t f5b_mv(int64_t t_us);

/**
 * @brief The window that ends at a time: F5B_SAMPLES samples at 1130µs, the
 *        last 790µs before its end; i_mean, i_max, v_mean and v_min of
 *        them, n F5B_SAMPLES, no flags.
 * @param t_end_us The window's end, µs from the throttle.
 * @param t_node   The header's t_node, µs on the node's clock.
 * @param w        Receives the window.
 */
void f5b_window(int64_t t_end_us, uint32_t t_node, rcnode_pwr_win_t *w);

#ifdef __cplusplus
}
#endif
