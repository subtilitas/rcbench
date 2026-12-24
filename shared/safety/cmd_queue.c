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

cmdq_drive_t cmdq_drive_of(const cmdq_cmd_t *c)
{
    if (!c->servo) {
        return c->ask == CMDQ_ASK_THROTTLE ? CMDQ_DRIVE_THROTTLE
                                           : CMDQ_DRIVE_NONE;
    }
    if (c->bank) {
        return CMDQ_DRIVE_NONE;
    }
    if (c->ask == CMDQ_ASK_HOLD || c->ends_sweep) {
        return CMDQ_DRIVE_SERVO_STOP;
    }
    switch (c->ask) {
    case CMDQ_ASK_MOVE:
        return CMDQ_DRIVE_SERVO;
    case CMDQ_ASK_RELEASE:
    case CMDQ_ASK_DISARM:
        return CMDQ_DRIVE_SERVO_OFF;
    default:
        return CMDQ_DRIVE_NONE;
    }
}

uint32_t cmdq_offer_acts(const cmdq_cmd_t *c)
{
    uint32_t acts = c->ask == CMDQ_ASK_ARM ? CMDQ_OFFER_ARM : 0u;

    if (c->ask == CMDQ_ASK_DISARM) {
        if (!c->servo) {
            acts |= CMDQ_OFFER_LETS_GO | CMDQ_OFFER_DISARM;
        } else if (!c->bank) {
            acts |= CMDQ_OFFER_LETS_GO | CMDQ_OFFER_DISARM
                    | CMDQ_OFFER_RELEASE;
        }
    } else if (c->servo && c->ask == CMDQ_ASK_RELEASE) {
        acts |= CMDQ_OFFER_LETS_GO | CMDQ_OFFER_RELEASE;
    } else if (c->servo && (c->ask == CMDQ_ASK_HOLD || c->ends_sweep)) {
        acts |= CMDQ_OFFER_LETS_GO | CMDQ_OFFER_HOLD;
    } else if (c->supply_off) {
        acts |= CMDQ_OFFER_SUPPLY_OFF;
    } else if (c->prog_off) {
        acts |= CMDQ_OFFER_PROG_OFF;
    }
    return acts;
}

uint32_t cmdq_drop_acts(const cmdq_drives_t *d, const cmdq_cmd_t *c,
                        uint32_t number)
{
    if (c->ask == CMDQ_ASK_ARM) {
        return CMDQ_DROP_ARM;
    }
    if (c->supply_on) {
        return CMDQ_DROP_SUPPLY;
    }
    if (c->prog_on) {
        return CMDQ_DROP_PROG;
    }
    if (c->binding) {
        return CMDQ_DROP_BINDING;
    }
    return cmdq_drop_disarms(d, cmdq_drive_of(c), number) ? CMDQ_DROP_DISARM
                                                          : 0u;
}
