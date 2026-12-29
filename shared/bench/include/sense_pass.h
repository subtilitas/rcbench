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
 * @param ml   The SENSE_MAP half, its map asked (sense_map_link_want()).
 * @param sl   The SENSE half.
 * @param idle true while the bank is disarmed at both ends: writes go then.
 * @param host The link's host state.
 * @param port The link's transport and clock.
 */
void sense_map_pass(sense_map_link_t *ml, sense_link_t *sl, bool idle,
                    link_host_t *host, const link_port_t *port);

/**
 * @brief The SENSE, SERVO_SENSE and SERVO_WIN exchanges owed now, 6 at most.
 *
 * @param sl   The SENSE half, its set-up asked (sense_link_want()).
 * @param idle true while the bank is disarmed at both ends: writes go then.
 * @param host The link's host state.
 * @param port The link's transport and clock.
 */
void sense_link_pass(sense_link_t *sl, bool idle, link_host_t *host,
                     const link_port_t *port);

#ifdef __cplusplus
}
#endif
