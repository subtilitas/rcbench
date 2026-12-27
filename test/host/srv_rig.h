/**
 * @file
 * @brief The scripted host stack and servo node that test_srv_node and
 *         test_srv_node_win drive srv_node.h with: the node's service and
 *         characteristics, its INFO, its answers to CONTROL writes, its frames
 *         and STATUS, and, with stream_ms set, its RCNODE_T_SRV_WIN every
 *         stream_ms in 40-byte slices echoing the last KAT's clock.
 *
 * old_node makes it one built before the stream: operations 0x19 to 0x1E
 * refused by their op.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "srv_node.h"

/** @brief The handles the rig serves, as bal_rig.h's. @{ */
#define AR_CONN        3u
#define AR_STREAM_VAL  0x0012u
#define AR_STREAM_CCCD 0x0013u
#define AR_STATUS_VAL  0x0015u
#define AR_CONTROL_VAL 0x0017u
#define AR_INFO_VAL    0x0019u
/** @} */

/** @brief The bound node's address. */
#define AR_ADDR "A0:B1:C2:7F:3A:10 R"
/** @brief CONTROL writes kept. */
#define AR_WRITES 128u

/* The rig: the controller, the clock and what the node names and took. */
typedef struct {
    srv_node_t   c;
    uint32_t     now;
    bool         armed;
    bool         unbonded;  /* the link has no bond (srv_node_bonded()) */
    uint8_t      proto, role, board;
    uint16_t     tok_conn;
    unsigned     fail_writes;
    uint16_t     fail_st;       /* the status of those, 0 the default */
    uint16_t     off_st;        /* the node's status for each SRV_POWER OFF and
                                 * SOURCE OFF, 0 taken; the others it takes */
    uint32_t     off_only;      /* the SRV_POWER targets off_st is for, 0 every
                                 * OFF */
    uint16_t     stop_st;       /* the node's status for each STOP, 0 taken */
    uint16_t     safe_st;       /* the same for each SAFE */
    unsigned     stop_tries, safe_tries; /* those it answered so */
    unsigned     off_tries;     /* the OFFs it answered so */
    bool         refuse_lang;   /* built before LANG: refused by its op */
    bool         old_node;      /* built before the stream: 0x19 to 0x1E refused */
    uint32_t     stream_ms;     /* the node streams SRV_WIN this often, 0 not */
    bool         stream_hold;   /* the stream stalls */
    uint32_t     stream_last;   /* the last SRV_WIN sent */
    uint16_t     win_num;       /* the next one's num */
    uint16_t     kat;           /* the last KAT's clock the node took */
    uint8_t      win_state;     /* the state SRV_WIN names */
    uint16_t     note;          /* notifications cut, as the panel's host counts them */
    bool         alive, stopped;
    uint32_t     stop_seq;
    uint8_t      bad_op;        /* the node's status bad_st for the next bad_n
                                 * writes of it, of a RUN the end only */
    uint16_t     bad_st;
    unsigned     bad_n;
    unsigned     bad_tries;     /* those it answered so */
    uint8_t      lang;
    uint8_t      seq;
    unsigned     nw;
    rcnode_ctl_t w[AR_WRITES];
    uint32_t     w_ms[AR_WRITES];
    uint32_t     wr_delay;      /* a write's completion this many ms on, 0 at once */
    bool         wr_held;       /* a write waits for its completion */
    bleu_act_t   wr_act;        /* it */
    uint32_t     wr_due;        /* when it completes */
    uint8_t events;                /* RCNODE_SEV_* of the next frames */
    uint8_t  panel;        /**< the frames' panel field, 0 LINKED */
} rig_t;

static inline bleu_evt_t ev(uint8_t kind, uint16_t token)
{
    bleu_evt_t e;
    memset(&e, 0, sizeof e);
    e.kind = kind;
    e.token = token;
    e.conn = AR_CONN;
    return e;
}

static inline void feed(rig_t *g, const bleu_evt_t *e)
{
    srv_node_event(&g->c, e, g->now);
}

