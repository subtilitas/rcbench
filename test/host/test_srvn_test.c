/**
 * @file test_srvn_test.c
 * @brief SERVO NODE > TEST (srvn_test.h, srvn_test_tab.c): the run against
 *        a model of the node that takes the run's requests, at its limits:
 *        the default channel list (switch, no BEC, no throttle); the rail
 *        at the step under 3000ms and the error at 3000ms; 50mV from the
 *        step; SAG LIMIT 0.50V with a sag of 0.49V and 0.50V and SAG LIMIT
 *        OFF; a stall on one channel ending the whole run, the node's stall
 *        stop and the panel's own two windows past the node's rule; late
 *        window gaps at 149/150ms, a second at 9999ms and 10000ms, a gap of
 *        300ms; the node's card closed and its 11000ms; PREP's 3000ms; the
 *        sources as they were after the run; NOT MEASURABLE, FAIL and the
 *        brown-out walk; the files' lines in their order, the rows a full
 *        ring drops, the report's ABORTED line for every end; and the tab
 *        through the router: STOP TEST on the press with 2 and 3 contacts
 *        down, the HV hold, the lists, the commands' mailbox.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nav_rig.h"

#include <string.h>

#include "link_pages.h"
#include "link_pages_power.h"
#include "out_bind.h"
#include "rio.h"
#include "servo_node_drive.h"
#include "srvn_push.h"
/* The tab's state for its drawing, srvn_int.h. */
#include "../../shared/ui/srvn_int.h"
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
} sim_t;

static sim_t g;
static snt_t run;

/** @brief The run's request into the model. */
static void io_ask(void *ctx, srvn_req_kind_t kind, uint8_t on, uint16_t a, uint16_t b)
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
    case SRVN_REQ_ARM:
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
static void io_cmd(void *ctx, const uint16_t *cmd)
{
    sim_t *s = ctx;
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
static void sim_init(void)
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
static void sim_state(void)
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
static void sim_window(void)
{
    srv_view_t *v = &g.v;
    rcnode_srv_win_t w = v->w.win;
    w.num = g.num++;
    w.state = v->f.arm;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        rcnode_srv_ch_t *c = &w.ch[k];
        const bool on = v->f.rail_mv != 0u && (v->f.port_on & (1u << k)) != 0u;
        const bool alive = on && v->f.rail_mv >= g.dead_mv[k];
        int16_t ma = 0;
        if (on) {
            ma = g.cmd[k] != RCNODE_CMD_NONE && g.cmd[k] != RCNODE_CMD_MAX / 2u ? g.hold_ma
                                                                               : g.idle_ma;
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
static void sim_run(uint32_t ms)
{
    for (uint32_t t = 0; t < ms; t += 50u) {
        g.now += 50u;
        sim_state();
        sim_window();
        snt_view(&run, &g.v, g.now);
    }
}

/** @brief One window arriving at @p t, the run viewing it. */
static void win_at(uint32_t t)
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
static void wins_to(uint32_t t)
{
    while (g.now + 50u <= t) {
        win_at(g.now + 50u);
    }
    if (g.now != t) {
        win_at(t);
    }
}

/** @brief The clock moves @p ms with no window: the view only. */
static void sim_quiet(uint32_t ms)
{
    g.now += ms;
    sim_state();
    g.v.win_fresh = g.now - g.v.w.win_ms < SRV_WIN_STALE_MS;
    snt_view(&run, &g.v, g.now);
}

/** @brief Run the model until the run ends, 120s at most. */
static void sim_to_end(void)
{
    for (int i = 0; i < 2400 && snt_running(&run); ++i) {
        sim_run(50u);
    }
}

/** @brief A short run's settings: S1 to S3, ONE BY ONE + ALL, 4.80V. */
static snt_cfg_t cfg_short(void)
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
static int count(srvn_req_kind_t kind, int from)
{
    int n = 0;
    for (int i = from; i < g.nreq; ++i) {
        n += g.req[i].kind == (uint8_t)kind ? 1 : 0;
    }
    return n;
}

/** @brief The last request of a kind; NULL none. */
static const srvn_req_t *last(srvn_req_kind_t kind)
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
static void all_off_since(int from, uint16_t ports)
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
static void start_to_settle(const snt_cfg_t *c)
{
    CHECK_EQ(snt_start(&run, c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    for (int i = 0; i < 200 && run.st != (uint8_t)SNT_SETTLE && snt_running(&run); ++i) {
        sim_run(50u);
    }
    CHECK_EQ(run.st, (uint8_t)SNT_SETTLE);
}

/* ------------------------------------------------------------- the start */

TEST_CASE(the_default_channels_have_a_switch_no_bec_and_no_throttle)
{
    sim_init();
    g.v.f.fitted = 0x01EFu;        /* S5 has no switch */
    g.v.pw.bec = 0x0004u;          /* S3 a BEC */
    CHECK_EQ(snt_default_chans(&g.v, 0x00FFu), 0x00EBu);   /* S9 a throttle */
    g.v.pw_fresh = false;          /* a BEC not known: not judged */
    CHECK_EQ(snt_default_chans(&g.v, 0x01FFu), 0x01EFu);
    CHECK_EQ(snt_default_chans(NULL, 0x01FFu), 0u);
}

TEST_CASE(start_is_refused_with_its_first_reason)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    unsigned bad = 99u;
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, &bad), SNT_WHY_OK);
    CHECK_EQ(snt_why(NULL, &c, &g.v, 0u, NULL), SNT_WHY_NO_NODE);
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x0005u, &bad), SNT_WHY_NO_SLOT);
    CHECK_EQ(bad, 1u);             /* S2 */
    g.v.pw.bec = 0x0004u;
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, &bad), SNT_WHY_BEC);
    CHECK_EQ(bad, 2u);
    g.v.pw.bec = 0u;
    c.chans = 0u;
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, NULL), SNT_WHY_NO_CHANS);
    c = cfg_short();
    c.steps_mv[0] = 7400u;         /* HV without HV SERVO */
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, NULL), SNT_WHY_NO_STEPS);
    c.hv = true;
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, NULL), SNT_WHY_OK);
    c = cfg_short();
    g.v.pw.set_mv = 0u;
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, NULL), SNT_WHY_NO_SET);
    g.v.pw.set_mv = 5000u;
    g.v.f.arm = RCNODE_SRV_ARMED;
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, NULL), SNT_WHY_NOT_SAFE);
    g.v.f.arm = RCNODE_SRV_SAFE;
    g.v.stopped = true;
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, NULL), SNT_WHY_STOPPED);
    g.v.stopped = false;
    g.v.win_fresh = false;
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, NULL), SNT_WHY_NO_STREAM);
    g.v.fresh = false;
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, NULL), SNT_WHY_NO_NODE);
    g.v.fresh = true;
    g.v.win_fresh = true;
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, NULL), SNT_WHY_RUNNING);
    char t[128];
    for (int w = SNT_WHY_OK; w <= SNT_WHY_NO_SET; ++w) {
        (void)snt_why_text((snt_why_t)w, 2u, t, sizeof(t));
        CHECK(w == SNT_WHY_OK ? t[0] == '\0' : t[0] != '\0');
    }
    (void)snt_why_text(SNT_WHY_NO_SLOT, 99u, t, sizeof(t));
    CHECK(strstr(t, "S1") != NULL);
}

