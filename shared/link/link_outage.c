/**
 * @file
 * @brief The link's outages, numbered (link_outage.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "link_outage.h"

/**
 * @brief A time that is not 0, which says that the link is up.
 * @param now_ms the clock
 * @return @p now_ms, 1 for 0
 */
static uint32_t stamp(uint32_t now_ms)
{
    return now_ms != 0u ? now_ms : 1u;
}

void link_outage_begin(link_outage_t *o, uint32_t now_ms)
{
    uint32_t n = (uint32_t)atomic_load(&o->number) + 1u;
    if (n == 0u) {
        n = 1u;                         /* 0 is "none" */
    }
    atomic_store(&o->number, n);
    atomic_store(&o->since_ms, stamp(now_ms));
}

void link_outage_end(link_outage_t *o)
{
    atomic_store(&o->since_ms, 0u);
}

void link_outage_restart(link_outage_t *o, uint32_t now_ms)
{
    if (atomic_load(&o->since_ms) != 0u) {
        atomic_store(&o->since_ms, stamp(now_ms));
    }
}

link_outage_view_t link_outage_read(const link_outage_t *o)
{
    link_outage_view_t v;
    v.number   = (uint32_t)atomic_load(&o->number);
    v.since_ms = (uint32_t)atomic_load(&o->since_ms);
    return v;
}

uint32_t link_outage_down_ms(const link_outage_view_t *v, uint32_t now_ms)
{
    return v->since_ms == 0u ? 0u : now_ms - v->since_ms;
}

bool link_outage_due(const link_outage_view_t *v, uint32_t shown,
                     uint32_t now_ms, uint32_t after_ms)
{
    return v->since_ms != 0u && v->number != shown
           && link_outage_down_ms(v, now_ms) >= after_ms;
}