static inline void chr(rig_t *g, uint16_t token, uint16_t id, uint16_t val,
                uint8_t props)
{
    bleu_evt_t e = ev(BLEU_EV_CHR, token);
    rcnode_uuid(id, e.data);
    e.len = 16u;
    e.h1 = (uint16_t)(val - 1u);
    e.h2 = val;
    e.props = props;
    feed(g, &e);
}

/* A write of the controller, answered as the node would: at once, or
 * wr_delay ms later (step() completes it). */
static inline void write(rig_t *g, const bleu_act_t *a)
{
    if (g->wr_delay > 0u && !g->wr_held) {
        g->wr_held = true;
        g->wr_act = *a;
        g->wr_due = g->now + g->wr_delay;
        return;
    }
    bleu_evt_t e = ev(BLEU_EV_WRITE_DONE, a->token);
    if (g->refuse_lang && a->len >= 1u && a->data[0] == RCNODE_OP_LANG) {
        e.status = 0x113u;          /* built before LANG: refused */
    } else if (g->old_node && a->len >= 1u && a->data[0] >= RCNODE_OP_SRV_WINREP
               && a->data[0] <= RCNODE_OP_SRV_CMD) {
        e.status = 0x113u;          /* built before the stream: refused */
    } else if (g->stop_st != 0u && a->len >= 1u
               && a->data[0] == RCNODE_OP_SRV_STOP) {
        ++g->stop_tries;
        e.status = g->stop_st;
    } else if (g->safe_st != 0u && a->len >= 1u
               && a->data[0] == RCNODE_OP_SRV_SAFE) {
        ++g->safe_tries;
        e.status = g->safe_st;
    } else if (g->off_st != 0u && a->len >= 2u
               && (g->off_only == 0u
                   || (a->data[0] == RCNODE_OP_SRV_POWER && a->len >= 4u
                       && ((uint32_t)(a->data[2] | a->data[3] << 8)
                           & g->off_only) != 0u))
               && ((a->data[0] == RCNODE_OP_SRV_POWER && a->data[1] == 0u)
                   || (a->data[0] == RCNODE_OP_SRV_SOURCE
                       && a->data[1] == RCNODE_SSRC_OFF))) {
        ++g->off_tries;
        e.status = g->off_st;
    } else if (g->bad_n > 0u && a->len >= 2u && a->data[0] == g->bad_op
               && (g->bad_op != RCNODE_OP_SRV_RUN
                   || a->data[1] == RCNODE_RUN_END
                   || a->data[1] == RCNODE_RUN_NEXT)) {
        --g->bad_n;
        ++g->bad_tries;
        e.status = g->bad_st;
    } else if (g->fail_writes > 0u) {
        --g->fail_writes;
        e.status = g->fail_st != 0u ? g->fail_st : 0x10Eu;
    } else if (g->nw < AR_WRITES
               && rcnode_dec_ctl(a->data, a->len, &g->w[g->nw])
                      == RCNODE_OK) {
        if (g->w[g->nw].op == RCNODE_OP_SRV_KAT) {
            g->kat = g->w[g->nw].ka_ms;
        }
        g->w_ms[g->nw] = g->now;
        ++g->nw;
    }
    feed(g, &e);
}

