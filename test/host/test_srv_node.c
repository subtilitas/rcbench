/*
 * The servo node's controller on the panel (srv_node.h): the servo role's
 * handler on the rcnode central, over a scripted host stack and node.
 *
 * The failures this is about: a KEEPALIVE sent while the panel is not
 * alive, or without STOP while it stands stopped (the node's heartbeat
 * would edge under a stopped panel); a STOP that waits behind a KEEPALIVE,
 * an ARM or a SAFE, or that is lost with a failed write; an ARM sent while
 * stopped, without a node or after a STOP; a live node's loss not taken as
 * an error, or taken twice; frames of another role, protocol or board
 * taken; a stale frame shown as current; LANG sent again to a node that
 * refused it.
 *
 * SPDX-License-Identifier: MIT
 */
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
    uint8_t      proto, role, board;
    uint16_t     tok_conn;
    unsigned     fail_writes;
    uint16_t     fail_st;       /* the status of those, 0 the default */
    bool         refuse_lang;   /* built before LANG: refused by its op */
    bool         alive, stopped;
    uint32_t     stop_seq;
    uint8_t      lang;
    uint8_t      seq;
    unsigned     nw;
    rcnode_ctl_t w[AR_WRITES];
    uint32_t     w_ms[AR_WRITES];
    uint32_t     wr_delay;      /* a write's completion this many ms on, 0 at once */
    bool         wr_held;       /* a write waits for its completion */
    bleu_act_t   wr_act;        /* it */
    uint32_t     wr_due;        /* when it completes */
} rig_t;

static bleu_evt_t ev(uint8_t kind, uint16_t token)
{
    bleu_evt_t e;
    memset(&e, 0, sizeof e);
    e.kind = kind;
    e.token = token;
    e.conn = AR_CONN;
    return e;
}

static void feed(rig_t *g, const bleu_evt_t *e)
{
    srv_node_event(&g->c, e, g->now);
}

static void chr(rig_t *g, uint16_t token, uint16_t id, uint16_t val,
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
static void write(rig_t *g, const bleu_act_t *a)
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
    } else if (g->fail_writes > 0u) {
        --g->fail_writes;
        e.status = g->fail_st != 0u ? g->fail_st : 0x10Eu;
    } else if (g->nw < AR_WRITES
               && rcnode_dec_ctl(a->data, a->len, &g->w[g->nw])
                      == RCNODE_OK) {
        g->w_ms[g->nw] = g->now;
        ++g->nw;
    }
    feed(g, &e);
}

/* Answer one action as the host stack and a node would. */
static void act(rig_t *g, const bleu_act_t *a)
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

static void step(rig_t *g)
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
    for (int i = 0; i < 64 && srv_node_step(&g->c, g->now, g->armed, &a);
         ++i) {
        act(g, &a);
    }
}

static void run(rig_t *g, uint32_t ms)
{
    for (uint32_t k = 0; k < ms; ++k) {
        ++g->now;
        step(g);
    }
}

static void config(rig_t *g, bool en, const char *addr)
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
static void rig_init(rig_t *g)
{
    memset(g, 0, sizeof *g);
    g->now = 1000u;
    g->proto = RCNODE_PROTO;
    g->role = RCNODE_ROLE_SERVO;
    g->board = RCNODE_BOARD_ES3C28P;
    g->alive = true;
    srv_node_init(&g->c);
    config(g, true, AR_ADDR);
    srv_node_radio(&g->c, IMU_RADIO_READY, g->now);
}

/* rig_init(), and the link up with INFO read. */
static void rig_up(rig_t *g)
{
    rig_init(g);
    run(g, 50u);
}

