/**
 * @file
 * @brief A stop the IOmcu made: the panel's steps and the run log's word
 *        (far_stop.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "far_stop.h"

#include <stddef.h>

#include "link_pages_status.h"

uint8_t far_stop_steps(bool refused, bool hw_stop,
                       far_stop_step_t steps[FAR_STOP_STEPS_MAX])
{
    if (steps == NULL) {
        return 0u;
    }
    uint8_t n = 0u;
    steps[n++] = FAR_STOP_STEP_DISARM;
    steps[n++] = FAR_STOP_STEP_THROTTLE;
    steps[n++] = FAR_STOP_STEP_LET_GO;
    steps[n++] = FAR_STOP_STEP_ALERT;
    if (refused && hw_stop) {
        steps[n++] = FAR_STOP_STEP_STATUS;
    }
    steps[n++] = FAR_STOP_STEP_LOG;
    return n;
}

log_event_t far_stop_event(bool refused, bool hw_stop, bool status_read,
                           uint16_t faults)
{
    const bool line_open =
        (faults & (uint16_t)LINK_FAULT_HEARTBEAT) != 0u
        && (faults & (uint16_t)LINK_FAULT_LINK_SILENT) == 0u;
    log_event_t e = { (uint8_t)LOG_EVT_ERROR, (uint8_t)LOG_SITE_LINK };
    if (refused && hw_stop && status_read && line_open) {
        e.kind = (uint8_t)LOG_EVT_STOP;
        e.site = (uint8_t)LOG_SITE_NONE;
    }
    return e;
}