/* Answer one action as the host stack and a node would. */
static inline void act(rig_t *g, const bleu_act_t *a)
{
    bleu_evt_t e;
    switch (a->kind) {
    case BLEU_ACT_CONNECT:
        g->tok_conn = a->token;
        e = ev(BLEU_EV_CONNECT, a->token);
        e.h1 = 40u;
        e.h3 = 400u;
        feed(g, &e);
        break;
    case BLEU_ACT_DISC_SVC:
        e = ev(BLEU_EV_SVC, a->token);
        e.h1 = 0x0010u;
        e.h2 = 0x0019u;
        feed(g, &e);
        e = ev(BLEU_EV_SVC_DONE, a->token);
        feed(g, &e);
        break;
    case BLEU_ACT_DISC_CHRS:
        chr(g, a->token, RCNODE_ID_STREAM, AR_STREAM_VAL, BLEU_PROP_NOTIFY);
        chr(g, a->token, RCNODE_ID_STATUS, AR_STATUS_VAL,
            BLEU_PROP_READ | BLEU_PROP_NOTIFY);
        chr(g, a->token, RCNODE_ID_CONTROL, AR_CONTROL_VAL,
            BLEU_PROP_WRITE | BLEU_PROP_WRITE_NR);
        chr(g, a->token, RCNODE_ID_INFO, AR_INFO_VAL, BLEU_PROP_READ);
        e = ev(BLEU_EV_CHR_DONE, a->token);
        feed(g, &e);
        break;
    case BLEU_ACT_DISC_DSCS:
        e = ev(BLEU_EV_DSC, a->token);
        e.h1 = AR_STREAM_CCCD;
        e.data[0] = 0x02u;
        e.data[1] = 0x29u;
        e.len = 2u;
        feed(g, &e);
        e = ev(BLEU_EV_DSC_DONE, a->token);
        feed(g, &e);
        break;
    case BLEU_ACT_MTU:
        e = ev(BLEU_EV_MTU, a->token);
        e.h1 = 247u;
        feed(g, &e);
        break;
    case BLEU_ACT_SUBSCRIBE:
        e = ev(BLEU_EV_WRITE_DONE, a->token);
        feed(g, &e);
        break;
    case BLEU_ACT_READ: {
        rcnode_info_t i;
        memset(&i, 0, sizeof i);
        i.hdr.type = RCNODE_T_INFO;
        i.proto = g->proto;
        i.role = g->role;
        i.board = g->board;
        i.addr[0] = 0x10u;
        i.addr[1] = 0x3Au;
        e = ev(BLEU_EV_READ, a->token);
        e.len = (uint8_t)rcnode_enc_info(&i, e.data, sizeof e.data);
        feed(g, &e);
        break;
    }
    case BLEU_ACT_WRITE:
    case BLEU_ACT_WRITE_NR:
        write(g, a);
        break;
    case BLEU_ACT_DISCONNECT:
        e = ev(BLEU_EV_DISCONNECT, g->tok_conn);
        e.status = 0x216u;
        feed(g, &e);
        break;
    default:
        break;
    }
}

static inline void step(rig_t *g)
{
    bleu_act_t a;
    if (g->wr_held && (int32_t)(g->now - g->wr_due) >= 0) {
        g->wr_held = false;
        const uint32_t d = g->wr_delay;
        g->wr_delay = 0u;           /* answered now, as a node would */
        write(g, &g->wr_act);
        g->wr_delay = d;
    }
    srv_node_panel(&g->c, g->alive, g->stopped, g->stop_seq);
    /* The panel's glue hands the bond in each poll: bonded unless the
     * case says otherwise. */
    srv_node_bonded(&g->c, !g->unbonded && g->c.linked);
    for (int i = 0; i < 64 && srv_node_step(&g->c, g->now, g->armed, &a);
         ++i) {
        act(g, &a);
    }
}

/* One notification cut as the panel's host cuts it: 40 bytes an event. */
static inline void notify_cut(rig_t *g, const uint8_t *b, size_t n)
{
    ++g->note;
    for (size_t at = 0; at < n; at += BLEU_EVT_DATA) {
        bleu_evt_t e = ev(BLEU_EV_NOTIFY, 0u);
        e.h1 = AR_STREAM_VAL;
        e.h2 = (uint16_t)at;
        e.h3 = g->note;
        e.len = (uint8_t)(n - at < BLEU_EVT_DATA ? n - at : BLEU_EVT_DATA);
        memcpy(e.data, b + at, e.len);
        feed(g, &e);
    }
}

/* One SRV_WIN from the node: the next seq and num, the last KAT's clock. */
static inline void send_win(rig_t *g)
{
    rcnode_srv_win_t w;
    memset(&w, 0, sizeof w);
    w.hdr.seq = g->seq++;           /* the node's one STREAM seq */
    w.num = g->win_num++;
    w.state = g->win_state;
    w.flags = RCNODE_SWF_IOMCU | RCNODE_SWF_SENSE;
    w.ka_ms = g->kat;
    w.ka_age_ms = 5u;
    w.have_i = 0x0001u;
    w.ch[0].max_ma = 700;
    uint8_t b[RCNODE_SRV_WIN_LEN];
    (void)rcnode_enc_srv_win(&w, b, sizeof b);
    notify_cut(g, b, sizeof b);
    g->stream_last = g->now;
}