/* A frame from the node: its arm state, flags and ports, the next seq. */
static void frame(rig_t *g, uint8_t arm, uint16_t flags, uint16_t ports)
{
    rcnode_srv_t p;
    memset(&p, 0, sizeof p);
    p.hdr.seq = g->seq++;
    p.hdr.t_node = g->now * 1000u;
    p.panel = RCNODE_SRV_LINKED;
    p.arm = arm;
    p.flags = (uint16_t)(flags | RCNODE_SF_IOMCU);
    p.board = 4u;
    p.minor = 47u;
    p.port_on = ports;
    p.rail_mv = 6000u;
    p.vin_mv = 15000u;
    bleu_evt_t e = ev(BLEU_EV_NOTIFY, 0u);
    e.h1 = AR_STREAM_VAL;
    e.len = (uint8_t)rcnode_enc_srv(&p, e.data, sizeof e.data);
    feed(g, &e);
}

static void status(rig_t *g, uint16_t mv, uint16_t flags)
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

static void adv(rig_t *g, uint8_t last, int8_t rssi, uint8_t role)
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
static unsigned writes_of(const rig_t *g, uint8_t op, unsigned from)
{
    unsigned n = 0u;
    for (unsigned i = from; i < g->nw; ++i) {
        n += g->w[i].op == op ? 1u : 0u;
    }
    return n;
}

/* Forget the writes taken so far. */
static void clear_writes(rig_t *g)
{
    g->nw = 0u;
}

TEST_CASE(null_arguments_do_nothing)
{
    srv_view_t v;
    bleu_act_t a;
    srv_node_init(NULL);
    srv_node_config(NULL, NULL, 0u);
    srv_node_radio(NULL, IMU_RADIO_READY, 0u);
    srv_node_panel(NULL, true, false, 0u);
    srv_node_event(NULL, NULL, 0u);
    CHECK_EQ(srv_node_scan(NULL, false, 0u), SRV_SCAN_NOT_READY);
    CHECK(!srv_node_bind(NULL, 0u, 0u));
    CHECK(!srv_node_unbind(NULL, 0u));
    CHECK(!srv_node_step(NULL, 0u, false, &a));
    CHECK_EQ(srv_node_arm(NULL, 0u), SRV_ARM_NO_NODE);
    CHECK(!srv_node_safe(NULL));
    CHECK_EQ(srv_node_errors(NULL), 0u);
    CHECK(!srv_node_frame_live(NULL));
    CHECK_EQ(srv_node_link(NULL, 0u), SRV_LINK_OFF);
    memset(&v, 0x5A, sizeof v);
    srv_node_view(NULL, 0u, &v);
    CHECK_EQ(v.link, SRV_LINK_OFF);
    CHECK(!v.fresh);
    srv_node_view(NULL, 0u, NULL);
}

TEST_CASE(a_keepalive_goes_every_50ms_while_the_panel_is_alive)
{
    static rig_t g;
    rig_up(&g);
    CHECK_EQ(srv_node_link(&g.c, g.now), SRV_LINK_QUIET);
    clear_writes(&g);
    run(&g, 1000u);
    const unsigned n = writes_of(&g, RCNODE_OP_SRV_KA, 0u);
    CHECK(n >= 19u && n <= 21u);
    for (unsigned i = 1u; i < g.nw; ++i) {
        if (g.w[i].op == RCNODE_OP_SRV_KA) {
            CHECK_EQ(g.w[i].ka, 0u);
        }
    }
    /* No two KEEPALIVEs closer than 50ms, none further apart than 51ms. */
    uint32_t last = 0u;
    for (unsigned i = 0u; i < g.nw; ++i) {
        if (g.w[i].op != RCNODE_OP_SRV_KA) {
            continue;
        }
        if (last != 0u) {
            CHECK(g.w_ms[i] - last >= SRV_KA_MS);
            CHECK(g.w_ms[i] - last <= SRV_KA_MS + 1u);
        }
        last = g.w_ms[i];
    }
}

TEST_CASE(a_panel_that_is_not_alive_sends_no_keepalive)
{
    static rig_t g;
    rig_up(&g);
    g.alive = false;
    run(&g, 1u);
    clear_writes(&g);
    run(&g, 1000u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_KA, 0u), 0u);
    srv_view_t v;
    srv_node_view(&g.c, g.now, &v);
    CHECK(!v.ka_flowing);
    CHECK(!v.alive);
    g.alive = true;
    run(&g, 100u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_KA, 0u) >= 2u);
}

