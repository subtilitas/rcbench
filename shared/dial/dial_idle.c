/**
 * @file
 * @brief The switch-off of a Dial without a panel (dial_idle.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "dial_idle.h"

bool dial_idle_step(dial_idle_t *s, const dial_idle_in_t *in, uint32_t now,
                    uint8_t *secs)
{
    *secs = 0u;
    if (!s->any || in->ready || in->busy || in->host || in->trial
        || in->links != s->links || in->acts != s->acts) {
        s->any = true;
        s->since = now;
        s->links = in->links;
        s->acts = in->acts;
        return false;
    }
    const uint32_t t = now - s->since;
    if (t >= DIAL_IDLE_MS) {
        return true;
    }
    const uint32_t left = DIAL_IDLE_MS - t;
    if (left <= DIAL_IDLE_SHOW_MS) {
        *secs = (uint8_t)((left + 999u) / 1000u);
    }
    return false;
}
