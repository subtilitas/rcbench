/**
 * @file
 * @brief One poll's exchanges on the SENSE_MAP, SENSE, SERVO_SENSE and
 *        SERVO_WIN pages, over a link port.
 *
 * sense_map_link.h and sense_link.h say which exchange is owed; the passes
 * here make them, in the order of the panel's poll: SENSE_MAP first, as
 * SENSE's set-up mirrors the map in force.  A read goes out as
 * link_read_split() cuts it, a write as link_write_acked() does: at most 4
 * registers a frame, each frame judged and answered by the IOmcu.
 *
 * The port's `between` runs after each exchange, up to 11 in a pass of the
 * map.  It may stop the bench; it makes no exchange and leaves both halves and
 * the set-ups asked alone.
 *
 * While the settings published are not those of this link-up's board
 * (sense_gate.h) the caller has no set-up to ask for: nothing is written then,
 * and the reads go on.
 *
 * Control task only.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>

#include "link_host.h"
#include "link_port.h"
#include "sense_link.h"
#include "sense_map_link.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The SENSE_MAP exchanges owed now, and what SENSE's half takes from
 *        them: whether the page is there, whether it holds the map asked, and
 *        that its set-up is to be read again.
 *
 * @param ml   The SENSE_MAP half.
 * @param sl   The SENSE half.
 * @param want The map asked; NULL while it is not known: no write goes.
 * @param setup The set-up asked of SENSE with it, NULL with it: a part waits
 *             for the pins and for an address the INA228 is to leave.
 * @param idle true while the bank is disarmed at both ends: writes go then.
 * @param host The link's host state.
 * @param port The link's transport and clock.
 */
void sense_map_pass(sense_map_link_t *ml, sense_link_t *sl,
                    const sense_map_want_t *want,
                    const sense_setup_t *setup, bool idle,
                    link_host_t *host, const link_port_t *port);

/**
 * @brief The SENSE, SERVO_SENSE and SERVO_WIN exchanges owed now, 6 at most.
 *
 * @param sl   The SENSE half.
 * @param want The set-up asked; NULL while it is not known: no write goes.
 * @param idle true while the bank is disarmed at both ends: writes go then.
 * @param host The link's host state.
 * @param port The link's transport and clock.
 */
void sense_link_pass(sense_link_t *sl, const sense_setup_t *want, bool idle,
                     link_host_t *host, const link_port_t *port);

#ifdef __cplusplus
}
#endif
