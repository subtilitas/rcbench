/**
 * @file
 * @brief Touch zones as the Dial's encoder and screen button.  See
 *        include/dial_rtouch.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "dial_rtouch.h"

#include <string.h>

bool dial_rtouch_init(dial_rtouch_t *t, int size)
{
    if (t == NULL || size < 3 || size > INT16_MAX) {
        return false;
    }
    memset(t, 0, sizeof *t);
    t->size = (int16_t)size;
    return true;
}

uint8_t dial_rtouch_zone(int size, int x)
{
    if (x < size / 3) {
        return DIAL_RT_LEFT;
    }
    return x > size - size / 3 ? DIAL_RT_RIGHT : DIAL_RT_MIDDLE;
}

/**
 * @brief Whether a point lies more than DIAL_RT_TRAVEL_PX from where the
 *        touch went down.
 * @param t the state
 * @param x the point's column
 * @param y its row
 * @return true when it does
 */
static bool travelled(const dial_rtouch_t *t, int x, int y)
{
    const long dx = (long)x - t->x0;
    const long dy = (long)y - t->y0;
    return dx * dx + dy * dy
           > (long)DIAL_RT_TRAVEL_PX * (long)DIAL_RT_TRAVEL_PX;
}

/**
 * @brief The release: a tap's detent or PRESS, nothing after a hold, a
 *        repeat or a travel.
 * @param t     the state
 * @param turns receives the detents
 * @return DIAL_RT_PRESS or 0
 */
static unsigned release(dial_rtouch_t *t, int32_t *turns)
{
    const uint8_t zone = t->zone;
    const bool fired = t->fired;
    t->down = false;
    t->zone = DIAL_RT_NONE;
    if (fired || zone == DIAL_RT_NONE) {
        return 0u;
    }
    if (zone == DIAL_RT_MIDDLE) {
        return DIAL_RT_PRESS;
    }
    *turns = zone == DIAL_RT_RIGHT ? 1 : -1;
    return 0u;
}

unsigned dial_rtouch_step(dial_rtouch_t *t, bool down, int x, int y,
                          uint32_t now, int32_t *turns)
{
    int32_t spare = 0;
    int32_t *d = turns != NULL ? turns : &spare;
    *d = 0;
    if (t == NULL) {
        return 0u;
    }
    if (!down) {
        return t->down ? release(t, d) : 0u;
    }
    if (!t->down) {
        t->down = true;
        t->fired = false;
        t->reps = 0u;
        t->zone = dial_rtouch_zone(t->size, x);
        t->x0 = (int16_t)x;
        t->y0 = (int16_t)y;
        t->down_ms = now;
        return 0u;
    }
    if (t->zone == DIAL_RT_NONE) {
        return 0u;
    }
    if (travelled(t, x, y)) {
        t->zone = DIAL_RT_NONE;
        return 0u;
    }
    const uint32_t held = now - t->down_ms;
    if (t->zone == DIAL_RT_MIDDLE) {
        if (!t->fired && held >= DIAL_RT_HOLD_MS) {
            t->fired = true;
            return DIAL_RT_HOLD;
        }
        return 0u;
    }
    if (held >= DIAL_RT_REPEAT_AFTER_MS) {
        const uint32_t due =
            1u + (held - DIAL_RT_REPEAT_AFTER_MS) / DIAL_RT_REPEAT_MS;
        const int32_t n = (int32_t)(due - t->reps);
        t->fired = true;
        t->reps = due;
        *d = t->zone == DIAL_RT_RIGHT ? n : -n;
    }
    return 0u;
}
