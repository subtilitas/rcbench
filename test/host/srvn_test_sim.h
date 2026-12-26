/**
 * @file srvn_test_sim.h
 * @brief A model of the servo node for SERVO NODE > TEST's suites
 *        (test_srvn_test.c, test_srvn_test_tab.c): it takes the run's
 *        requests and commands and answers with the node's state, rail and
 *        50ms windows.  Only static inline helpers and the state they use.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_SRVN_TEST_SIM_H
#define RCBENCH_SRVN_TEST_SIM_H

#include "nav_rig.h"

#include <string.h>

#include "link_pages.h"
#include "link_pages_power.h"
#include "out_bind.h"
#include "rio.h"
#include "servo_node_drive.h"
#include "srvn_push.h"
/* The tab's state for its drawing, srvn_int.h. */
#include "../../shared/ui/servo_node/srvn_int.h"
#include "ui_text.h"

/** @brief A frame at 60 frames a second. */
#define DT (1.0f / 60.0f)

/** @brief The node's model and the run's requests. */
typedef struct {
    srv_view_t v;         /**< the view the run reads */
    uint32_t   now;       /**< the clock */
    uint16_t   num;       /**< the next window's number */
    srvn_req_t req[512];  /**< requests, in order */
    int        nreq;      /**< their count */
    uint16_t   cmd[RCNODE_SRV_CH]; /**< the last commands */
    int        ncmd;      /**< commands taken */
    bool       arm_asked; /**< an ARM came */
    uint32_t   arm_ms;    /**< when */
    uint32_t   card_ms;   /**< the node reads ARMED this long after the ARM;
                               0 never */
    bool       rail_on;   /**< RAIL ON taken */
    uint32_t   rail_at;   /**< when */
    uint32_t   rail_ms;   /**< the rail reads the set point this long after */
    int16_t    rail_off_mv; /**< the rail reads this off the set point */
    uint16_t   drop_mv;   /**< a port reads this under the rail */
    int16_t    idle_ma;   /**< a servo's current at rest */
    int16_t    hold_ma;   /**< at its end */
    int16_t    move_ma;   /**< moving, 3 windows after a new command */
    int16_t    stall_ma[RCNODE_SRV_CH]; /**< a fixed current, 0 none */
    uint16_t   dead_mv[RCNODE_SRV_CH];  /**< no movement under this rail */
    uint8_t    since[RCNODE_SRV_CH];    /**< windows since a new command */
    bool       sources;   /**< SOURCE requests take */
    bool       safe_owed; /**< a SAFE the next state takes */
    int        drop_cmds; /**< hand-overs of commands lost on the way */
} sim_t;

static sim_t g __attribute__((unused));
static snt_t run __attribute__((unused));

/** @brief The run's request into the model. */
static inline void io_ask(void *ctx, srvn_req_kind_t kind, uint8_t on, uint16_t a, uint16_t b)
{
    sim_t *s = ctx;
    if (s->nreq < (int)(sizeof(s->req) / sizeof(s->req[0]))) {
        s->req[s->nreq++] = (srvn_req_t){ (uint8_t)kind, on, a, b };
    }
    srv_view_t *v = &s->v;
    switch (kind) {
    case SRVN_REQ_SOURCE:
        if (s->sources) {
            for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
                if ((a & (1u << k)) != 0u) {
                    v->w.win.src &= ~(3u << (2u * k));
                    v->w.win.src |= (uint32_t)on << (2u * k);
                }
            }
        }
        break;
    case SRVN_REQ_SETMV:
        v->pw.set_mv = a;
        break;
    case SRVN_REQ_ARM_RUN:
        s->arm_asked = true;
        s->arm_ms = s->now;
        break;
    case SRVN_REQ_SAFE:
        s->arm_asked = false;
        s->safe_owed = true;     /* the node reads SAFE at its next frame */
        break;
    case SRVN_REQ_RAIL:
        s->rail_on = on != 0u;
        s->rail_at = s->now;
        if (on == 0u) {
            v->pw.state = LINK_PW_STATE_OFF;
            v->f.flags &= (uint16_t)~RCNODE_SF_RAIL;
            v->f.rail_mv = 0u;
            v->f.port_on = 0u;
        }
        break;
    case SRVN_REQ_PORT:
        v->f.port_on = on != 0u ? (uint16_t)(v->f.port_on | a)
                                : (uint16_t)(v->f.port_on & ~a);
        break;
    case SRVN_REQ_STALL:
        v->w.win.op = RCNODE_OP_SRV_STALL;
        v->w.win.op_res = RCNODE_SOR_TAKEN;
        v->w.win.op_why = 0u;
        ++v->w.win.op_seq;
        break;
    default:
        break;
    }
}