TEST_CASE(prep_sets_bench_and_the_set_point_then_asks_arm)
{
    sim_init();
    const snt_cfg_t c = cfg_short();
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    const srvn_req_t *src = last(SRVN_REQ_SOURCE);
    CHECK(src != NULL && src->on == RCNODE_SSRC_BENCH && src->a == 0x0007u);
    const srvn_req_t *mv = last(SRVN_REQ_SETMV);
    CHECK(mv != NULL && mv->a == 4800u && mv->on == 0u);   /* rail off: no hold */
    CHECK_EQ(count(SRVN_REQ_ARM, 0), 0);
    sim_run(50u);
    CHECK_EQ(count(SRVN_REQ_ARM, 0), 1);
    CHECK_EQ(run.st, (uint8_t)SNT_ARM);
    CHECK_EQ(g.ncmd, 0);           /* no command before ARMED */
}

TEST_CASE(prep_not_read_back_in_3000ms_ends_with_nothing_on)
{
    sim_init();
    g.sources = false;             /* the node takes no SOURCE */
    const snt_cfg_t c = cfg_short();
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    const uint32_t t0 = g.now;
    sim_quiet(2999u);
    CHECK_EQ(run.st, (uint8_t)SNT_PREP);
    sim_quiet(1u);
    CHECK_EQ(g.now - t0, 3000u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_PREP);
    CHECK_EQ(count(SRVN_REQ_ARM, 0), 0);
    CHECK_EQ(count(SRVN_REQ_SAFE, 0), 0);
    CHECK_EQ(count(SRVN_REQ_RAIL, 0), 0);
    CHECK_EQ(run.errors, 0u);
}

TEST_CASE(the_card_closed_or_11000ms_ends_the_run_safe)
{
    sim_init();
    g.card_ms = 0u;                /* nobody holds the card */
    const snt_cfg_t c = cfg_short();
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    sim_run(50u);
    const uint32_t ask = g.now;
    while (g.now - ask < 10950u) {
        sim_run(50u);
    }
    CHECK_EQ(run.st, (uint8_t)SNT_ARM);
    sim_run(50u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_CARD);
    CHECK_EQ(count(SRVN_REQ_SAFE, 0), 1);
    CHECK_EQ(count(SRVN_REQ_RAIL, 0), 0);
    /* The card shown and closed without its hold. */
    sim_init();
    g.card_ms = 0u;
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    sim_run(200u);
    CHECK_EQ(g.v.f.arm, RCNODE_SRV_ARM_ASK);
    g.arm_asked = false;
    g.v.f.arm = RCNODE_SRV_SAFE;
    sim_run(50u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_CARD);
}

/* -------------------------------------------------------------- the rail */

TEST_CASE(the_rail_at_the_step_under_3000ms_runs_and_at_3000ms_is_an_error)
{
    sim_init();
    g.rail_ms = 5000u;             /* the rail comes late */
    const snt_cfg_t c = cfg_short();
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    for (int i = 0; i < 100 && run.st != (uint8_t)SNT_POWER; ++i) {
        sim_run(50u);
    }
    CHECK_EQ(run.st, (uint8_t)SNT_POWER);
    const int from = g.nreq;
    const uint32_t t0 = run.t0;
    CHECK(last(SRVN_REQ_RAIL) != NULL && last(SRVN_REQ_RAIL)->on == 1u);
    const srvn_req_t *p = last(SRVN_REQ_PORT);
    CHECK(p != NULL && p->on == 1u && p->a == 0x0007u);
    const srvn_req_t *st = last(SRVN_REQ_STALL);
    CHECK(st != NULL && st->a == 0x0007u && st->b == 2000u && st->on == 20u);
    CHECK(g.ncmd >= 1);
    CHECK_EQ(g.cmd[0], 500u);
    CHECK_EQ(g.cmd[3], RCNODE_CMD_NONE);
    wins_to(t0 + 2950u);
    g.now += 49u;
    sim_quiet(0u);
    CHECK_EQ(g.now - t0, 2999u);
    CHECK_EQ(run.st, (uint8_t)SNT_POWER);
    g.rail_ms = 0u;                /* ready exactly at 3000ms: too late */
    sim_quiet(1u);
    CHECK_EQ(g.now - t0, 3000u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_RAIL);
    CHECK_EQ(run.errors, 1u);
    CHECK_EQ(run.err_end, (uint8_t)SNT_END_RAIL);
    all_off_since(from, 0x0007u);
    /* Ready at 2999ms: the step runs. */
    sim_init();
    g.rail_ms = 5000u;
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    for (int i = 0; i < 100 && run.st != (uint8_t)SNT_POWER; ++i) {
        sim_run(50u);
    }
    const uint32_t t1 = run.t0;
    wins_to(t1 + 2950u);
    g.now += 48u;
    g.rail_ms = 0u;
    sim_quiet(1u);
    CHECK_EQ(g.now - t1, 2999u);
    CHECK_EQ(run.st, (uint8_t)SNT_SETTLE);
    CHECK_EQ(run.errors, 0u);
}

