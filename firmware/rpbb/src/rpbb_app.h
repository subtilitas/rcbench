/**
 * @file rpbb_app.h
 * @brief Core 0's side of the running rpbb firmware: the supervision of
 *        both converters (rpbb_sup.h) on the hardware.
 *
 * rpbb_app_poll() runs from the core 0 main loop.  Each call:
 *
 * 1. takes core 1's latest state (rpbb_core1_view(), at most 0.64ms old)
 *    and the limit DAC's arming;
 * 2. runs rpbb_sup_step() with both I2C target interrupts masked
 *    (all core 0 interrupts, for the few microseconds of the step);
 * 3. takes an I2C block off the bus or back onto it when its EN input
 *    changed (rpbb_host_listen());
 * 4. drives NINT1 / NINT2 (open drain: low while the indication is
 *    active, released otherwise);
 * 5. hands the DAC its targets and core 1 the commands
 *    (rpbb_core1_command()).
 *
 * The main loop also runs the limit DAC (rpbb_dac_poll()); each read-back
 * result goes to rpbb_app_dac_result() for the count of failures in a
 * row.  A DAC transfer blocks the main loop for up to about 3.6ms; EN
 * low stops the converter within one control tick on core 1, the
 * register reset and the bus release follow at the next call.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_APP_H
#define RPBB_APP_H

#include <stdbool.h>
#include <stdint.h>

#include "rpbb_sup.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Start the supervision; call after core 1 ticks.
 */
void rpbb_app_init(void);

/**
 * @brief One supervision step.
 */
void rpbb_app_poll(void);

/**
 * @brief Count a DAC read-back result.
 * @param failed bit k: converter k's channels failed
 */
void rpbb_app_dac_result(uint8_t failed);

/**
 * @brief Console: connect output @p k while its converter is not started
 *        (legs stay off).
 * @param k       0 or 1
 * @param connect true for DCON high
 */
void rpbb_app_set_connect_test(unsigned k, bool connect);

/**
 * @brief The supervision state, for the console.
 * @return the state
 */
const rpbb_sup_t *rpbb_app_sup(void);

/**
 * @brief The last commands handed to core 1, for the console.
 * @return the commands
 */
const rpbb_cmds_t *rpbb_app_cmds(void);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_APP_H */
