/**
 * @file node_srv_poll.c
 * @brief The servo node's poll of the Core2350B (node_srv_poll.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_poll.h"

#include <string.h>

#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_bench.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_pass.h"
#include "link_pages_power.h"
#include "link_pages_prog.h"
#include "link_pages_supply.h"
#include "mstime.h"
#include "node_srv_policy.h"

const node_srv_row_def_t node_srv_rows[NODE_SRV_ROWS] = {
    [NODE_SRV_ROW_CONTROL] = { LINK_PAGE_CONTROL, 2u, 50u, 0u },
    [NODE_SRV_ROW_STATUS]  = { LINK_PAGE_STATUS, LINK_ST_COUNT, 500u, 50u },
    [NODE_SRV_ROW_POWER]   = { LINK_PAGE_POWER, LINK_PW_COUNT, 100u, 0u },
    [NODE_SRV_ROW_SUPPLY]  = { LINK_PAGE_SUPPLY, LINK_SP_COUNT, 100u, 0u },
    [NODE_SRV_ROW_WIN_A]   = { LINK_PAGE_SENSE_WIN_A, LINK_MAX_REGS, 50u, 0u },
    [NODE_SRV_ROW_WIN_B]   = { LINK_PAGE_SENSE_WIN_B, LINK_MAX_REGS, 50u, 0u },
    [NODE_SRV_ROW_PASS]    = { LINK_PAGE_PASS, LINK_PA_COUNT, 50u, 0u },
    [NODE_SRV_ROW_CHANNELS]    = { LINK_PAGE_CHANNELS, LINK_CH_COUNT, 50u, 0u },
    [NODE_SRV_ROW_CHANNELS_HI] = { LINK_PAGE_CHANNELS_HI, LINK_CH_COUNT, 50u, 0u },
    [NODE_SRV_ROW_BENCH]   = { LINK_PAGE_BENCH, LINK_BN_COUNT, 50u, 0u },
    [NODE_SRV_ROW_PASS_STAT] = { LINK_PAGE_PASS_STAT, LINK_PT_COUNT, 500u, 0u },
    [NODE_SRV_ROW_OUTPUTS]   = { LINK_PAGE_OUTPUTS, LINK_OS_COUNT, 1000u, 0u },
    [NODE_SRV_ROW_OUTPUTS_HI] = { LINK_PAGE_OUTPUTS_HI, LINK_OS_COUNT, 1000u, 0u },
    [NODE_SRV_ROW_CHAN_CFG]  = { LINK_PAGE_CHAN_CFG, LINK_CC_COUNT, 1000u, 0u },
    [NODE_SRV_ROW_CHAN_CFG_HI] = { LINK_PAGE_CHAN_CFG_HI, LINK_CC_COUNT, 1000u, 0u },
    [NODE_SRV_ROW_PROG]      = { LINK_PAGE_PROG, LINK_PG_REGS, 1000u, 0u },
};

/**
 * @brief A row's period now.
 * @param row  The row.
 * @param fast Whether fast periods apply.
 * @return ms.
 */
static uint32_t period_of(node_srv_row_t row, bool fast)
{
    const node_srv_row_def_t *d = &node_srv_rows[row];
    return fast && d->fast_ms != 0u ? d->fast_ms : d->period_ms;
}

void node_srv_poll_init(node_srv_poll_t *p)
{
    for (unsigned k = 0; k < (unsigned)NODE_SRV_ROWS; ++k) {
        p->last_ms[k] = 0u;
        p->taken[k] = false;
        p->off[k] = (NODE_SRV_ROWS_COND & (1u << k)) != 0u;
    }
}

void node_srv_poll_set(node_srv_poll_t *p, node_srv_row_t row, bool on)
{
    if (row >= 0 && row < NODE_SRV_ROWS) {
        p->off[row] = !on;
    }
}

void node_srv_poll_restart(node_srv_poll_t *p)
{
    for (unsigned k = 0; k < (unsigned)NODE_SRV_ROWS; ++k) {
        p->taken[k] = false;
    }
}

uint32_t node_srv_screen_rows(uint16_t hardware, uint16_t minor, uint32_t absent)
{
    const uint32_t all = (1u << (unsigned)NODE_SRV_ROWS) - 1u;
    const uint32_t always = all & ~(uint32_t)NODE_SRV_ROWS_COND
                            & ~(1u << NODE_SRV_ROW_CONTROL);
    return always
           | (node_srv_poll_wanted(hardware, minor, absent, false) & ~(1u << NODE_SRV_ROW_BENCH));
}

void node_srv_view_forget(node_srv_view_t *v, uint32_t need)
{
    memset(v->status, 0, sizeof v->status);
    memset(v->power, 0, sizeof v->power);
    memset(v->supply, 0, sizeof v->supply);
    memset(v->win_a, 0, sizeof v->win_a);
    memset(v->win_b, 0, sizeof v->win_b);
    memset(v->pass, 0, sizeof v->pass);
    memset(v->pass_stat, 0, sizeof v->pass_stat);
    memset(v->channels, 0, sizeof v->channels);
    memset(v->bench, 0, sizeof v->bench);
    memset(v->outputs, 0, sizeof v->outputs);
    memset(v->chan_cfg, 0, sizeof v->chan_cfg);
    memset(v->prog, 0, sizeof v->prog);
    v->read_rows = 0u;
    v->stale_rows = 0u;
    v->absent_rows = 0u;
    v->need_rows = need;
    ++v->id_gen;
}