TEST_CASE(a_stopped_panel_sends_keepalives_with_stop)
{
    static rig_t g;
    rig_up(&g);
    g.stopped = true;
    run(&g, 1u);
    clear_writes(&g);
    run(&g, 500u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_KA, 0u) >= 9u);
    for (unsigned i = 0u; i < g.nw; ++i) {
        if (g.w[i].op == RCNODE_OP_SRV_KA) {
            CHECK_EQ(g.w[i].ka, RCNODE_KA_STOP);
        }
    }
    CHECK(g.c.ka_stops >= 9u);
}

TEST_CASE(a_new_stop_writes_stop_first)
{
    static rig_t g;
    rig_up(&g);
    run(&g, 200u);
    clear_writes(&g);
    const uint32_t stops = g.c.stops;
    /* The first look took the count: no STOP for the value it found. */
    CHECK_EQ(stops, 0u);
    ++g.stop_seq;
    run(&g, 1u);
    CHECK(g.nw >= 1u);
    CHECK_EQ(g.w[0].op, RCNODE_OP_SRV_STOP);
    run(&g, 200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_STOP, 0u), 1u);
}

TEST_CASE(a_stop_waits_only_for_the_write_in_flight)
{
    static rig_t g;
    rig_up(&g);
    run(&g, 100u);
    /* A KEEPALIVE in flight, unanswered: hold its answer by stepping the
     * controller alone. */
    bleu_act_t a;
    g.now += SRV_KA_MS;
    srv_node_panel(&g.c, true, false, 0u);
    CHECK(srv_node_step(&g.c, g.now, false, &a));
    CHECK_EQ(a.data[0], RCNODE_OP_SRV_KA);
    srv_node_panel(&g.c, true, false, 1u);
    bleu_act_t b;
    CHECK(!srv_node_step(&g.c, g.now, false, &b));
    clear_writes(&g);
    g.stop_seq = 1u;
    act(&g, &a);        /* the KEEPALIVE answered */
    step(&g);
    CHECK(g.nw >= 1u);
    CHECK_EQ(g.w[0].op, RCNODE_OP_SRV_KA);
    CHECK(g.nw >= 2u);
    CHECK_EQ(g.w[1].op, RCNODE_OP_SRV_STOP);
}

TEST_CASE(a_stop_that_fails_is_owed_again)
{
    static rig_t g;
    rig_up(&g);
    run(&g, 100u);
    g.fail_writes = 1u;
    g.fail_st = BLEU_STATUS_TIMEOUT;
    clear_writes(&g);
    ++g.stop_seq;
    run(&g, 1u);
    CHECK_EQ(g.c.wr_failed, 1u);
    /* The failed STOP went again, first: the node took that one. */
    CHECK_EQ(g.c.stops, 2u);
    CHECK(g.nw >= 1u);
    CHECK_EQ(g.w[0].op, RCNODE_OP_SRV_STOP);
}

TEST_CASE(arm_needs_a_current_frame_a_live_panel_and_no_stop)
{
    static rig_t g;
    rig_up(&g);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_NO_NODE);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    g.stopped = true;
    run(&g, 1u);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_STOPPED);
    g.stopped = false;
    g.alive = false;
    run(&g, 1u);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_DEAD);
    CHECK_EQ(g.c.arm_refused, 3u);
    g.alive = true;
    run(&g, 1u);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    clear_writes(&g);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
    run(&g, 60u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 1u);
    for (unsigned i = 0u; i < g.nw; ++i) {
        if (g.w[i].op == RCNODE_OP_SRV_ARM) {
            /* LINK_ARM_ALL, the one value the node's policy takes for
             * every role; 0xFFFF would be refused as ROLES. */
            CHECK_EQ(g.w[i].arm, 0x0001u);
        }
    }
    /* A frame 500ms old is no node to arm. */
    run(&g, SRV_STALE_MS);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_NO_NODE);
}

