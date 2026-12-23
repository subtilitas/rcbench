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

uint32_t cmdq_drive_offer(cmdq_drives_t *d, cmdq_drive_t kind)
{
    switch (kind) {
    case CMDQ_DRIVE_THROTTLE:
        return ++d->throttle;
    case CMDQ_DRIVE_SERVO:
    case CMDQ_DRIVE_SERVO_STOP:
    case CMDQ_DRIVE_SERVO_OFF:
        return ++d->servo;
    case CMDQ_DRIVE_NONE:
    default:
        return 0u;
    }
}

bool cmdq_drop_disarms(const cmdq_drives_t *d, cmdq_drive_t kind,
                       uint32_t number)
{
    return (kind == CMDQ_DRIVE_THROTTLE && number == d->throttle)
           || (kind == CMDQ_DRIVE_SERVO_STOP && number == d->servo);
}