TEST_CASE(the_rail_within_50mv_of_the_step_is_at_it_and_51mv_is_not)
{
    sim_init();
    g.rail_off_mv = -50;
    const snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    sim_init();
    g.rail_off_mv = 51;
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    sim_run(4000u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_RAIL);
    CHECK_EQ(run.errors, 1u);
}

/* --------------------------------------------------------------- the run */

TEST_CASE(a_whole_run_passes_and_restores_the_sources)
{
    sim_init();
    g.v.w.win.src = 0x15555u & ~(3u << 2u);   /* S2 OFF, the rest PASS */
    snt_cfg_t c = cfg_short();
    c.n_steps = 2u;
    c.steps_mv[1] = 6000u;
    start_to_settle(&c);
    CHECK(run.steps[0].run);
    sim_to_end();
    CHECK_EQ(run.end, (uint8_t)SNT_END_DONE);
    CHECK(run.steps[1].run);
    for (unsigned k = 0; k < 3u; ++k) {
        CHECK_EQ(run.verdict[k], (uint8_t)SNT_V_PASS);
        /* 2 moves ONE BY ONE and 2 ALL TOGETHER a step, all seen. */
        CHECK_EQ(run.steps[0].c[k].moves, 4u);
        CHECK_EQ(run.steps[0].c[k].seen, 4u);
        CHECK(run.steps[0].c[k].idle_ok);
        CHECK_EQ(run.steps[0].c[k].idle_ma, 20);
        CHECK_EQ(run.steps[0].c[k].hold_ma, 40);
        CHECK_EQ(run.steps[0].c[k].peak_ma, 310);
    }
    CHECK_EQ(run.verdict[3], (uint8_t)SNT_V_NONE);
    CHECK(!run.run_fail);
    CHECK_EQ(run.stall_rule, 2u);
    CHECK_EQ(run.steps[1].mv, 6000u);
    /* A raise with the rail on carries the run's hold. */
    bool raised = false;
    for (int i = 0; i < g.nreq; ++i) {
        raised = raised || (g.req[i].kind == SRVN_REQ_SETMV && g.req[i].a == 6000u
                            && g.req[i].on == 1u);
    }
    CHECK(raised);
    /* The end: OFFs, then SAFE read, then the sources as they were. */
    CHECK_EQ(run.st, (uint8_t)SNT_END);
    const int before = g.nreq;
    sim_run(50u);
    CHECK_EQ(run.st, (uint8_t)SNT_IDLE);
    CHECK_EQ(count(SRVN_REQ_SOURCE, before), 2);
    bool off = false, pass = false;
    for (int i = before; i < g.nreq; ++i) {
        const srvn_req_t *r = &g.req[i];
        off = off || (r->kind == SRVN_REQ_SOURCE && r->on == RCNODE_SSRC_OFF && r->a == 0x0002u);
        pass = pass || (r->kind == SRVN_REQ_SOURCE && r->on == RCNODE_SSRC_PASS
                        && r->a == 0x0005u);
    }
    CHECK(off);
    CHECK(pass);
    sim_run(500u);
    CHECK_EQ(count(SRVN_REQ_SOURCE, before), 2);   /* once */
}

TEST_CASE(the_sources_wait_for_the_stop_to_end_and_go_with_the_link)
{
    sim_init();
    const snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    g.v.stopped = true;
    sim_run(50u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_STOP);
    CHECK_EQ(run.errors, 0u);       /* the panel's own stop counts there */
    const int before = g.nreq;
    sim_run(500u);
    CHECK_EQ(run.st, (uint8_t)SNT_IDLE);
    CHECK_EQ(count(SRVN_REQ_SOURCE, before), 0);   /* stopped: later */
    g.v.stopped = false;
    sim_run(50u);
    CHECK_EQ(count(SRVN_REQ_SOURCE, before), 1);
    /* The link ends before the stop does: nothing restored. */
    sim_init();
    start_to_settle(&c);
    g.v.stopped = true;
    sim_run(500u);
    g.v.fresh = false;
    sim_quiet(50u);
    g.v.fresh = true;
    g.v.stopped = false;
    const int n = g.nreq;
    sim_run(100u);
    CHECK_EQ(count(SRVN_REQ_SOURCE, n), 0);
}

TEST_CASE(sag_limit_050v_passes_049v_fails_050v_and_off_checks_none)
{
    static const struct { uint16_t drop, limit; bool fail; } k[] = {
        { 490u, 500u, false }, { 500u, 500u, true }, { 900u, 0u, false },
    };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        sim_init();
        g.drop_mv = k[i].drop;
        snt_cfg_t c = cfg_short();
        c.chans = 0x0001u;
        c.move = SNT_MOVE_ALL;
        c.sag_mv = k[i].limit;
        start_to_settle(&c);
        sim_to_end();
        CHECK_EQ(run.end, (uint8_t)SNT_END_DONE);
        CHECK_EQ(run.steps[0].sag_mv, k[i].drop);
        CHECK_EQ(run.sag_fail, k[i].fail);
        CHECK_EQ(run.run_fail, k[i].fail);
        CHECK_EQ(run.verdict[0], (uint8_t)SNT_V_PASS);
    }
}

TEST_CASE(an_unseen_move_is_not_measurable_and_idle_over_its_limit_fails)
{
    sim_init();
    g.dead_mv[1] = 9000u;          /* S2 never moves */
    snt_cfg_t c = cfg_short();
    c.chans = 0x0003u;
    c.move = SNT_MOVE_ALL;
    start_to_settle(&c);
    sim_to_end();
    CHECK_EQ(run.end, (uint8_t)SNT_END_DONE);
    CHECK_EQ(run.verdict[0], (uint8_t)SNT_V_PASS);
    CHECK_EQ(run.verdict[1], (uint8_t)SNT_V_UNSEEN);
    CHECK_EQ(run.steps[0].c[1].seen, 0u);
    CHECK(!run.run_fail);
    sim_init();
    c.idle_max_ma = 19u;
    c.hold_max_ma = 40u;           /* at its limit: not over */
    start_to_settle(&c);
    sim_to_end();
    CHECK_EQ(run.verdict[0], (uint8_t)SNT_V_FAIL);
    CHECK_EQ(run.fails[0], SNT_F_IDLE);
    CHECK(run.run_fail);
}

