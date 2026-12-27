/**
 * @file
 * @brief A rig for the angle node's controller (ang_node.h) over a scripted
 *         host stack and node: the link comes up with INFO of the angle role on
 *         the 1.85 board, every CONTROL write is taken, and frames and STATUS
 *         packets are fed as the node sends them.
 *
 * Header-only, for the tests of ANGLE SOURCE NODE.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "ang_node.h"

/** @brief The handles the rig serves, as test_ang_node.c's. @{ */
#define AGR_CONN        3u
#define AGR_STREAM_VAL  0x0012u
#define AGR_STREAM_CCCD 0x0013u
#define AGR_STATUS_VAL  0x0015u
#define AGR_CONTROL_VAL 0x0017u
#define AGR_INFO_VAL    0x0019u
/** @} */

/** @brief The bound node's address. */
#define AGR_ADDR "A0:B1:C2:7F:3A:10 R"

/* The rig: the controller, the clock, the node's INFO and what it took. */
typedef struct {
    ang_node_t c;
    uint32_t   now;
    uint8_t    board;
    uint8_t    filter;     /* NODE FILTER agr_config() gives */
    uint16_t   tok_conn;
    uint8_t    seq;
    unsigned   zeros;      /* ZERO writes the node took */
} agr_t;

static bleu_evt_t agr_ev(uint8_t kind, uint16_t token)
{
    bleu_evt_t e;
    memset(&e, 0, sizeof e);
    e.kind = kind;
    e.token = token;
    e.conn = AGR_CONN;
    return e;
}

static void agr_feed(agr_t *g, const bleu_evt_t *e)
{
    ang_node_event(&g->c, e, g->now);
}

static void agr_chr(agr_t *g, uint16_t token, uint16_t id, uint16_t val,
                    uint8_t props)
{
    bleu_evt_t e = agr_ev(BLEU_EV_CHR, token);
    rcnode_uuid(id, e.data);
    e.len = 16u;
    e.h1 = (uint16_t)(val - 1u);
    e.h2 = val;
    e.props = props;
    agr_feed(g, &e);
}

/* Answer one action as the host stack and the node would. */
static void agr_act(agr_t *g, const bleu_act_t *a)
{
    bleu_evt_t e;
    switch (a->kind) {
    case BLEU_ACT_CONNECT:
        g->tok_conn = a->token;
        e = agr_ev(BLEU_EV_CONNECT, a->token);
        e.h1 = 40u;
        e.h3 = 400u;
        agr_feed(g, &e);
        break;
    case BLEU_ACT_DISC_SVC:
        e = agr_ev(BLEU_EV_SVC, a->token);
        e.h1 = 0x0010u;
        e.h2 = 0x0019u;
        agr_feed(g, &e);
        e = agr_ev(BLEU_EV_SVC_DONE, a->token);
        agr_feed(g, &e);
        break;
    case BLEU_ACT_DISC_CHRS:
        agr_chr(g, a->token, RCNODE_ID_STREAM, AGR_STREAM_VAL,
                BLEU_PROP_NOTIFY);
        agr_chr(g, a->token, RCNODE_ID_STATUS, AGR_STATUS_VAL,
                BLEU_PROP_READ | BLEU_PROP_NOTIFY);
        agr_chr(g, a->token, RCNODE_ID_CONTROL, AGR_CONTROL_VAL,
                BLEU_PROP_WRITE | BLEU_PROP_WRITE_NR);
        agr_chr(g, a->token, RCNODE_ID_INFO, AGR_INFO_VAL, BLEU_PROP_READ);
        e = agr_ev(BLEU_EV_CHR_DONE, a->token);
        agr_feed(g, &e);
        break;
    case BLEU_ACT_DISC_DSCS:
        e = agr_ev(BLEU_EV_DSC, a->token);
        e.h1 = AGR_STREAM_CCCD;
        e.data[0] = 0x02u;
        e.data[1] = 0x29u;
        e.len = 2u;
        agr_feed(g, &e);
        e = agr_ev(BLEU_EV_DSC_DONE, a->token);
        agr_feed(g, &e);
        break;
    case BLEU_ACT_MTU:
        e = agr_ev(BLEU_EV_MTU, a->token);
        e.h1 = 247u;
        agr_feed(g, &e);
        break;
    case BLEU_ACT_SUBSCRIBE:
        e = agr_ev(BLEU_EV_WRITE_DONE, a->token);
        agr_feed(g, &e);
        break;
    case BLEU_ACT_READ: {
        rcnode_info_t i;
        memset(&i, 0, sizeof i);
        i.hdr.type = RCNODE_T_INFO;
        i.proto = RCNODE_PROTO;
        i.role = RCNODE_ROLE_ANGLE;
        i.board = g->board;
        i.addr[0] = 0x10u;
        i.addr[1] = 0x3Au;
        e = agr_ev(BLEU_EV_READ, a->token);
        e.len = (uint8_t)rcnode_enc_info(&i, e.data, sizeof e.data);
        agr_feed(g, &e);
        break;
    }
    case BLEU_ACT_WRITE:
    case BLEU_ACT_WRITE_NR:
        if (a->len >= 1u && a->data[0] == RCNODE_OP_ZERO) {
            ++g->zeros;
        }
        e = agr_ev(BLEU_EV_WRITE_DONE, a->token);
        if (a->len >= 1u && a->data[0] == RCNODE_OP_CONFIG) {
            e.status = 0x113u;      /* built before CONFIG: refused */
        }
        agr_feed(g, &e);
        break;
    case BLEU_ACT_DISCONNECT:
        e = agr_ev(BLEU_EV_DISCONNECT, g->tok_conn);
        e.status = 0x216u;
        agr_feed(g, &e);
        break;
    default:
        break;
    }
}

