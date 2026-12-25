/**
 * @file
 * @brief See bench_loss.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "bench_loss.h"

void bench_loss_step(bench_loss_t *l, bool up, uint16_t faults)
{
    if (l->up && !up) {
        ++l->links;
    }
    if ((faults & (uint16_t)~l->bits) != 0u) {
        ++l->faults;
    }
    l->up = up;
    l->bits = faults;
}