void node_srv_view_took_row(node_srv_view_t *v, node_srv_row_t row)
{
    if (row >= 0 && row < NODE_SRV_ROWS) {
        v->read_rows |= 1u << (unsigned)row;
        v->stale_rows &= ~(1u << (unsigned)row);
    }
}

bool node_srv_has_pass(uint16_t hardware, uint16_t minor, uint32_t absent)
{
    if ((absent & NODE_SRV_ROWS_PASS) != 0u) {
        return false;
    }
    return hardware == NODE_SRV_IOMCU_BOARD
           || (hardware == NODE_SRV_IOMCU_BOARD_RSN9 && minor >= LINK_MINOR_RSN9_PASS);
}

bool node_srv_view_pass(const node_srv_view_t *v)
{
    return node_srv_has_pass(v->board, v->identity[LINK_ID_PROTOCOL_MINOR], v->absent_rows);
}

node_srv_read_t node_srv_read_verdict(uint8_t op, uint16_t reason, uint8_t count)
{
    if (op == (uint8_t)LINK_OP_DATA && count > 0u) {
        return NODE_SRV_READ_DATA;
    }
    if (op == (uint8_t)LINK_OP_NACK && reason == (uint16_t)LINK_NACK_BAD_PAGE) {
        return NODE_SRV_READ_ABSENT;
    }
    return NODE_SRV_READ_AGAIN;
}

uint32_t node_srv_poll_wanted(uint16_t hardware, uint16_t minor, uint32_t absent,
                              bool throttle)
{
    uint32_t m = 0u;
    if (node_srv_has_pass(hardware, minor, absent)) {
        m |= (1u << NODE_SRV_ROW_PASS) | (1u << NODE_SRV_ROW_PASS_STAT);
    } else if (hardware == NODE_SRV_IOMCU_BOARD_RSN9) {
        m |= (1u << NODE_SRV_ROW_CHANNELS) | (1u << NODE_SRV_ROW_CHANNELS_HI);
    }
    if (throttle) {
        m |= 1u << NODE_SRV_ROW_BENCH;
    }
    return m;
}

node_srv_row_t node_srv_poll_next(const node_srv_poll_t *p, uint32_t now_ms,
                                  bool fast)
{
    for (unsigned k = 0; k < (unsigned)NODE_SRV_ROWS; ++k) {
        const node_srv_row_t row = (node_srv_row_t)k;
        if (p->off[k]) {
            continue;
        }
        if (!p->taken[k]
            || mstime_elapsed(now_ms, p->last_ms[k], period_of(row, fast))) {
            return row;
        }
    }
    return NODE_SRV_ROW_NONE;
}

bool node_srv_poll_due(const node_srv_poll_t *p, node_srv_row_t row,
                       uint32_t now_ms, bool fast)
{
    if (row < 0 || row >= NODE_SRV_ROWS || p->off[row]) {
        return false;
    }
    return !p->taken[row]
           || mstime_elapsed(now_ms, p->last_ms[row], period_of(row, fast));
}

node_srv_row_t node_srv_poll_urgent(const node_srv_poll_t *p, uint32_t now_ms,
                                    bool fast)
{
    if (node_srv_poll_due(p, NODE_SRV_ROW_CONTROL, now_ms, fast)) {
        return NODE_SRV_ROW_CONTROL;
    }
    if (node_srv_poll_due(p, NODE_SRV_ROW_STATUS, now_ms, fast)) {
        return NODE_SRV_ROW_STATUS;
    }
    return NODE_SRV_ROW_NONE;
}

void node_srv_poll_taken(node_srv_poll_t *p, node_srv_row_t row,
                         uint32_t now_ms)
{
    if (row >= 0 && row < NODE_SRV_ROWS) {
        p->last_ms[row] = now_ms;
        p->taken[row] = true;
    }
}

void node_srv_rx_start(link_uart_rx_t *rx)
{
    link_uart_rx_init(rx);
    link_can_frame_t none;
    (void)link_uart_feed(rx, LINK_UART_DELIM, &none, NULL);
}

void node_srv_poll_now(node_srv_poll_t *p, node_srv_row_t row)
{
    if (row >= 0 && row < NODE_SRV_ROWS) {
        p->taken[row] = false;
    }
}

uint8_t node_srv_power_count(uint16_t hardware, uint16_t minor)
{
    if (hardware != NODE_SRV_IOMCU_BOARD_RSN9 || minor < LINK_MINOR_RSN9_RAIL) {
        return (uint8_t)LINK_PW_COUNT;
    }
    return minor >= LINK_MINOR_RAIL_MA ? (uint8_t)LINK_PW_COUNT_MA
                                       : (uint8_t)LINK_PW_COUNT_RSN9;
}

void node_srv_pause_init(node_srv_pause_t *p)
{
    p->seen = false;
    p->seq = 0u;
    p->on = false;
    p->until = 0u;
}

void node_srv_pause_take(node_srv_pause_t *p, uint16_t reg, uint32_t now_ms)
{
    const uint8_t seq = (uint8_t)LINK_PW_PAUSE_SEQ(reg);
    const unsigned ms = LINK_PW_PAUSE_MS(reg);
    const bool fresh = p->seen && seq != p->seq;
    p->seen = true;
    p->seq = seq;
    if (fresh && ms > 0u) {
        p->on = true;
        p->until = now_ms + (ms > LINK_PW_PAUSE_MAX_MS ? LINK_PW_PAUSE_MAX_MS : ms);
    }
}

bool node_srv_pause_on(node_srv_pause_t *p, uint32_t now_ms)
{
    if (p->on && mstime_reached(now_ms, p->until)) {
        p->on = false;
    }
    return p->on;
}
