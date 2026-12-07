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
 * @brief The repeated detents due @p held ms into a side touch.
 * @param held the time since the touch went down, ms
 * @return 0 before DIAL_RT_REPEAT_AFTER_MS, then 1 and one more every
 *         DIAL_RT_REPEAT_MS
 */
static uint32_t reps_due(uint32_t held)
{
    if (held < DIAL_RT_REPEAT_AFTER_MS) {
        return 0u;
    }
    return 1u + (held - DIAL_RT_REPEAT_AFTER_MS) / DIAL_RT_REPEAT_MS;
}

/**
 * @brief The release, timed by the read that sees it: in the middle PRESS
 *        before DIAL_RT_HOLD_MS, HOLD from it when no HOLD went yet; on a
 *        side the detents still due, at least the tap's one; nothing after
 *        a travel.
 * @param t     the state
 * @param held  the time from the touch's start to this read, ms
 * @param turns receives the detents
 * @return DIAL_RT_PRESS, DIAL_RT_HOLD or 0
 */
static unsigned release(dial_rtouch_t *t, uint32_t held, int32_t *turns)
{
    const uint8_t zone = t->zone;
    t->down = false;
    t->zone = DIAL_RT_NONE;
    if (zone == DIAL_RT_NONE) {
        return 0u;
    }
    if (zone == DIAL_RT_MIDDLE) {
        if (t->fired) {
            return 0u;
        }
        return held >= DIAL_RT_HOLD_MS ? DIAL_RT_HOLD : DIAL_RT_PRESS;
    }
    uint32_t due = reps_due(held);
    if (due == 0u) {
        due = 1u;
    }
    const int32_t n = due > t->reps ? (int32_t)(due - t->reps) : 0;
    *turns = zone == DIAL_RT_RIGHT ? n : -n;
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
        return t->down ? release(t, now - t->down_ms, d) : 0u;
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
    const uint32_t due = reps_due(held);
    if (due > t->reps) {
        const int32_t n = (int32_t)(due - t->reps);
        t->fired = true;
        t->reps = due;
        *d = t->zone == DIAL_RT_RIGHT ? n : -n;
    }
    return 0u;
}

uint32_t dial_rtouch_held_ms(const dial_rtouch_t *t, uint32_t now)
{
    if (t == NULL || !t->down || t->zone != DIAL_RT_MIDDLE || t->fired) {
        return 0u;
    }
    return now - t->down_ms;
}