/* Every action the controller hands out now, answered. */
static void agr_step(agr_t *g)
{
    bleu_act_t a;
    for (int i = 0; i < 64 && ang_node_step(&g->c, g->now, false, &a);
         ++i) {
        agr_act(g, &a);
    }
}

/* @p ms milliseconds, a step each. */
static void agr_run(agr_t *g, uint32_t ms)
{
    for (uint32_t k = 0; k < ms; ++k) {
        ++g->now;
        agr_step(g);
    }
}

/* SETUP's values: ON or OFF, the address, NODE FILTER g->filter. */
static void agr_config(agr_t *g, bool en, const char *addr)
{
    ang_cfg_t cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.en = en;
    strncpy(cfg.addr, addr, sizeof cfg.addr - 1u);
    cfg.bind_seq = g->c.bind_seq;
    cfg.filter = g->filter;
    ang_node_config(&g->c, &cfg, g->now);
}

/* ON, bound to AGR_ADDR with NODE FILTER @p filter, Bluetooth synced, the
 * link up with INFO of the angle role on @p board read. */
static void agr_up(agr_t *g, uint8_t board, uint8_t filter)
{
    memset(g, 0, sizeof *g);
    g->now = 1000u;
    g->board = board;
    g->filter = filter;
    ang_node_init(&g->c);
    agr_config(g, true, AGR_ADDR);
    ang_node_radio(&g->c, IMU_RADIO_READY, g->now);
    agr_run(g, 50u);
}

/* A frame from the node now: the angles in 0.01°, q 1.0000g on both axes,
 * the flags with RCNODE_ANF_NO_YAW, the next seq. */
static void agr_frame(agr_t *g, int16_t x, int16_t y, uint16_t flags)
{
    rcnode_ang_t p;
    memset(&p, 0, sizeof p);
    p.hdr.type = RCNODE_T_ANG;
    p.hdr.seq = g->seq++;
    p.hdr.t_node = g->now * 1000u;
    p.ang_x = x;
    p.ang_y = y;
    p.qx = 10000u;
    p.qy = 10000u;
    p.flags = (uint16_t)(flags | RCNODE_ANF_NO_YAW);
    p.n = 5u;
    p.temp = 31;
    bleu_evt_t e = agr_ev(BLEU_EV_NOTIFY, 0u);
    e.h1 = AGR_STREAM_VAL;
    e.len = (uint8_t)rcnode_enc_ang(&p, e.data, sizeof e.data);
    agr_feed(g, &e);
}

/* The link dropped by the node, and back after the central's backoff. */
static void agr_drop(agr_t *g)
{
    bleu_evt_t d = agr_ev(BLEU_EV_DISCONNECT, g->tok_conn);
    d.status = 0x208u;
    agr_feed(g, &d);
}
