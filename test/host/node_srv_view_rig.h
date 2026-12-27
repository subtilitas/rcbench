/**
 * @file
 * @brief The servo node's screen without hardware: its canvas and a view of
 *        board 3, for test_node_srv_view.c.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "gfx.h"
#include "link_msg.h"
#include "link_pages_bench.h"
#include "link_pages_control.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_pass.h"
#include "link_pages_power.h"
#include "link_pages_prog.h"
#include "link_pages_sense_map.h"
#include "link_pages_status.h"
#include "link_pages_supply.h"
#include "node_srv_bind.h"
#include "node_srv_draw.h"
#include "node_srv_poll.h"
#include "node_srv_rail.h"
#include "node_srv_view.h"
#include "rcnode.h"

/** @brief A canvas for the drawing tests. */
static gfx_color_t s_fb[NSS_W * NSS_H];

/**
 * @brief A view of board 3 as the IOmcu starts it (every SOURCE BENCH),
 *        taken and answering, every page read, SAFE, every port on, slot k
 *        bound as a servo PWM to output k for the first @p n outputs,
 *        each with a window.
 * @param v Receives it.
 * @param n Active outputs, 0 to 9.
 */
static inline void board3(node_srv_view_t *v, unsigned n)
{
    memset(v, 0, sizeof *v);
    v->linked = true;
    v->board = 3u;
    v->pol.panel = NODE_SRV_LINKED;
    v->pol.accepted = true;
    v->identity[LINK_ID_HARDWARE] = 3u;
    v->identity[LINK_ID_PROTOCOL_MINOR] = 41u;
    v->power[LINK_PW_PORT_ON] = LINK_PW_PORT_ALL;
    v->supply[LINK_SP_FLAGS] = LINK_SP_ONLINE;
    v->supply[LINK_SP_V_MV] = 6000u;
    v->win_a[LINK_SX_FLAGS] = LINK_SX_HAVE;
    v->win_a[LINK_SX_WINDOW] = 1u;
    v->need_rows = node_srv_screen_rows(3u, 41u, 0u);
    v->read_rows = v->need_rows;
    v->prog[LINK_PG_COUNT] = 4u;
    for (unsigned q = 0; q < 4u; ++q) {
        v->prog[LINK_PG_REG(q, LINK_PG_PIN)] = LINK_PG_PIN_NONE;
        v->prog[LINK_PG_FUNC(q)] = LINK_PG_FN_NONE;
    }
    for (unsigned k = 0; k < 9u; ++k) {
        v->pass[LINK_PA_SOURCE(k)] = LINK_PA_SRC_BENCH;   /* the IOmcu's start */
        v->chan_cfg[k * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    }
    for (unsigned k = 0; k < n; ++k) {
        uint16_t *r = &v->outputs[k * LINK_OS_STRIDE];
        r[LINK_OS_DRIVER] = LINK_DRIVER_PWM;
        r[LINK_OS_PIN] = (uint16_t)(16u + 2u * k);
        r[LINK_OS_RANGE] = LINK_OS_RANGE_OF(k, 1u);
        r[LINK_OS_RATE_HZ] = 50u;
        v->pass[LINK_PA_OUT_US(k)] = (uint16_t)(1400u + 10u * k);
        uint16_t *page = k < 6u ? v->win_a : v->win_b;
        const unsigned e = k % 6u;
        page[LINK_SX_E(e, LINK_SX_E_FLAGS)] = LINK_SX_E_CURRENT | LINK_SX_E_VOLTAGE;
        page[LINK_SX_E(e, LINK_SX_E_MEAN_MA)] = (uint16_t)(100u * (k + 1u));
        page[LINK_SX_E(e, LINK_SX_E_MAX_MA)] = (uint16_t)(300u * (k + 1u));
        page[LINK_SX_E(e, LINK_SX_E_MEAN_MV)] = 6020u;
    }
}