TEST_CASE(the_brown_out_walk_finds_where_each_servo_stops_moving)
{
    sim_init();
    g.dead_mv[1] = 4200u;          /* S2 moves down to 4.50V, not at 4.00V */
    snt_cfg_t c = cfg_short();
    c.chans = 0x0003u;
    c.move = SNT_MOVE_ALL;
    c.brownout = true;
    c.bo_floor_mv = 3000u;
    c.bo_step_mv = 500u;
    start_to_settle(&c);
    sim_to_end();
    CHECK_EQ(run.end, (uint8_t)SNT_END_DONE);
    CHECK_EQ(run.n_bo, 5u);        /* 5.00, 4.50, 4.00, 3.50, 3.00V */
    CHECK_EQ(run.bo_mv[0], 0u);    /* moved at every voltage */
    CHECK_EQ(run.bo_mv[1], 4000u);
    CHECK_EQ(run.verdict[1], (uint8_t)SNT_V_PASS);
    /* A floor off the grid is the last voltage itself. */
    sim_init();
    c.bo_step_mv = 700u;
    g.dead_mv[0] = 9000u;
    g.dead_mv[1] = 9000u;          /* both gone at the first voltage */
    start_to_settle(&c);
    sim_to_end();
    CHECK_EQ(run.n_bo, 4u);        /* 5.00, 4.30, 3.60, 3.00V */
    CHECK_EQ(run.bo_mv[0], 5000u);
    CHECK_EQ(run.bo_k, 0u);        /* the walk stops when all are gone */
}

/* ------------------------------------------------------------ the stops */

TEST_CASE(a_stall_on_one_channel_ends_the_whole_run)
{
    sim_init();
    const snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    const int from = g.nreq;
    /* The node's stall stop on S2: its STOP, the channel in the op fields. */
    g.v.f.arm = RCNODE_SRV_SAFE;
    g.arm_asked = false;
    g.v.w.win.op = RCNODE_OP_SRV_STALL;
    g.v.w.win.op_res = RCNODE_SOR_TAKEN;
    g.v.w.win.op_why = 2u;
    ++g.v.w.win.op_seq;
    sim_run(50u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_STALL);
    CHECK_EQ(run.end_ch, 2u);
    CHECK_EQ(run.errors, 0u);      /* the node's STOP is the pair's error */
    all_off_since(from, 0x0007u);
    /* The node does not stop: the panel's own, 2 windows past its rule. */
    sim_init();
    start_to_settle(&c);
    g.stall_ma[0] = 2000;          /* at the threshold */
    const uint32_t t0 = g.now;
    sim_run((uint32_t)(run.stall_wins + SNT_STALL_EXTRA - 1u) * 50u);
    CHECK(snt_running(&run));
    sim_run(50u);
    CHECK_EQ(g.now - t0, 22u * 50u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_STALL_P);
    CHECK_EQ(run.end_ch, 1u);
    CHECK_EQ(run.errors, 1u);
    CHECK(run.fails[0] & SNT_F_STALL);
    /* 1mA under it: no stop, no fail. */
    sim_init();
    start_to_settle(&c);
    g.stall_ma[0] = 1999;
    sim_run(2000u);
    CHECK(snt_running(&run));
    CHECK_EQ(run.fails[0], 0u);
}

TEST_CASE(the_node_refusing_the_stall_rule_is_named_in_the_report)
{
    sim_init();
    const snt_cfg_t c = cfg_short();
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    for (int i = 0; i < 100 && run.st != (uint8_t)SNT_POWER; ++i) {
        sim_run(50u);
    }
    g.v.w.win.op_res = RCNODE_SOR_REFUSED;
    g.v.w.win.op_why = RCNODE_SOY_NO_PANEL;
    sim_run(50u);
    CHECK_EQ(run.stall_rule, 3u);
    char line[SNT_LINE_MAX];
    bool named = false;
    for (unsigned i = 0; snt_report_line(&run, i, line, sizeof(line)); ++i) {
        named = named || strstr(line, "4.00A critical limit was the only") != NULL;
    }
    CHECK(named);
}

TEST_CASE(late_window_gaps_ride_once_in_10s_and_300ms_ends_the_run)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    c.settle_ms = 30000u;          /* long enough for 10s of windows */
    start_to_settle(&c);
    win_at(g.now + 149u);          /* 149ms: not late */
    CHECK_EQ(run.lates, 0u);
    win_at(g.now + 150u);          /* 150ms: late, rides */
    CHECK_EQ(run.lates, 1u);
    CHECK_EQ(run.gap_ms, 150u);    /* for the next row of the CSV */
    const uint32_t first = g.now;
    wins_to(first + 9999u - 150u);
    CHECK(snt_running(&run));
    win_at(first + 9999u);         /* a second, 9999ms after the first */
    CHECK_EQ(run.end, (uint8_t)SNT_END_LATE);
    CHECK_EQ(run.errors, 1u);
    /* At 10000ms it rides. */
    sim_init();
    start_to_settle(&c);
    win_at(g.now + 200u);
    const uint32_t f2 = g.now;
    wins_to(f2 + 10000u - 150u);
    win_at(f2 + 10000u);
    CHECK(snt_running(&run));
    CHECK_EQ(run.lates, 2u);
    /* A late gap within 10s of that one: an error, 299ms long too. */
    win_at(g.now + 299u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_LATE);
    /* 300ms without a window: the stream is lost. */
    sim_init();
    start_to_settle(&c);
    win_at(g.now + 299u);          /* the first late gap: rides */
    CHECK(snt_running(&run));
    win_at(g.now + 300u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_STREAM);
    CHECK_EQ(run.errors, 0u);      /* srv_node's error, not this run's */
    /* 100ms windows: late from 250ms. */
    sim_init();
    g.v.win_steps = 2u;
    start_to_settle(&c);
    win_at(g.now + 249u);
    CHECK_EQ(run.lates, 0u);
    win_at(g.now + 250u);
    CHECK_EQ(run.lates, 1u);
}

