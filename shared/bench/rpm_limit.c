/**
 * @file
 * @brief The limit while balancing: the ceiling and the output under it
 *        (rpm_limit.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpm_limit.h"

#include <string.h>

void rpm_limit_init(rpm_limit_t *l)
{
    if (l != NULL) {
        memset(l, 0, sizeof(*l));
    }
}

/**
 * @brief The run the bound is of: the one that stands on a SAFE bench, and
 *        while ARMED the lower of it and the one in force.
 * @param l  The state.
 * @param in The pass.
 */
static void follow_ref(rpm_limit_t *l, const rpm_limit_in_t *in)
{
    const bool stands = in->on && in->ref.seq != 0u && in->ref.throttle > 0u;
    if (!in->armed) {
        if (stands) {
            l->ref = in->ref;
        } else {
            rpm_limit_init(l);
        }
        return;
    }
    if (stands && (l->ref.seq == 0u
                   || in->ref.throttle <= l->ref.throttle)) {
        l->ref = in->ref;
    }
}

void rpm_limit_step(rpm_limit_t *l, const rpm_limit_in_t *in,
                    rpm_limit_out_t *out)
{
    follow_ref(l, in);
    memset(out, 0, sizeof(*out));
    out->out = in->asked;
    if (l->ref.seq == 0u || in->whole) {
        return;
    }
    out->ceiling = l->ref.throttle;
    out->rpm = l->ref.rpm;
    if (out->out > out->ceiling) {
        out->out = out->ceiling;
        out->limited = true;
    }
}
