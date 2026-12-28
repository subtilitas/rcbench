/**
 * @file
 * @brief LIMIT RUN and RUDDER AUTO on a servo node port, the panel's side:
 *        the programmer sessions the page tunnel cut, the runs' own errors
 *        and the alert band's line for them (servo_node_runs.c,
 *        servo_node_run.h).  The frame task's.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "servo_node_drive.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Frame task, every frame: the programmer sessions through the page
 *        tunnel cut, counted (panel_rio_errors()).  A count that moves
 *        under a run on a node port ends it.
 * @param n The count.
 */
void servo_node_runs_sessions(uint32_t n);

/**
 * @brief The runs' ends that are errors, counted: every end but the
 *        operator's, the panel's STOP and DONE (servo_test_abort_error()).
 *        The panel acts on each new count as on an error (every output
 *        off, STOP).
 * @return The count.
 */
uint32_t servo_node_runs_errors(void);

/**
 * @brief The alert band's line for the last such error.
 * @param buf Receives it.  @param n Its size.
 * @return buf.
 */
const char *servo_node_runs_alert(char *buf, size_t n);

/**
 * @brief Whether a run on a node port goes (its guard runs).
 * @return true when a run on a node port goes (its guard runs).
 */
bool servo_node_runs_running(void);

/**
 * @brief Whether a LIMIT RUN or RUDDER AUTO on a node port stands, from
 *        its ARM + START sequence to its end: while it does, every ARM of
 *        the node goes as RCNODE_OP_SRV_RUN, so one 2s hold, here
 *        (servo_run_node_go()) or on the node's card, arms the whole run
 *        (node_srv_grant.h).
 * @return true when a LIMIT RUN or RUDDER AUTO on a node port stands, from its
 *         ARM + START sequence to its end.
 */
bool servo_node_runs_scope(void);

/**
 * @brief What drives node port @p k for the SERVO screen's function shown:
 *        the slot and channel (servo_node_drive_chan()), or for LIMIT RUN
 *        and RUDDER AUTO the programming port
 *        (servo_node_drive_run_chan()) with the range the run sets it to:
 *        PULSE MIN to MAX, RUDDER AUTO's margin, a Hitec D's 850 to 2150us.
 * @param k   1 to 9.
 * @param out Receives it; NULL is allowed.
 * @return SND_OK or the reason.
 */
snd_why_t servo_node_runs_chan(unsigned k, snd_chan_t *out);

#ifdef __cplusplus
}
#endif