TEST_CASE(a_view_with_no_window_for_300ms_ends_the_run)
{
    sim_init();
    const snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    sim_quiet(299u);
    CHECK(snt_running(&run));
    sim_quiet(1u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_STREAM);
}

TEST_CASE(stop_link_trip_and_leaving_armed_end_the_run_with_every_off)
{
    static const snt_end_t k_end[] = {
        SNT_END_STOP, SNT_END_LINK, SNT_END_TRIP, SNT_END_LEFT, SNT_END_USER, SNT_END_SCREEN,
    };
    for (size_t i = 0; i < sizeof(k_end) / sizeof(k_end[0]); ++i) {
        sim_init();
        const snt_cfg_t c = cfg_short();
        start_to_settle(&c);
        sim_run(1500u);            /* into the moves */
        const int from = g.nreq;
        switch (k_end[i]) {
        case SNT_END_STOP:   g.v.stopped = true; break;
        case SNT_END_LINK:   g.v.fresh = false; break;
        case SNT_END_TRIP:   ++g.v.trips; break;
        case SNT_END_LEFT:   g.v.f.arm = RCNODE_SRV_SAFE; g.arm_asked = false; break;
        default:             snt_abort(&run, k_end[i], g.now); break;
        }
        sim_quiet(1u);
        CHECK_EQ(run.end, (uint8_t)k_end[i]);
        CHECK_EQ(run.errors, 0u);
        all_off_since(from, 0x0007u);
        const int n = g.ncmd;
        sim_run(500u);
        CHECK_EQ(g.ncmd, n);       /* no command after the end */
    }
    /* An abort with no run does nothing. */
    sim_init();
    snt_abort(&run, SNT_END_USER, g.now);
    CHECK_EQ(g.nreq, 0);
    CHECK_EQ(run.end, (uint8_t)SNT_END_NONE);
    snt_abort(NULL, SNT_END_USER, 0u);
}

/* ------------------------------------------------------------- the files */

TEST_CASE(the_files_go_open_header_rows_report_end_in_that_order)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    c.chans = 0x0005u;
    c.files = true;
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    const char *text = NULL;
    CHECK_EQ(snt_peek(&run, &text), SNT_OUT_OPEN);
    CHECK(snt_files_busy(&run));
    snt_pop(&run);
    CHECK_EQ(snt_peek(&run, &text), SNT_OUT_CSV);
    CHECK_STR_EQ(text, "time (s);step (V);phase;moving;rail (V);vin (V);window;gap (ms)"
                       ";s1 pulse (us);s1 current (A);s1 max (A);s1 voltage (V)"
                       ";s3 pulse (us);s3 current (A);s3 max (A);s3 voltage (V)");
    snt_pop(&run);
    CHECK_EQ(snt_peek(&run, &text), SNT_OUT_NONE);   /* no row before ARMED */
    for (int i = 0; i < 200 && run.st != (uint8_t)SNT_SETTLE; ++i) {
        sim_run(50u);
        while (snt_peek(&run, &text) == SNT_OUT_CSV) {
            snt_pop(&run);
        }
    }
    sim_run(50u);
    CHECK_EQ(snt_peek(&run, &text), SNT_OUT_CSV);
    CHECK(strstr(text, ";4.80;settle;0;4.800;12.000;") != NULL);
    CHECK(strstr(text, ";1500;0.020;0.030;4.800;1500;0.020;0.030;4.800") != NULL);
    snt_pop(&run);
    /* A full ring drops the rows the card did not take, and counts them. */
    sim_run((SNT_ROWS + 4u) * 50u);
    CHECK_EQ(run.rows_n, SNT_ROWS);
    CHECK_EQ(run.rows_dropped, 4u);
    snt_abort(&run, SNT_END_USER, g.now);
    unsigned rows = 0u, txt = 0u;
    bool aborted = false;
    while (snt_peek(&run, &text) == SNT_OUT_CSV) {
        ++rows;
        snt_pop(&run);
    }
    uint8_t k;
    CHECK_EQ(rows, SNT_ROWS);
    while ((k = snt_peek(&run, &text)) == SNT_OUT_TXT) {
        aborted = aborted || strcmp(text, "ABORTED: STOP TEST") == 0;
        ++txt;
        snt_pop(&run);
    }
    CHECK(aborted);
    CHECK(txt > 15u);
    CHECK_EQ(k, SNT_OUT_END);
    snt_pop(&run);
    CHECK_EQ(snt_peek(&run, &text), SNT_OUT_NONE);
    CHECK(!snt_files_busy(&run));
    snt_pop(&run);                 /* nothing to pop */
    CHECK_EQ(snt_peek(NULL, NULL), SNT_OUT_NONE);
    snt_pop(NULL);
}