TEST_CASE(a_stop_drops_an_arm_owed)
{
    static rig_t g;
    rig_up(&g);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    /* Hold the answers: a KEEPALIVE in flight keeps the ARM owed. */
    bleu_act_t a;
    g.now += SRV_KA_MS;
    srv_node_panel(&g.c, true, false, 0u);
    CHECK(srv_node_step(&g.c, g.now, false, &a));
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
    g.stop_seq = 1u;
    srv_node_panel(&g.c, true, false, 1u);
    clear_writes(&g);
    act(&g, &a);
    run(&g, 100u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 0u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_STOP, 0u), 1u);
    /* An ARM asked while the STOP is owed is refused. */
    g.stop_seq = 2u;
    srv_node_panel(&g.c, true, false, 2u);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_STOPPED);
}

TEST_CASE(safe_is_owed_on_the_press)
{
    static rig_t g;
    rig_init(&g);
    CHECK(!srv_node_safe(&g.c));       /* no link yet */
    run(&g, 50u);
    clear_writes(&g);
    CHECK(srv_node_safe(&g.c));
    run(&g, 1u);
    CHECK(g.nw >= 1u);
    CHECK_EQ(g.w[0].op, RCNODE_OP_SRV_SAFE);
    CHECK_EQ(g.c.safes, 1u);
}

TEST_CASE(a_live_node_lost_is_one_error)
{
    static rig_t g;
    rig_up(&g);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    run(&g, SRV_STALE_MS + 10u);
    CHECK_EQ(srv_node_errors(&g.c), 0u);   /* nothing live: no error */
    frame(&g, RCNODE_SRV_ARMED, RCNODE_SF_BEAT, 0u);
    CHECK(g.c.live);
    run(&g, SRV_STALE_MS - 1u);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
    run(&g, 2u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    run(&g, 1000u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    /* A port on, then the link ends. */
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0x0004u);
    bleu_evt_t d = ev(BLEU_EV_DISCONNECT, g.tok_conn);
    d.status = 0x208u;
    feed(&g, &d);
    run(&g, 1u);
    CHECK_EQ(srv_node_errors(&g.c), 2u);
    /* The rail on, then the node unbound. */
    run(&g, 3000u);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_RAIL, 0u);
    CHECK(srv_node_unbind(&g.c, g.now));
    CHECK_EQ(srv_node_errors(&g.c), 3u);
}

TEST_CASE(frame_live_names_each_live_output)
{
    rcnode_srv_t f;
    memset(&f, 0, sizeof f);
    CHECK(!srv_node_frame_live(&f));
    f.flags = RCNODE_SF_BEAT | RCNODE_SF_IOMCU;
    CHECK(!srv_node_frame_live(&f));
    f.arm = RCNODE_SRV_ARM_WAIT;
    CHECK(srv_node_frame_live(&f));
    f.arm = RCNODE_SRV_SAFE;
    f.flags = RCNODE_SF_RAIL;
    CHECK(srv_node_frame_live(&f));
    f.flags = RCNODE_SF_RAIL_BUSY;
    CHECK(srv_node_frame_live(&f));
    f.flags = 0u;
    f.port_on = 0x0100u;
    CHECK(srv_node_frame_live(&f));
}

TEST_CASE(info_of_another_role_or_board_takes_no_frame_and_no_write)
{
    static rig_t g;
    rig_init(&g);
    g.board = RCNODE_BOARD_C6_ZERO;
    run(&g, 50u);
    CHECK_EQ(srv_node_link(&g.c, g.now), SRV_LINK_BOARD);
    clear_writes(&g);
    frame(&g, RCNODE_SRV_SAFE, 0u, 0u);
    run(&g, 200u);
    CHECK_EQ(g.nw, 0u);
    CHECK(!g.c.have_frame);
    CHECK(g.c.unread >= 1u);

    rig_init(&g);
    g.role = RCNODE_ROLE_ANGLE;
    run(&g, 50u);
    CHECK_EQ(srv_node_link(&g.c, g.now), SRV_LINK_WRONG);
    rig_init(&g);
    g.proto = (uint8_t)(RCNODE_PROTO + 1u);
    run(&g, 50u);
    CHECK_EQ(srv_node_link(&g.c, g.now), SRV_LINK_WRONG);
}

