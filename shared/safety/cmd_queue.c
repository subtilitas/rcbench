/**
 * @file
 * @brief The offer of a screen's command to the control task's queue, and
 *        the commands that never arrive.  See cmd_queue.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "cmd_queue.h"

#include <stddef.h>

cmdq_op_t cmdq_next(cmdq_op_t op, bool ok)
{
    switch (op) {
    case CMDQ_SEND:     return ok ? CMDQ_DONE : CMDQ_EVICT;
    case CMDQ_EVICT:    return ok ? CMDQ_TELL_OLD : CMDQ_AGAIN;
    case CMDQ_TELL_OLD: return CMDQ_AGAIN;
    case CMDQ_AGAIN:    return ok ? CMDQ_DONE : CMDQ_TELL_NEW;
    case CMDQ_TELL_NEW:
    case CMDQ_DONE:
    default:            return CMDQ_DONE;
    }
}

bool cmdq_lost_owed(uint32_t lost, uint32_t taken, uint32_t *told)
{
    if (told == NULL || lost == *told) {
        return false;
    }
    *told = lost;
    const uint32_t ahead = lost - taken;
    return ahead != 0u && ahead < 0x80000000u;
}