TEST_CASE(the_report_names_every_end_and_a_complete_run)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    sim_to_end();
    snt_set_file(&run, "NTEST004.CSV");
    char line[SNT_LINE_MAX];
    unsigned n = 0u;
    bool file = false, step = false, cell = false, verdict = false, ended = false;
    while (snt_report_line(&run, n, line, sizeof(line))) {
        file = file || strcmp(line, "File: NTEST004.CSV") == 0;
        step = step || strncmp(line, "Step 4.80V: lowest rail 4.80V", 29) == 0;
        cell = cell || strcmp(line, "  S2: idle 0.02A, holding 0.04A, peak 0.31A, "
                                    "lowest 4.80V, moves seen 4 of 4") == 0;
        verdict = verdict || strcmp(line, "S3 PASS") == 0;
        ended = ended || strcmp(line, "Ended: COMPLETE") == 0;
        ++n;
    }
    CHECK(file && step && cell && verdict && ended);
    CHECK(!snt_report_line(NULL, 0u, line, sizeof(line)));
    /* Each end's own line, its channel where it names one. */
    for (int e = SNT_END_USER; e < SNT_ENDS; ++e) {
        run.end = (uint8_t)e;
        run.end_ch = e == SNT_END_STALL ? 4u : 0u;
        unsigned i = 0u;
        char want[96];
        snprintf(want, sizeof(want), "ABORTED: %s%s", snt_end_text((snt_end_t)e),
                 e == SNT_END_STALL ? " S4" : "");
        bool seen = false;
        while (snt_report_line(&run, i++, line, sizeof(line))) {
            seen = seen || strcmp(line, want) == 0;
        }
        CHECK(seen);
        CHECK(snt_end_text((snt_end_t)e)[0] != '\0');
    }
    CHECK_STR_EQ(snt_end_text(SNT_END_NONE), "");
    /* The verdict line names a fail's reasons. */
    run.fails[0] = SNT_F_IDLE | SNT_F_HOLD | SNT_F_STALL;
    run.verdict[0] = SNT_V_FAIL;
    run.verdict[1] = SNT_V_UNSEEN;
    run.fails[1] = 0u;
    bool fail = false, unseen = false;
    for (unsigned i = 0; snt_report_line(&run, i, line, sizeof(line)); ++i) {
        fail = fail || strcmp(line, "S1 FAIL: idle current over the limit, holding current "
                                    "over the limit, a window at the stall threshold or "
                                    "over") == 0;
        unseen = unseen || strcmp(line, "S2 NOT MEASURABLE: a move showed no movement") == 0;
    }
    CHECK(fail);
    CHECK(unseen);
}

TEST_CASE(the_csv_row_writes_empty_cells_without_samples)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    c.chans = 0x0001u;
    start_to_settle(&c);
    srv_win_rec_t r;
    memset(&r, 0, sizeof(r));
    r.ms = run.run_ms + 1234u;
    r.win.num = 77u;
    r.win.ch[0].mean_ma = -12;
    r.win.ch[0].max_ma = -3;
    r.win.have_i = 0x0001u;
    char row[SNT_LINE_MAX];
    (void)snt_csv_row(&run, &r, &g.v, row, sizeof(row));
    CHECK(strstr(row, "1.234;4.80;settle;0;") == row);
    CHECK(strstr(row, ";77;0;;-0.012;-0.003;") != NULL);
    CHECK_EQ(snt_csv_row(NULL, &r, &g.v, row, sizeof(row)), 0u);
    CHECK_EQ(snt_csv_row(&run, &r, &g.v, NULL, 0u), 0u);
    CHECK_EQ(snt_csv_header(&c, NULL, 0u), 0u);
    char small[16];
    CHECK_EQ(snt_csv_header(&c, small, sizeof(small)), 15u);   /* held to the buffer */
}

TEST_CASE(phase_names_and_the_commands_follow_the_state)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    c.chans = 0x0003u;
    c.move = SNT_MOVE_ONE;
    start_to_settle(&c);
    CHECK_STR_EQ(snt_phase_name(&run), "settle");
    while (run.st != (uint8_t)SNT_OUT && snt_running(&run)) {
        sim_run(50u);
    }
    CHECK_STR_EQ(snt_phase_name(&run), "move one");
    uint16_t cmd[RCNODE_SRV_CH];
    snt_commands(&run, cmd);
    CHECK_EQ(cmd[0], 900u);        /* 80% of the half travel */
    CHECK_EQ(cmd[1], 500u);
    CHECK_EQ(cmd[2], RCNODE_CMD_NONE);
    CHECK_STR_EQ(snt_phase_name(NULL), "");
    CHECK_EQ(snt_step_mv(NULL), 0u);
    snt_commands(NULL, cmd);
    CHECK_EQ(cmd[0], RCNODE_CMD_NONE);
}

/* -------------------------------------------------------------- the tab */

/** @brief The view as the frame task hands it to SERVO NODE. */
static void tab_view(void)
{
    srvn_screen_set_view(&g.v, g.now);
}

/** @brief A snapshot with a SERVO PWM slot on each of S1 to S9. */
static void slots(void)
{
    static rio_snap_t snap;
    static const uint8_t k_gpio[RCNODE_SRV_CH] = { 20, 16, 18, 24, 22, 26, 28, 30, 32 };
    memset(&snap, 0, sizeof(snap));
    snap.complete = true;
    snap.have_out = true;
    snap.have_cfg = true;
    snap.at_ms = g.now - 100u;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        uint16_t *o = &snap.out[k * LINK_OS_STRIDE];
        o[LINK_OS_DRIVER] = LINK_DRIVER_PWM;
        o[LINK_OS_PIN] = k_gpio[k];
        o[LINK_OS_RANGE] = LINK_OS_RANGE_OF(k, 1u);
        o[LINK_OS_RATE_HZ] = 50u;
        uint16_t *cc = &snap.cfg[k * LINK_CC_STRIDE];
        cc[LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
        cc[LINK_CC_MIN_US] = 1000u;
        cc[LINK_CC_MAX_US] = 2000u;
    }
    servo_node_drive_set_snap(&snap, g.now);
}

/** @brief The center of a part, panel coordinates. */
static void center(srvn_part_t p, int k, int *x, int *y)
{
    const gfx_rect_t r = srvn_part_rect(p, k);
    *x = r.x + r.w / 2;
    *y = UI_BAND_H + r.y + r.h / 2;
}

/** @brief A tap on a part. */
static void tap_part(srvn_part_t p, int k)
{
    int x = 0, y = 0;
    center(p, k, &x, &y);
    tap(x, y);
    ui_router_tick(DT);
}

/** @brief A 2s hold on a part with contact @p id. */
static void hold_part(srvn_part_t p, int k, uint8_t id)
{
    int x = 0, y = 0;
    center(p, k, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, id);
    for (int i = 0; i < 130; ++i) {
        ui_router_tick(DT);
    }
    touch(x, y, TOUCH_EVENT_UP, id);
    ui_router_tick(DT);
}

/** @brief Whether the alert band holds @p t. */
static bool alert_has(const char *t)
{
    return ui_router_alert() != NULL && strstr(ui_router_alert(), t) != NULL;
}

