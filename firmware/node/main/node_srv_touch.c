/**
 * @file node_srv_touch.c
 * @brief The servo node's touch without hardware (node_srv_touch.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_touch.h"

#include <stddef.h>

void nss_touch_init(nss_touch_t *t)
{
    *t = (nss_touch_t){ false, false, 0u, 0u, 0, 0 };
}

nss_ev_t nss_touch_step(nss_touch_t *t, bool down, int x, int y,
                        uint32_t now_ms)
{
    if (down) {
        t->t_seen = now_ms;
        if (!t->down) {
            t->down = true;
            t->fired = false;
            t->t_down = now_ms;
            t->x = (int16_t)x;
            t->y = (int16_t)y;
            return NSS_EV_PRESS;
        }
        if (!t->fired && (uint32_t)(now_ms - t->t_down) >= NSS_HOLD_MS) {
            t->fired = true;
            return NSS_EV_HOLD;
        }
        return NSS_EV_NONE;
    }
    if (!t->down || (uint32_t)(now_ms - t->t_seen) < NSS_UP_MS) {
        /* A missed read or two inside a press is still the press; the hold
         * fires only on a read that sees the finger. */
        return NSS_EV_NONE;
    }
    t->down = false;
    return t->fired ? NSS_EV_NONE : NSS_EV_TAP;
}

uint16_t nss_touch_progress(const nss_touch_t *t, uint32_t now_ms)
{
    if (!t->down || t->fired) {
        return 0u;
    }
    const uint32_t held = now_ms - t->t_down;
    if (held < NSS_HINT_MS) {
        return 0u;
    }
    return held >= NSS_HOLD_MS ? 1000u : (uint16_t)(held * 1000u / NSS_HOLD_MS);
}

void nss_touch_map(int tx, int ty, int *sx, int *sy)
{
    const int x = ty;
    const int y = (NSS_H - 1) - tx;
    *sx = x < 0 ? 0 : (x >= NSS_W ? NSS_W - 1 : x);
    *sy = y < 0 ? 0 : (y >= NSS_H ? NSS_H - 1 : y);
}

nss_act_t nss_act(const nss_model_t *m, nss_ev_t ev, int x, int y, int *k)
{
    if (ev == NSS_EV_HOLD) {
        return NSS_ACT_RESET_PEAKS;
    }
    if (ev != NSS_EV_TAP) {
        return NSS_ACT_NONE;
    }
    if (m->view >= 0) {
        return y >= 0 && y < NSS_BAND_H ? NSS_ACT_BACK : NSS_ACT_NONE;
    }
    const int i = nss_hit_tile(m->n, x, y);
    if (i < 0) {
        return NSS_ACT_NONE;
    }
    *k = m->ch[i].k;
    return NSS_ACT_OPEN;
}
