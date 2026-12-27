/**
 * @file
 * @brief The servo node(9x)'s POWER page and rail controller
 *        (IOMCU_BOARD=rsn9): what iomcu_rsn9.c offers beside the rsn_*
 *        functions of iomcu.h, which it implements for board 4.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_IOMCU_RSN9_H
#define RCBENCH_IOMCU_RSN9_H

#include <stdbool.h>
#include <stddef.h>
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
 * @return true when a flash window must wait.
 */
bool rsn9_ctl_busy(void);

/**
 * @brief The status line (rsn9_kv.h) as it reads now: the controller's
 *        report, POWER registers 0 to 12, RAIL_EN, the cuts, the
 *        heartbeat, CRIT_N and TPS_INT_N.  Reads pins and memory only, no
 *        bus.
 *
 * @param buf Receives the line without its LF; RSN9_KV_BUF bytes.
 * @param cap Its size.
 * @return    The length; 0 when it does not fit.
 */
size_t rsn9_ctl_kv(char *buf, size_t cap);

/**
 * @brief main.c's port_safe and port_stop for the session pages
 *        (rsn9_glue_port_gate()): in F8 of the rail start the holding
 *        session's ON began, the heartbeat is taken as live and its stop
 *        edge does not stop the session; the link failsafe always does.
 *
 * @param supply_ok safety_gate_supply_ok().
 * @param failsafe  The link's failsafe now.
 * @param gate_off  The safety gate's off edge this pass.
 * @param disarm    A disarm stop.
 * @param safe      Takes port_safe.
 * @param stop      Takes port_stop.
 */
void rsn9_ctl_port_gate(bool supply_ok, bool failsafe, bool gate_off,
                        bool disarm, bool *safe, bool *stop);

#endif /* IOMCU_BOARD_RSN9 */

#endif /* RCBENCH_IOMCU_RSN9_H */
