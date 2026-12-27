/**
 * @file
 * @brief The panel's CLEAR.  See start_clear.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "start_clear.h"

#include <stdatomic.h>
#include <stddef.h>

#include "link_pages_control.h"
#include "link_pages_status.h"

/** @brief CLEARs withdrawn: the UI task counts, the control task reads. */
static atomic_uint s_withdrawn;

void start_clear_withdraw(void) { atomic_fetch_add(&s_withdrawn, 1u); }

uint32_t start_clear_withdrawn(void)
{
    return (uint32_t)atomic_load(&s_withdrawn);
}

bool start_clear_open(const start_clear_t *c)
{
    return c != NULL && c->link_up && c->touch && !c->held && !c->port && !c->armed
           && c->asked.stops == c->now.stops
           && c->asked.lets_go == c->now.lets_go
           && c->asked.resets == c->now.resets
           && c->asked.withdrawn == c->now.withdrawn
           && c->asked.errors == c->now.errors;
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