/** @brief A tap on the home tag. */
static void home(void)
{
    const gfx_rect_t r = ui_home_tag_rect(ui_router_title(ui_router_current()));
    tap(r.x + r.w / 2, r.y + r.h / 2);
    ui_router_tick(DT);
}

/** @brief Every request the screen queued, dropped. */
static void drain(void)
{
    while (srvn_screen_take(NULL)) {
    }
}

/** @brief SERVO NODE's TEST tab on top with the model's node. */
static void open_tab(void)
{
    settings_set_store(NULL);
    settings_init();
    fresh();
    to_overview();
    settings_set(SET_SNODE_EN, 1.0f);
    settings_set(SET_LOG_USER, 0.0f);
    sim_init();
    slots();
    tab_view();
    ui_router_goto(SCREEN_SERVO_NODE);
    ui_router_tick(DT);
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_TAB, SRVN_TAB_TEST);
    CHECK_EQ(srvn_screen_tab(), SRVN_TAB_TEST);
    drain();
}

TEST_CASE(the_tab_starts_after_its_hold_and_stop_test_acts_on_the_press)
{
    open_tab();
    CHECK(!srvn_screen_test_busy());
    uint16_t cmd[RCNODE_SRV_CH];
    CHECK(!srvn_screen_take_cmd(cmd));
    /* A short press is a hint: nothing starts. */
    tap_part(SRVN_P_T_RUN, 0);
    CHECK(!srvn_screen_test_busy());
    hold_part(SRVN_P_T_RUN, 0, 0u);
    CHECK(srvn_screen_test_busy());
    srvn_req_t r;
    bool bench = false;
    while (srvn_screen_take(&r)) {
        bench = bench || (r.kind == SRVN_REQ_SOURCE && r.on == RCNODE_SSRC_BENCH
                          && r.a == 0x01FFu);
    }
    CHECK(bench);
    /* STOP TEST as a third contact while two others are down. */
    int x = 0, y = 0;
    center(SRVN_P_T_CHANS, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 1u);
    touch(x + 4, y + 4, TOUCH_EVENT_DOWN, 2u);
    center(SRVN_P_T_RUN, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 3u);
    CHECK(!srvn_screen_test_busy());
    touch(x, y, TOUCH_EVENT_UP, 3u);
    ui_router_tick(DT);
    CHECK(!srvn_screen_take_cmd(cmd));   /* no command after the end */
}

TEST_CASE(the_tab_refuses_start_with_its_reason_and_keeps_choices_while_running)
{
    open_tab();
    servo_node_drive_set_snap(NULL, g.now);   /* no slot read */
    ui_router_set_alert(NULL);
    hold_part(SRVN_P_T_RUN, 0, 0u);
    CHECK(!srvn_screen_test_busy());
    tap_part(SRVN_P_T_RUN, 0);
    CHECK(alert_has("NO CHANNEL CHOSEN"));
    slots();
    tab_view();
    /* The lists: CHANNELS toggles and stays, DEFAULT, MOVE, SAG LIMIT. */
    tap_part(SRVN_P_T_CHANS, 0);
    tap_part(SRVN_P_T_LIST, 0);    /* S1 off */
    tap_part(SRVN_P_T_LIST, 0);    /* and on */
    tap_part(SRVN_P_T_LIST, 1);    /* S2 off */
    uint16_t chans, sag;
    uint8_t move, list;
    bool hv;
    int of;
    (void)sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    CHECK_EQ(chans, 0x01FDu);
    CHECK_EQ(list, 1u);
    tap_part(SRVN_P_T_LIST, (int)RCNODE_SRV_CH);   /* DEFAULT */
    (void)sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    CHECK_EQ(chans, 0x01FFu);
    home();                        /* the home tag closes the list */
    tap_part(SRVN_P_T_MOVE, 0);
    tap_part(SRVN_P_T_LIST, SNT_MOVE_ALL);
    tap_part(SRVN_P_T_SAG, 0);
    tap_part(SRVN_P_T_LIST, 0);    /* OFF */
    (void)sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    CHECK_EQ(move, (uint8_t)SNT_MOVE_ALL);
    CHECK_EQ(sag, 0u);
    CHECK_EQ(list, 0u);
    CHECK_EQ(sn_test_sag(3), 500u);
    CHECK_EQ(sn_test_sag(99), 0u);
    /* HV SERVO: a hold to ON, a tap on the press to OFF. */
    tap_part(SRVN_P_T_HV, 0);
    (void)sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    CHECK(!hv);
    hold_part(SRVN_P_T_HV, 0, 0u);
    (void)sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    CHECK(hv);
    int x = 0, y = 0;
    center(SRVN_P_T_HV, 0, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, 0u);
    (void)sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    CHECK(!hv);
    touch(x, y, TOUCH_EVENT_UP, 0u);
    ui_router_tick(DT);
    /* While a run goes the choices are refused with the reason. */
    hold_part(SRVN_P_T_RUN, 0, 0u);
    CHECK(srvn_screen_test_busy());
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_T_MOVE, 0);
    (void)sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    CHECK_EQ(list, 0u);
    CHECK(alert_has("STOP TEST FIRST"));
    /* Leaving SERVO NODE ends the run. */
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_tick(DT);
    CHECK(!srvn_screen_test_busy());
}

