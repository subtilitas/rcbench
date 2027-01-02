/**
 * @file
 * @brief The hint of a pack current measured backwards.  See bench_rev.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "bench_rev.h"

#include <string.h>

bool bench_rev_step(bench_rev_t *t, const bench_state_t *b, bool armed,
                    uint32_t now_ms)
{
    if (!armed) {
        memset(t, 0, sizeof(*t));
        return false;
    }
    const float was = t->throttle;
    t->throttle = b->throttle_ok ? b->throttle_pct : 0.0f;
    if (!b->valid || bench_state_simulated(b) || !(t->throttle > 0.0f)
        || t->throttle < was || !bench_state_current_rev(b)) {
        t->timing = false;
        return false;
    }
    if (!t->timing) {
        t->timing = true;
        t->since_ms = now_ms;
    }
    if (t->told || (uint32_t)(now_ms - t->since_ms) < BENCH_REV_MS) {
        return false;
    }
    t->told = true;
    return true;
}