TEST_CASE(frames_and_status_make_the_view)
{
    static rig_t g;
    rig_up(&g);
    frame(&g, RCNODE_SRV_ARMED, RCNODE_SF_BEAT | RCNODE_SF_RAIL, 0x0003u);
    status(&g, 0u, RCNODE_ST_SENSOR);
    run(&g, 1u);
    srv_view_t v;
    srv_node_view(&g.c, g.now, &v);
    CHECK_EQ(v.link, SRV_LINK_UP);
    CHECK(v.fresh);
    CHECK(v.live);
    CHECK_EQ(v.f.arm, RCNODE_SRV_ARMED);
    CHECK_EQ(v.f.port_on, 0x0003u);
    CHECK_EQ(v.f.rail_mv, 6000u);
    CHECK(v.fw_known);
    CHECK_EQ(v.fw[1], 24u);
    CHECK(v.ka_flowing);
    run(&g, SRV_STALE_MS);
    srv_node_view(&g.c, g.now, &v);
    CHECK_EQ(v.link, SRV_LINK_QUIET);
    CHECK(!v.fresh);
    CHECK_EQ(v.f.arm, 0u);
    /* A packet of another type counts as bad. */
    bleu_evt_t e = ev(BLEU_EV_NOTIFY, 0u);
    e.h1 = AR_STREAM_VAL;
    rcnode_ang_t a;
    memset(&a, 0, sizeof a);
    a.n = 1u;
    e.len = (uint8_t)rcnode_enc_ang(&a, e.data, sizeof e.data);
    feed(&g, &e);
    CHECK_EQ(g.c.bad, 1u);
    /* A lost frame counts by its seq. */
    frame(&g, RCNODE_SRV_SAFE, 0u, 0u);
    ++g.seq;
    frame(&g, RCNODE_SRV_SAFE, 0u, 0u);
    CHECK_EQ(g.c.lost, 1u);
}

TEST_CASE(lang_goes_once_a_link_and_on_a_change)
{
    static rig_t g;
    rig_up(&g);
    run(&g, 200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_LANG, 0u), 1u);
    g.lang = RCNODE_LANG_DE;
    config(&g, true, AR_ADDR);
    run(&g, 200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_LANG, 0u), 2u);
    rig_init(&g);
    g.refuse_lang = true;
    run(&g, 500u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_LANG, 0u), 0u);
    CHECK(g.c.lang_none);
    CHECK(writes_of(&g, RCNODE_OP_SRV_KA, 0u) >= 8u);
}

TEST_CASE(a_scan_lists_servo_nodes_and_is_refused_while_armed)
{
    static rig_t g;
    rig_init(&g);
    CHECK_EQ(srv_node_scan(&g.c, true, g.now), SRV_SCAN_ARMED);
    CHECK_EQ(srv_node_unbind(&g.c, g.now), true);
    run(&g, 10u);
    CHECK_EQ(srv_node_scan(&g.c, false, g.now), SRV_SCAN_STARTED);
    step(&g);
    adv(&g, 0x10u, -50, RCNODE_ROLE_SERVO);
    adv(&g, 0x11u, -40, RCNODE_ROLE_ANGLE);
    srv_view_t v;
    srv_node_view(&g.c, g.now, &v);
    CHECK_EQ(v.found_n, 1u);
    CHECK_EQ(v.hidden, 1u);
    CHECK(srv_node_bind(&g.c, 0u, g.now) || v.link == SRV_LINK_SCANNING);
}

TEST_CASE(no_write_while_off_or_unbound)
{
    static rig_t g;
    rig_up(&g);
    config(&g, false, AR_ADDR);
    clear_writes(&g);
    ++g.stop_seq;
    run(&g, 500u);
    CHECK_EQ(g.nw, 0u);
    CHECK_EQ(srv_node_link(&g.c, g.now), SRV_LINK_OFF);
}