TEST_CASE(the_tab_drives_the_run_and_hands_its_commands_files_and_errors)
{
    open_tab();
    settings_set(SET_LOG_USER, 1.0f);
    settings_set(SET_SERVO_BROWNOUT, 0.0f);
    settings_set(SET_SERVO_SETTLE_MS, 100.0f);
    hold_part(SRVN_P_T_RUN, 0, 0u);
    CHECK(srvn_screen_test_busy());
    const char *text = NULL;
    CHECK_EQ(srvn_screen_test_peek(&text), SNT_OUT_OPEN);
    srvn_screen_test_pop();
    srvn_screen_test_files("USER/LOGS", "NTEST003.CSV", 1u);
    /* The screen's requests into the model, as the panel carries them. */
    const snt_io_t io = { io_ask, io_cmd, &g };
    uint32_t errors = srvn_screen_test_errors();
    bool cmd_seen = false;
    for (int i = 0; i < 900 && srvn_screen_test_errors() == errors; ++i) {
        srvn_req_t r;
        while (srvn_screen_take(&r)) {
            io.ask(&g, (srvn_req_kind_t)r.kind, r.on, r.a, r.b);
        }
        uint16_t cmd[RCNODE_SRV_CH];
        if (srvn_screen_take_cmd(cmd)) {
            io.cmd(&g, cmd);
            cmd_seen = true;
        }
        if (g.v.pw.set_mv == 6000u) {
            g.rail_off_mv = 400;   /* the 6.00V step's rail never reaches it */
        }
        g.now += 50u;
        sim_state();
        sim_window();
        tab_view();
        ui_router_tick(DT);
        while (srvn_screen_test_peek(&text) == SNT_OUT_CSV) {
            srvn_screen_test_pop();
        }
    }
    CHECK(cmd_seen);
    CHECK_EQ(srvn_screen_test_errors(), errors + 1u);
    char alert[160];
    (void)srvn_screen_test_alert(alert, sizeof(alert));
    CHECK_STR_EQ(alert, "SERVO NODE TEST: RAIL NOT AT THE STEP IN 3000ms. SWITCHED TO SAFE, "
                        "ALL OUTPUTS OFF");
    CHECK_EQ(srvn_screen_test_peek(&text), SNT_OUT_TXT);   /* the report follows */
    /* GRAPH and REPORT show after the run; the file is the logger's name. */
    uint16_t chans, sag;
    uint8_t move, list;
    bool hv;
    int of;
    const snt_t *t = sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    CHECK_STR_EQ(t->file, "NTEST003.CSV");
    CHECK(srvn_part_rect(SRVN_P_T_GRAPH, 0).w > 0);
    srvn_screen_test_logger_busy(true);
    CHECK(sn_test_start_refused());
    srvn_screen_test_logger_busy(false);
}

TEST_CASE(a_test_run_writes_no_rsrv_log_beside_it)
{
    open_tab();
    settings_set(SET_LOG_USER, 1.0f);
    settings_set(SET_LOG_AUTO, 1.0f);
    /* A manual log on LOG: START refused until STOP LOG. */
    tap_part(SRVN_P_TAB, SRVN_TAB_LOG);
    tap_part(SRVN_P_LOG_RUN, 0);
    CHECK(srvn_screen_log()->on);
    tap_part(SRVN_P_TAB, SRVN_TAB_TEST);
    ui_router_set_alert(NULL);
    hold_part(SRVN_P_T_RUN, 0, 0u);
    CHECK(!srvn_screen_test_busy());
    CHECK(alert_has("STOP LOG FIRST"));
    tap_part(SRVN_P_TAB, SRVN_TAB_LOG);
    tap_part(SRVN_P_LOG_RUN, 0);   /* STOP LOG */
    CHECK(!srvn_screen_log()->on);
    tap_part(SRVN_P_TAB, SRVN_TAB_TEST);
    hold_part(SRVN_P_T_RUN, 0, 0u);
    CHECK(srvn_screen_test_busy());
    /* While it runs: START LOG refused, and no auto log at the node's ARMED. */
    tap_part(SRVN_P_TAB, SRVN_TAB_LOG);
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_LOG_RUN, 0);
    CHECK(!srvn_screen_log()->on);
    CHECK(alert_has("NTEST FILES HOLD THE RUN"));
    const snt_io_t io = { io_ask, io_cmd, &g };
    for (int i = 0; i < 40; ++i) {
        srvn_req_t r;
        while (srvn_screen_take(&r)) {
            io.ask(&g, (srvn_req_kind_t)r.kind, r.on, r.a, r.b);
        }
        g.now += 50u;
        sim_state();
        sim_window();
        tab_view();
        ui_router_tick(DT);
    }
    CHECK_EQ(g.v.f.arm, RCNODE_SRV_ARMED);
    CHECK(srvn_screen_test_busy());
    CHECK(!srvn_screen_log()->on);
}

int main(void)
{
    RUN(the_default_channels_have_a_switch_no_bec_and_no_throttle);
    RUN(start_is_refused_with_its_first_reason);
    RUN(prep_sets_bench_and_the_set_point_then_asks_arm);
    RUN(prep_not_read_back_in_3000ms_ends_with_nothing_on);
    RUN(the_card_closed_or_11000ms_ends_the_run_safe);
    RUN(the_rail_at_the_step_under_3000ms_runs_and_at_3000ms_is_an_error);
    RUN(the_rail_within_50mv_of_the_step_is_at_it_and_51mv_is_not);
    RUN(a_whole_run_passes_and_restores_the_sources);
    RUN(the_sources_wait_for_the_stop_to_end_and_go_with_the_link);
    RUN(sag_limit_050v_passes_049v_fails_050v_and_off_checks_none);
    RUN(an_unseen_move_is_not_measurable_and_idle_over_its_limit_fails);
    RUN(the_brown_out_walk_finds_where_each_servo_stops_moving);
    RUN(a_stall_on_one_channel_ends_the_whole_run);
    RUN(the_node_refusing_the_stall_rule_is_named_in_the_report);
    RUN(late_window_gaps_ride_once_in_10s_and_300ms_ends_the_run);
    RUN(a_view_with_no_window_for_300ms_ends_the_run);
    RUN(stop_link_trip_and_leaving_armed_end_the_run_with_every_off);
    RUN(the_files_go_open_header_rows_report_end_in_that_order);
    RUN(the_report_names_every_end_and_a_complete_run);
    RUN(the_csv_row_writes_empty_cells_without_samples);
    RUN(phase_names_and_the_commands_follow_the_state);
    RUN(the_tab_starts_after_its_hold_and_stop_test_acts_on_the_press);
    RUN(the_tab_refuses_start_with_its_reason_and_keeps_choices_while_running);
    RUN(the_tab_drives_the_run_and_hands_its_commands_files_and_errors);
    RUN(a_test_run_writes_no_rsrv_log_beside_it);
    return test_summary("srvn_test");
}