/** @brief The run's commands into the model. */
static inline void io_cmd(void *ctx, const uint16_t *cmd)
{
    sim_t *s = ctx;
    if (s->drop_cmds > 0) {
        --s->drop_cmds;   /* the panel's queue or the controller lost it */
        return;
    }
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if (cmd[k] != s->cmd[k]) {
            s->since[k] = 0u;
        }
    }
    memcpy(s->cmd, cmd, sizeof(s->cmd));
    ++s->ncmd;
}

/** @brief A linked node, SAFE, streaming at 20 a second, S1 to S9 with a
 *         switch, sources PASS-THROUGH, set point 5.00V, the rail off. */
static inline void sim_init(void)
{
    memset(&g, 0, sizeof(g));
    g.now = 10000u;
    g.num = 1u;
    srv_view_t *v = &g.v;
    v->link = (uint8_t)SRV_LINK_UP;
    v->fresh = true;
    v->win_fresh = true;
    v->win_st = (uint8_t)SRV_WINS_ON;
    v->win_steps = 1u;
    v->pw_fresh = true;
    v->pw_st = (uint8_t)SRV_WINS_ON;
    v->w.have_win = true;
    v->w.since_ms = 900u;
    v->f.arm = RCNODE_SRV_SAFE;
    v->f.board = OUTBIND_BOARD_RSN9;
    v->f.minor = 47u;
    v->f.flags = RCNODE_SF_ACCEPTED | RCNODE_SF_IOMCU;
    v->f.fitted = 0x01FFu;
    v->f.vin_mv = 12000u;
    v->pw.set_mv = 5000u;
    v->pw.state = LINK_PW_STATE_OFF;
    v->w.win.flags = RCNODE_SWF_PASS | RCNODE_SWF_IOMCU | RCNODE_SWF_SENSE;
    v->w.win.src = 0x15555u;   /* every channel PASS-THROUGH */
    v->w.win.have_i = 0x01FFu;
    v->w.win.have_v = 0x01FFu;
    (void)snprintf(v->bound_name, sizeof(v->bound_name), "rcbench-srv-5B20");
    g.card_ms = 400u;
    g.rail_ms = 200u;
    g.idle_ma = 20;
    g.hold_ma = 40;
    g.move_ma = 300;
    g.sources = true;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        g.cmd[k] = RCNODE_CMD_NONE;
        g.since[k] = 10u;
    }
    const snt_io_t io = { io_ask, io_cmd, &g };
    snt_init(&run, &io);
}

/** @brief The model's state at the clock: the card, the rail. */
static inline void sim_state(void)
{
    srv_view_t *v = &g.v;
    if (g.safe_owed) {
        g.safe_owed = false;
        v->f.arm = RCNODE_SRV_SAFE;
    }
    if (g.arm_asked && v->f.arm != RCNODE_SRV_ARMED) {
        v->f.arm = RCNODE_SRV_ARM_ASK;
        if (g.card_ms != 0u && g.now - g.arm_ms >= g.card_ms) {
            v->f.arm = RCNODE_SRV_ARMED;
        }
    }
    if (g.rail_on && g.now - g.rail_at >= g.rail_ms) {
        v->pw.state = LINK_PW_STATE_RUN;
        v->f.flags |= RCNODE_SF_RAIL;
        v->f.rail_mv = (uint16_t)(v->pw.set_mv + g.rail_off_mv);
    } else if (g.rail_on) {
        v->pw.state = 2u;   /* starting */
    }
}

/** @brief The next window, with each servo's current by the model. */
static inline void sim_window(void)
{
    srv_view_t *v = &g.v;
    rcnode_srv_win_t w = v->w.win;
    w.num = g.num++;
    /* The next sense window the stream carries: every second one at 100ms
     * packets. */
    w.swin = (uint16_t)(v->w.win.swin + (v->win_steps == 2u ? 2u : 1u));
    w.state = v->f.arm;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        rcnode_srv_ch_t *c = &w.ch[k];
        const bool on = v->f.rail_mv != 0u && (v->f.port_on & (1u << k)) != 0u;
        const bool alive = on && v->f.rail_mv >= g.dead_mv[k];
        int16_t ma = 0;
        if (on) {
            /* A servo browned out draws its idle current, wherever sent. */
            ma = alive && g.cmd[k] != RCNODE_CMD_NONE && g.cmd[k] != RCNODE_CMD_MAX / 2u
                     ? g.hold_ma : g.idle_ma;
            if (alive && g.since[k] < 3u) {
                ma = g.move_ma;
            }
            if (g.stall_ma[k] != 0) {
                ma = g.stall_ma[k];
            }
        }
        if (g.since[k] < 255u) {
            ++g.since[k];
        }
        c->mean_ma = ma;
        c->max_ma = (int16_t)(ma + 10);
        c->mean_mv = on ? (uint16_t)(v->f.rail_mv - g.drop_mv) : 0u;
        c->out_us = g.cmd[k] != RCNODE_CMD_NONE ? (uint16_t)(1000u + g.cmd[k]) : 0u;
    }
    srvn_push(v, &w, g.now);
    v->win_fresh = true;
}