static inline void run(rig_t *g, uint32_t ms)
{
    for (uint32_t k = 0; k < ms; ++k) {
        ++g->now;
        step(g);
        if (g->stream_ms != 0u && !g->stream_hold
            && g->c.win_st != SRV_WINS_OWED && g->c.win_st != SRV_WINS_NONE
            && (uint32_t)(g->now - g->stream_last) >= g->stream_ms) {
            send_win(g);
        }
    }
}

static inline void config(rig_t *g, bool en, const char *addr)
{
    srv_cfg_t cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.en = en;
    strncpy(cfg.addr, addr, sizeof cfg.addr - 1u);
    cfg.bind_seq = g->c.bind_seq;
    cfg.lang = g->lang;
    srv_node_config(&g->c, &cfg, g->now);
}

/* ON, bound to AR_ADDR, Bluetooth synced, the panel alive; INFO names the
 * servo role on the ES3C28P. */
static inline void rig_init(rig_t *g)
{
    memset(g, 0, sizeof *g);
    g->now = 1000u;
    g->proto = RCNODE_PROTO;
    g->role = RCNODE_ROLE_SERVO;
    g->board = RCNODE_BOARD_ES3C28P;
    g->alive = true;
    g->old_node = true;   /* test_srv_node_win sets it false */
    srv_node_init(&g->c);
    config(g, true, AR_ADDR);
    srv_node_radio(&g->c, IMU_RADIO_READY, g->now);
}

/* rig_init(), and the link up with INFO read. */
static inline void rig_up(rig_t *g)
{
    rig_init(g);
    run(g, 50u);
}

/* A frame from the node: its arm state, flags and ports, the next seq. */
static inline void frame(rig_t *g, uint8_t arm, uint16_t flags, uint16_t ports)
{
    rcnode_srv_t p;
    memset(&p, 0, sizeof p);
    p.hdr.seq = g->seq++;
    p.hdr.t_node = g->now * 1000u;
    p.panel = g->panel != 0u ? g->panel : RCNODE_SRV_LINKED;
    p.arm = arm;
    p.flags = (uint16_t)(flags | RCNODE_SF_IOMCU);
    p.board = 4u;
    p.minor = 47u;
    p.port_on = ports;
    p.rail_mv = 6000u;
    p.vin_mv = 15000u;
    p.events = g->events;
    bleu_evt_t e = ev(BLEU_EV_NOTIFY, 0u);
    e.h1 = AR_STREAM_VAL;
    e.len = (uint8_t)rcnode_enc_srv(&p, e.data, sizeof e.data);
    feed(g, &e);
}

static inline void status(rig_t *g, uint16_t mv, uint16_t flags)
{
    rcnode_status_t st;
    memset(&st, 0, sizeof st);
    st.hdr.type = RCNODE_T_STATUS;
    st.vbat = mv;
    st.flags = flags;
    st.fw[0] = 0u;
    st.fw[1] = 24u;
    st.fw[2] = 3u;
    bleu_evt_t e = ev(BLEU_EV_NOTIFY, 0u);
    e.h1 = AR_STREAM_VAL;
    e.len = (uint8_t)rcnode_enc_status(&st, e.data, sizeof e.data);
    feed(g, &e);
}

static inline void adv(rig_t *g, uint8_t last, int8_t rssi, uint8_t role)
{
    const uint8_t a[6] = { last, 0x3Au, 0x7Fu, 0xC2u, 0xB1u, 0xA0u };
    bleu_evt_t e = ev(BLEU_EV_ADV, 0u);
    e.addr.val[0] = last;
    e.addr.type = BLEU_ADDR_RANDOM;
    e.rssi = rssi;
    e.len = (uint8_t)rcnode_adv_build(role, a, e.data, sizeof e.data);
    feed(g, &e);
}

/* The writes of op @p op the node took from index @p from on. */
static inline unsigned writes_of(const rig_t *g, uint8_t op, unsigned from)
{
    unsigned n = 0u;
    for (unsigned i = from; i < g->nw; ++i) {
        n += g->w[i].op == op ? 1u : 0u;
    }
    return n;
}

/* Forget the writes taken so far. */
static inline void clear_writes(rig_t *g)
{
    g->nw = 0u;
}

