/**
 * @file node_srv_touch.c
 * @brief The servo node's touch without hardware (node_srv_touch.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_touch.h"

#include "node_srv_bscr.h"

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

void nss_touch_cancel(nss_touch_t *t)
{
    if (t->down) {
        t->fired = true;    /* no HOLD, and the release is no TAP */
    }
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

/**
 * @brief The channel of the channel view.
 * @param m The model.
 * @return It; NULL in the overview.
 */
static const nss_chan_t *viewed(const nss_model_t *m)
{
    for (unsigned i = 0; i < m->n; ++i) {
        if ((int)m->ch[i].k == m->view) {
            return &m->ch[i];
        }
    }
    return NULL;
}

uint8_t nss_hold_on(const nss_model_t *m, int x, int y)
{
    if (m->ask) {
        /* The card covers the rest: only its RAIL OFF holds to nothing. */
        return m->rail_asked && nss_in_zone(nss_ask_rail_rect(), x, y) ? NSS_HOLD_NONE
                                                                      : NSS_HOLD_ASK;
    }
    if (m->bond_scr) {
        return nbs_hold_on(m, x, y);
    }
    const nss_chan_t *c = viewed(m);
    if (nss_in_zone(nss_rail_rect(c != NULL), x, y)) {
        /* No ON while the data waits or is lost: RAIL OFF, or nothing. */
        return m->rail_asked || m->data != NSS_DATA_OK ? NSS_HOLD_NONE : NSS_HOLD_RAIL;
    }
    if (c != NULL && nss_in_zone(nss_port_rect(), x, y)) {
        return c->sw && !c->want ? NSS_HOLD_PORT : NSS_HOLD_NONE;
    }
    return NSS_HOLD_PEAKS;
}

void nss_press_capture(nss_model_t *m, int x, int y)
{
    const nss_chan_t *c = viewed(m);
    m->hold_on = nss_hold_on(m, x, y);
    m->hold_k = (int8_t)(m->hold_on == NSS_HOLD_PORT && c != NULL ? (int)c->k : -1);
    m->hold_seq = m->ask_seq;
}

/**
 * @brief An event while the ARM card shows.
 * @param m The model.  @param ev The event.
 * @param x Where the press started.  @param y Where.
 * @return The action.
 */
static nss_act_t ask_act(const nss_model_t *m, nss_ev_t ev, int x, int y)
{
    if (ev == NSS_EV_PRESS) {
        return m->rail_asked && nss_in_zone(nss_ask_rail_rect(), x, y) ? NSS_ACT_RAIL_OFF
                                                                       : NSS_ACT_NONE;
    }
    if (m->hold_on != NSS_HOLD_ASK) {
        return NSS_ACT_NONE;
    }
    return ev == NSS_EV_HOLD ? NSS_ACT_ASK_ARM
           : ev == NSS_EV_TAP ? NSS_ACT_ASK_CANCEL : NSS_ACT_NONE;
}

nss_act_t nss_act(const nss_model_t *m, nss_ev_t ev, int x, int y, int *k)
{
    if (m->ask) {
        return ask_act(m, ev, x, y);
    }
    if (m->bond_scr) {
        return nbs_act(m, ev, x, y);
    }
    const nss_chan_t *c = viewed(m);
    const bool on_rail = nss_in_zone(nss_rail_rect(c != NULL), x, y);
    const bool on_port = c != NULL && nss_in_zone(nss_port_rect(), x, y);
    if (ev == NSS_EV_PRESS) {
        /* An OFF acts on the press. */
        if (on_rail && m->rail_asked) {
            return NSS_ACT_RAIL_OFF;
        }
        if (on_port && c->sw && c->want) {
            *k = c->k;
            return NSS_ACT_PORT_OFF;
        }
        return NSS_ACT_NONE;
    }
    if (ev == NSS_EV_HOLD) {
        /* What the press was captured for, not what the model offers now. */
        switch (m->hold_on) {
        case NSS_HOLD_RAIL:
            return NSS_ACT_RAIL_ON;
        case NSS_HOLD_PORT:
            if (m->hold_k < 0) {
                return NSS_ACT_NONE;
            }
            *k = (int)(uint8_t)m->hold_k;   /* 0 to 8 here */
            return NSS_ACT_PORT_ON;
        case NSS_HOLD_PEAKS:
            return NSS_ACT_RESET_PEAKS;
        default:
            return NSS_ACT_NONE;
        }
    }
    if (ev != NSS_EV_TAP || on_rail || on_port) {
        return NSS_ACT_NONE;
    }
    if (c != NULL) {
        return y >= 0 && y < NSS_BAND_H ? NSS_ACT_BACK : NSS_ACT_NONE;
    }
    if (y >= 0 && y < NSS_BAND_H) {
        /* The title, left of the link dot: the BOND screen. */
        return x < NSS_DOT_X - 6 ? NSS_ACT_BOND_OPEN : NSS_ACT_NONE;
    }
    const int i = nss_hit_tile(m->n, x, y);
    if (i < 0) {
        return NSS_ACT_NONE;
    }
    *k = m->ch[i].k;
    return NSS_ACT_OPEN;
}