/** @brief @p ms of the model, a window every 50ms, the run viewing each. */
static inline void sim_run(uint32_t ms)
{
    for (uint32_t t = 0; t < ms; t += 50u) {
        g.now += 50u;
        sim_state();
        sim_window();
        snt_view(&run, &g.v, g.now);
    }
}

/** @brief One window arriving at @p t, the run viewing it. */
static inline void win_at(uint32_t t)
{
    g.now = t;
    sim_state();
    sim_window();
    snt_view(&run, &g.v, g.now);
}

/**
 * @brief Windows every 50ms up to @p t, then one at @p t.
 * @param t The last one's arrival.
 */
static inline void wins_to(uint32_t t)
{
    while (g.now + 50u <= t) {
        win_at(g.now + 50u);
    }
    if (g.now != t) {
        win_at(t);
    }
}

/** @brief The clock moves @p ms with no window: the view only. */
static inline void sim_quiet(uint32_t ms)
{
    g.now += ms;
    sim_state();
    g.v.win_fresh = g.now - g.v.w.win_ms < SRV_WIN_STALE_MS;
    snt_view(&run, &g.v, g.now);
}

/** @brief Run the model until the run ends, 120s at most. */
static inline void sim_to_end(void)
{
    for (int i = 0; i < 2400 && snt_running(&run); ++i) {
        sim_run(50u);
    }
}

/** @brief A short run's settings: S1 to S3, ONE BY ONE + ALL, 4.80V. */
static inline snt_cfg_t cfg_short(void)
{
    snt_cfg_t c;
    memset(&c, 0, sizeof(c));
    c.chans = 0x0007u;
    c.move = SNT_MOVE_BOTH;
    c.sag_mv = SNT_SAG_DEF_MV;
    c.n_steps = 1u;
    c.steps_mv[0] = 4800u;
    c.settle_ms = 100u;
    c.dwell_ms = 200u;
    c.range_pct = 80u;
    c.stall_ma = 2000u;
    c.files = false;
    return c;
}

/** @brief The requests of a kind since index @p from. */
static inline int count(srvn_req_kind_t kind, int from)
{
    int n = 0;
    for (int i = from; i < g.nreq; ++i) {
        n += g.req[i].kind == (uint8_t)kind ? 1 : 0;
    }
    return n;
}

/** @brief The last request of a kind; NULL none. */
static inline const srvn_req_t *last(srvn_req_kind_t kind)
{
    for (int i = g.nreq - 1; i >= 0; --i) {
        if (g.req[i].kind == (uint8_t)kind) {
            return &g.req[i];
        }
    }
    return NULL;
}

/** @brief Every OFF of an end since @p from: the rule, the ports, the
 *         rail, SAFE. */
static inline void all_off_since(int from, uint16_t ports)
{
    bool rule = false, port = false, rail = false, safe = false;
    for (int i = from; i < g.nreq; ++i) {
        const srvn_req_t *r = &g.req[i];
        rule = rule || (r->kind == SRVN_REQ_STALL && r->a == 0u);
        port = port || (r->kind == SRVN_REQ_PORT && r->on == 0u && r->a == ports);
        rail = rail || (r->kind == SRVN_REQ_RAIL && r->on == 0u);
        safe = safe || r->kind == SRVN_REQ_SAFE;
    }
    CHECK(rule);
    CHECK(port);
    CHECK(rail);
    CHECK(safe);
}

/** @brief Start @p c and run to POWER's end: the first step settles. */
static inline void start_to_settle(const snt_cfg_t *c)
{
    CHECK_EQ(snt_start(&run, c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    for (int i = 0; i < 200 && run.st != (uint8_t)SNT_SETTLE && snt_running(&run); ++i) {
        sim_run(50u);
    }
    CHECK_EQ(run.st, (uint8_t)SNT_SETTLE);
}

#endif
