/**
 * @file
 * @brief The panel's CLEAR.  See start_clear.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "start_clear.h"

#include <stddef.h>

#include "link_pages.h"

bool start_clear_open(const start_clear_t *c)
{
    return c != NULL && c->link_up && !c->held && !c->port && !c->armed
           && c->asked.stops == c->now.stops
           && c->asked.lets_go == c->now.lets_go
           && c->asked.resets == c->now.resets;
}

bool start_clear_go(const start_clear_t *c, bool answered, uint16_t faults)
{
    if (!start_clear_open(c) || !answered
        || (faults & (uint16_t)LINK_FAULT_HEARTBEAT) != 0u) {
        return false;
    }
    return !c->alone || faults == (uint16_t)LINK_FAULT_LINK_SILENT;
}

bool start_clear_write(rx_pass_link_t *pass, start_clear_send_t send,
                       void *ctx)
{
    rx_pass_link_clearing(pass);
    return send != NULL
           && send(ctx, (uint8_t)LINK_CT_CLEAR, (uint16_t)LINK_CLEAR_MAGIC);
}
