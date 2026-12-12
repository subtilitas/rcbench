/**
 * @file srvn_push.h
 * @brief A window packet into a view's stream model as srv_win_take()
 *        puts it there: the last window, the ring, the count.  For the
 *        SERVO NODE tests and views, which build views by hand.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <string.h>

#include "srv_node.h"

/**
 * @brief View @p v's window @p w arrives at @p ms.
 * @param v The view.  @param w The packet.  @param ms Its arrival.
 */
static inline void srvn_push(srv_view_t *v, const rcnode_srv_win_t *w, uint32_t ms)
{
    v->w.win = *w;
    v->w.win_ms = ms;
    v->w.have_win = true;
    v->w.ring[v->w.wins % SRV_WIN_RING].win = *w;
    v->w.ring[v->w.wins % SRV_WIN_RING].ms = ms;
    ++v->w.wins;
}

/**
 * @brief View @p v's window numbered @p num, its last packet else, at @p ms.
 * @param v The view.  @param num The number.  @param ms Its arrival.
 */
static inline void srvn_push_num(srv_view_t *v, uint16_t num, uint32_t ms)
{
    rcnode_srv_win_t w = v->w.win;
    w.num = num;
    srvn_push(v, &w, ms);
}
