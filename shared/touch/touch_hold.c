/**
 * @file touch_hold.c
 * @brief One finger over failed reads of its touch controller
 *        (touch_hold.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "touch_hold.h"

#include <string.h>

void touch_hold_init(touch_hold_t *h)
{
    memset(h, 0, sizeof *h);
}

touch_hold_ev_t touch_hold_step(touch_hold_t *h, touch_rd_t rd, int *x,
                                int *y)
{
    if (rd == TOUCH_RD_FINGER) {
        h->down = true;
        h->fails = 0u;
        h->x = *x;
        h->y = *y;
        return TOUCH_HOLD_DOWN;
    }
    if (rd == TOUCH_RD_NONE || !h->down) {
        touch_hold_init(h);
        return TOUCH_HOLD_UP;
    }
    if (h->fails >= TOUCH_HOLD_FAILS) {
        touch_hold_init(h);
        return TOUCH_HOLD_LOST;
    }
    ++h->fails;
    *x = h->x;
    *y = h->y;
    return TOUCH_HOLD_DOWN;
}