/* Writes that complete @p delay ms after they go: ARM and LANG still go
 * within the node's 300ms, and no two KEEPALIVEs reach the node more than
 * 300ms apart. */
static void slow_link(uint32_t delay)
{
    static rig_t g;
    rig_up(&g);
    run(&g, 200u);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    g.wr_delay = delay;
    run(&g, 300u);
    clear_writes(&g);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
    g.lang = 1u;
    config(&g, true, AR_ADDR);
    const uint32_t t0 = g.now;
    for (unsigned k = 0u; k < 20u; ++k) {
        run(&g, 100u);
        frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    }
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 1u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_LANG, 0u), 1u);
    uint32_t last_ka = t0;
    uint32_t arm_at = 0u;
    uint32_t lang_at = 0u;
    for (unsigned i = 0u; i < g.nw; ++i) {
        if (g.w[i].op == RCNODE_OP_SRV_KA) {
            CHECK((uint32_t)(g.w_ms[i] - last_ka) < 300u);
            last_ka = g.w_ms[i];
        } else if (g.w[i].op == RCNODE_OP_SRV_ARM) {
            arm_at = g.w_ms[i];
        } else if (g.w[i].op == RCNODE_OP_LANG) {
            lang_at = g.w_ms[i];
        }
    }
    CHECK(arm_at != 0u && (uint32_t)(arm_at - t0) < 300u);
    CHECK(lang_at != 0u && (uint32_t)(lang_at - t0) < 300u + delay);
    CHECK((uint32_t)(g.now - last_ka) < 300u);
}

TEST_CASE(arm_and_lang_go_on_a_link_that_answers_in_60ms)
{
    slow_link(60u);
}

TEST_CASE(arm_and_lang_go_on_a_link_that_answers_in_100ms)
{
    slow_link(100u);
}

TEST_CASE(a_stop_flag_change_goes_before_an_arm_or_lang_owed)
{
    static rig_t g;
    rig_up(&g);
    run(&g, 200u);
    g.wr_delay = 60u;
    run(&g, 200u);
    g.lang = 1u;
    config(&g, true, AR_ADDR);
    g.stopped = true;
    clear_writes(&g);
    run(&g, 200u);
    /* The write in flight at the change completes first; the next is the
     * KEEPALIVE with STOP, before the LANG owed. */
    CHECK(g.nw >= 3u);
    CHECK_EQ(g.w[1].op, RCNODE_OP_SRV_KA);
    CHECK_EQ(g.w[1].ka, RCNODE_KA_STOP);
    CHECK(g.w[0].op != RCNODE_OP_LANG);
}

int main(void)
{
    RUN(null_arguments_do_nothing);
    RUN(a_keepalive_goes_every_50ms_while_the_panel_is_alive);
    RUN(a_panel_that_is_not_alive_sends_no_keepalive);
    RUN(a_stopped_panel_sends_keepalives_with_stop);
    RUN(a_new_stop_writes_stop_first);
    RUN(a_stop_waits_only_for_the_write_in_flight);
    RUN(a_stop_that_fails_is_owed_again);
    RUN(arm_needs_a_current_frame_a_live_panel_and_no_stop);
    RUN(arm_and_lang_go_on_a_link_that_answers_in_60ms);
    RUN(arm_and_lang_go_on_a_link_that_answers_in_100ms);
    RUN(a_stop_flag_change_goes_before_an_arm_or_lang_owed);
    RUN(a_stop_drops_an_arm_owed);
    RUN(safe_is_owed_on_the_press);
    RUN(a_live_node_lost_is_one_error);
    RUN(frame_live_names_each_live_output);
    RUN(info_of_another_role_or_board_takes_no_frame_and_no_write);
    RUN(frames_and_status_make_the_view);
    RUN(lang_goes_once_a_link_and_on_a_change);
    RUN(a_scan_lists_servo_nodes_and_is_refused_while_armed);
    RUN(no_write_while_off_or_unbound);
    return test_summary("srv_node");
}
