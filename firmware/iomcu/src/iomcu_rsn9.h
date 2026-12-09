/**
 * @file
 * @brief The rsn9 carrier's POWER page and rail controller
 *        (IOMCU_BOARD=rsn9): what iomcu_rsn9.c offers beside the rsn_*
 *        functions of iomcu.h, which it implements for board 4.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_IOMCU_RSN9_H
#define RCBENCH_IOMCU_RSN9_H

#include <stdbool.h>
#include <stdint.h>

#if defined(IOMCU_BOARD_RSN9) && IOMCU_BOARD_RSN9

#include "rsn9_rail.h"

/**
 * @brief The rail controller's report.
 *
 * @param st  Receives it.
 */
void rsn9_ctl_status(rsn9_status_t *st);

/**
 * @brief The failure kept for POWER's REASON since the last taken RAIL 1.
 *
 * @return The reason; RSN9_R_NONE for none.
 */
rsn9_reason_t rsn9_ctl_kept(void);

/**
 * @brief Whether the POWER page asks for the rail.
 *
 * @return true while RAIL drives the controller on.
 */
bool rsn9_ctl_requested(void);

/**
 * @brief The bring-up console's test run (rsn9_rail_test()), under the
 *        rules of a RAIL 1 write: a chip of the A4 stepping, a live
 *        heartbeat, the bank SAFE, RAIL 0, and no refusal of
 *        rsn9_power_refusal().
 *
 * @param tests  RSN9_TEST_* bits.
 * @return       0 when started; else a LINK_NACK_* code for the refusal.
 */
uint8_t rsn9_ctl_test(uint8_t tests);

/**
 * @brief Whether a flash window must wait: the controller is in a start,
 *        a start-up test or HOLD (rsn9_power_busy()).
 *
 * @return true then.
 */
bool rsn9_ctl_busy(void);

/**
 * @brief Whether the heartbeat is lost to the controller's own F8 pause in
 *        the rail start the holding programming session's ON began
 *        (rsn9_prog_own_pause()): the session's port step takes the
 *        heartbeat as live then.
 *
 * @return true then.
 */
bool rsn9_ctl_session_pause(void);

#endif /* IOMCU_BOARD_RSN9 */

#endif /* RCBENCH_IOMCU_RSN9_H */
