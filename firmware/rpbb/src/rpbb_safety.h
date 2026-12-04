/**
 * @file rpbb_safety.h
 * @brief Core 0's watch over core 1: heartbeat line and watchdog.
 *
 * A repeating timer on core 0 runs every 1ms (alarm interrupt, default
 * priority; the I2C target interrupts stay at their own lowest priority):
 *
 * - rpbb_hb_check() on core 1's tick count (timeout 1ms);
 * - while it holds: HB toggles every 2ms (rpbb_outsw.h), so the external
 *   74LVC1G123 keeps HB_OK high, and the watchdog is fed;
 * - once it fails: all four OE lines high, both DCON lines low, HB stays
 *   low (the monostable drops HB_OK within 10ms, which turns all legs off
 *   in hardware and opens both disconnects), and the watchdog is no
 *   longer fed, so the chip resets 5ms later.  After a watchdog reset
 *   both converters start with OE 0 (decision D13).
 *
 * The timer interrupt runs whatever the console does, so a long console
 * print does not stop the heartbeat.
 *
 * The firmware leaves the RP2350 brown-out detector at its reset
 * settings; a brown-out reset is reported as such (POWMAN CHIP_RESET
 * HAD_BOR).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_SAFETY_H
#define RPBB_SAFETY_H

#include <stdbool.h>

#include "rpbb_fault.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Watchdog timeout, ms. */
#define RPBB_WATCHDOG_MS 5u
/** @brief Period of the core 0 watch, us. */
#define RPBB_WATCH_US 1000

/**
 * @brief Cause of the last reset, from the watchdog and power manager.
 * @return the cause
 */
rpbb_reset_t rpbb_safety_reset_cause(void);

/**
 * @brief Start the watch and the watchdog; call after core 1 ticks.
 * @return true when the timer runs
 */
bool rpbb_safety_start(void);

/**
 * @brief Whether core 1's tick still advances.
 * @return false for good once it stopped for 1ms
 */
bool rpbb_safety_loop_ok(void);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_SAFETY_H */
