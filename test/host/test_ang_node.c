/**
 * @file
 * @brief The angle node's controller on the panel (ang_node.h): the angle
 *         role's handler on the rcnode central, over a scripted host stack and
 *         node.
 *
 * The failures this is about: a frame taken from a node of another role,
 * protocol or board (an accelerometer that is not the 1.85 board's would
 * read as a rudder angle), a stale frame shown as current, a zero that
 * outlives its node, a ZERO write lost or sent twice, CONTROL writes
 * closer than 250ms, a scan while ARMED, the angle's wrap at ±180°, a
 * LENGTH not sent, sent twice or sent again to a node that refused it,
 * and a node's unbind that leaves it bound.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "ang_node.h"
#include "../../shared/ui/wireless/ang_node_test.h"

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
#define AR_WRITES 32u

/* The rig: the controller, the clock and what the node names and took. */
typedef struct {
    ang_node_t   c;
    uint32_t     now;
    bool         armed;
    uint8_t      proto, role, board;
    uint16_t     tok_conn;
    unsigned     fail_writes;
    uint16_t     fail_st;       /* the status of those, 0 the default */
    unsigned     zero_tries;    /* ZERO writes the node got, taken or not */
    bool         drop_on_zero;  /* the link drops under the next ZERO */
    bool         refuse_len;    /* built before LENGTH: refused by its op */
    unsigned     len_tries;     /* LENGTH writes the node got */
    uint16_t     len_mm;        /* the panel's LENGTH config() gives */
    unsigned     cfgs;
    uint8_t      seq;
    unsigned     nw;
    rcnode_ctl_t w[AR_WRITES];
    uint32_t     w_ms[AR_WRITES];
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
    ang_node_event(&g->c, e, g->now);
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

/* A write of the controller, answered as the node would. */
static void write(rig_t *g, const bleu_act_t *a)
{
    bleu_evt_t e = ev(BLEU_EV_WRITE_DONE, a->token);
    if (a->len >= 1u && a->data[0] == RCNODE_OP_ZERO) {
        ++g->zero_tries;
    }
    if (a->len >= 1u && a->data[0] == RCNODE_OP_LENGTH) {
        ++g->len_tries;
    }
    if (a->len >= 1u && a->data[0] == RCNODE_OP_CONFIG) {
        ++g->cfgs;
        e.status = 0x113u;          /* built before CONFIG: refused */
    } else if (g->refuse_len && a->len >= 1u
               && a->data[0] == RCNODE_OP_LENGTH) {
        e.status = 0x113u;          /* built before LENGTH: refused */
    } else if (g->drop_on_zero && a->len >= 1u
               && a->data[0] == RCNODE_OP_ZERO) {
        g->drop_on_zero = false;
        bleu_evt_t d = ev(BLEU_EV_DISCONNECT, g->tok_conn);
        d.status = 0x208u;
        feed(g, &d);
        return;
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
    for (int i = 0; i < 64 && ang_node_step(&g->c, g->now, g->armed, &a);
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
    ang_cfg_t cfg;
    memset(&cfg, 0, sizeof cfg);
    cfg.en = en;
    strncpy(cfg.addr, addr, sizeof cfg.addr - 1u);
    cfg.bind_seq = g->c.bind_seq;
    cfg.len_mm = g->len_mm;
    ang_node_config(&g->c, &cfg, g->now);
}

/* ON, bound to AR_ADDR, Bluetooth synced; INFO names the angle role on
 * the 1.85 board. */
static void rig_init(rig_t *g)
{
    memset(g, 0, sizeof *g);
    g->now = 1000u;
    g->proto = RCNODE_PROTO;
    g->role = RCNODE_ROLE_ANGLE;
    g->board = RCNODE_BOARD_WS185;
    ang_node_init(&g->c);
    config(g, true, AR_ADDR);
    ang_node_radio(&g->c, IMU_RADIO_READY, g->now);
}

/* rig_init(), and the link up with INFO read. */
static void rig_up(rig_t *g)
{
    rig_init(g);
    run(g, 50u);
}

/* A frame from the node: the angles, the qualities and flags, the next
 * seq. */
static void frame(rig_t *g, int16_t x, int16_t y, uint16_t qx, uint16_t qy,
                  uint16_t flags)
{
    rcnode_ang_t p;
    memset(&p, 0, sizeof p);
    p.hdr.type = RCNODE_T_ANG;
    p.hdr.seq = g->seq++;
    p.hdr.t_node = g->now * 1000u;
    p.ang_x = x;
    p.ang_y = y;
    p.qx = qx;
    p.qy = qy;
    p.flags = (uint16_t)(flags | RCNODE_ANF_NO_YAW);
    p.n = 5u;
    p.temp = 31;
    bleu_evt_t e = ev(BLEU_EV_NOTIFY, 0u);
    e.h1 = AR_STREAM_VAL;
    e.len = (uint8_t)rcnode_enc_ang(&p, e.data, sizeof e.data);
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

static unsigned zero_writes(const rig_t *g)
{
    unsigned n = 0u;
    for (unsigned i = 0u; i < g->nw; ++i) {
        n += g->w[i].op == RCNODE_OP_ZERO ? 1u : 0u;
    }
    return n;
}

TEST_CASE(null_arguments_do_nothing)
{
    ang_view_t v;
    rcnode_ang_t f;
    uint32_t age = 0u;
    bleu_act_t a;
    ang_node_init(NULL);
    ang_node_config(NULL, NULL, 0u);
    ang_node_radio(NULL, IMU_RADIO_READY, 0u);
    ang_node_event(NULL, NULL, 0u);
    CHECK_EQ(ang_node_scan(NULL, false, 0u), ANG_SCAN_NOT_READY);
    CHECK(!ang_node_bind(NULL, 0u, 0u));
    CHECK(!ang_node_unbind(NULL, 0u));
    CHECK(!ang_node_step(NULL, 0u, false, &a));
    CHECK(!ang_node_zero(NULL, 0u));
    CHECK(!ang_node_unzero(NULL));
    CHECK_EQ(ang_node_name(NULL, "X", false), NCL_REQ_UNKNOWN);
    CHECK_EQ(ang_node_link(NULL, 0u), ANG_LINK_OFF);
    CHECK(!ang_node_frame(NULL, 0u, &f, &age));
    memset(&v, 0x5A, sizeof v);
    ang_node_view(NULL, 0u, &v);
    CHECK_EQ(v.link, ANG_LINK_OFF);
    CHECK(!v.fresh);
    ang_node_view(NULL, 0u, NULL);
    rig_t g;
    rig_init(&g);
    ang_node_config(&g.c, NULL, g.now);
    ang_node_event(&g.c, NULL, g.now);
    CHECK(!ang_node_step(&g.c, g.now, false, NULL));
    CHECK(!ang_node_frame(&g.c, g.now, NULL, &age));
    CHECK(!ang_node_frame(&g.c, g.now, &f, NULL));
}

TEST_CASE(the_node_comes_up_and_its_frames_count)
{
    rig_t g;
    rig_init(&g);
    CHECK_EQ(ang_node_link(&g.c, g.now), ANG_LINK_CONNECTING);
    run(&g, 50u);
    CHECK(g.c.linked);
    CHECK(g.c.info_ok);
    CHECK_EQ(g.c.info_board, RCNODE_BOARD_WS185);
    CHECK_EQ(ang_node_link(&g.c, g.now), ANG_LINK_QUIET);
    frame(&g, 1234, -567, 9800u, 9990u, 0u);
    CHECK_EQ(ang_node_link(&g.c, g.now), ANG_LINK_UP);
    CHECK_EQ(g.c.frames, 1u);
    ang_view_t v;
    ang_node_view(&g.c, g.now, &v);
    CHECK(v.fresh);
    CHECK_EQ(v.ang_x, 1234);
    CHECK_EQ(v.ang_y, -567);
    CHECK_EQ(v.qx, 9800u);
    CHECK_EQ(v.qy, 9990u);
    CHECK_EQ(v.flags, RCNODE_ANF_NO_YAW);
    CHECK_EQ(v.info_board, RCNODE_BOARD_WS185);
    CHECK(!v.zeroed);
    /* Frames by their seq: one missing counts. */
    g.seq++;
    run(&g, 20u);
    frame(&g, 1240, -560, 9800u, 9990u, 0u);
    CHECK_EQ(g.c.lost, 1u);
    CHECK_EQ(g.c.frames, 2u);
    rcnode_ang_t f;
    uint32_t age = 99u;
    CHECK(ang_node_frame(&g.c, g.now, &f, &age));
    CHECK_EQ(f.ang_x, 1240);
    CHECK_EQ(f.n, 5u);
    CHECK_EQ(f.temp, 31);
    CHECK_EQ(age, 0u);
}

TEST_CASE(a_frame_older_than_300ms_is_stale)
{
    rig_t g;
    rig_up(&g);
    frame(&g, 100, 200, 10000u, 10000u, 0u);
    run(&g, ANG_STALE_MS - 1u);
    CHECK_EQ(ang_node_link(&g.c, g.now), ANG_LINK_UP);
    ang_view_t v;
    ang_node_view(&g.c, g.now, &v);
    CHECK(v.fresh);
    run(&g, 1u);
    CHECK_EQ(ang_node_link(&g.c, g.now), ANG_LINK_QUIET);
    ang_node_view(&g.c, g.now, &v);
    CHECK(!v.fresh);
    /* ZERO takes no stale frame. */
    CHECK(!ang_node_zero(&g.c, g.now));
    CHECK(!g.c.zeroed);
}

TEST_CASE(info_of_another_role_protocol_or_board_takes_no_frame)
{
    static const struct {
        uint8_t proto, role, board;
        ang_link_t link;
    } k[] = {
        { RCNODE_PROTO, RCNODE_ROLE_BALANCE, RCNODE_BOARD_WS185,
          ANG_LINK_WRONG },
        { 2u, RCNODE_ROLE_ANGLE, RCNODE_BOARD_WS185, ANG_LINK_WRONG },
        { RCNODE_PROTO, RCNODE_ROLE_ANGLE, RCNODE_BOARD_C6_ZERO,
          ANG_LINK_BOARD },
        { RCNODE_PROTO, RCNODE_ROLE_ANGLE, 0u, ANG_LINK_BOARD },
    };
    for (size_t i = 0u; i < sizeof k / sizeof k[0]; ++i) {
        rig_t g;
        rig_init(&g);
        g.proto = k[i].proto;
        g.role = k[i].role;
        g.board = k[i].board;
        run(&g, 50u);
        CHECK(g.c.linked);
        CHECK(!g.c.info_ok);
        frame(&g, 100, 200, 10000u, 10000u, 0u);
        CHECK_EQ(g.c.frames, 0u);
        CHECK_EQ(g.c.unread, 1u);
        CHECK_EQ(ang_node_link(&g.c, g.now), k[i].link);
        ang_view_t v;
        ang_node_view(&g.c, g.now, &v);
        CHECK_EQ(v.info_board, k[i].board);
        CHECK_EQ(v.info_role, k[i].role);
        CHECK(!v.fresh);
        CHECK(!ang_node_zero(&g.c, g.now));
    }
}

TEST_CASE(a_node_in_use_on_the_discontinued_c6147_stays_an_angle_node)
{
    rig_t g;
    rig_init(&g);
    g.board = RCNODE_BOARD_C6147;
    run(&g, 50u);
    CHECK(g.c.linked);
    CHECK(g.c.info_ok);
    frame(&g, 2500, 100, 9900u, 9900u, 0u);
    CHECK_EQ(ang_node_link(&g.c, g.now), ANG_LINK_UP);
    CHECK_EQ(g.c.frames, 1u);
    ang_view_t v;
    ang_node_view(&g.c, g.now, &v);
    CHECK(v.fresh);
    CHECK_EQ(v.info_board, RCNODE_BOARD_C6147);
    CHECK_EQ(v.ang_x, 2500);
}

TEST_CASE(the_ws169_board_carries_the_angle_role)
{
    rig_t g;
    rig_init(&g);
    g.board = RCNODE_BOARD_WS169;
    run(&g, 50u);
    CHECK(g.c.linked);
    CHECK(g.c.info_ok);
    frame(&g, 2500, 100, 9900u, 9900u, 0u);
    CHECK_EQ(ang_node_link(&g.c, g.now), ANG_LINK_UP);
    CHECK_EQ(g.c.frames, 1u);
    ang_view_t v;
    ang_node_view(&g.c, g.now, &v);
    CHECK(v.fresh);
    CHECK_EQ(v.info_board, RCNODE_BOARD_WS169);
    CHECK_EQ(v.ang_x, 2500);
}

TEST_CASE(zero_takes_the_angles_now_and_writes_zero_once)
{
    rig_t g;
    rig_up(&g);
    run(&g, ANG_CTL_MS);                /* the CONFIG ask's pause */
    frame(&g, 1500, -300, 9900u, 9900u, 0u);
    CHECK(ang_node_zero(&g.c, g.now));
    run(&g, 5u);
    CHECK_EQ(zero_writes(&g), 1u);
    CHECK_EQ(g.w[0].op, RCNODE_OP_ZERO);
    frame(&g, 1600, -300, 9900u, 9900u, 0u);
    ang_view_t v;
    ang_node_view(&g.c, g.now, &v);
    CHECK(v.zeroed);
    CHECK_EQ(v.ang_x, 100);
    CHECK_EQ(v.ang_y, 0);
    /* The node's own frame stays as measured. */
    rcnode_ang_t f;
    uint32_t age = 0u;
    CHECK(ang_node_frame(&g.c, g.now, &f, &age));
    CHECK_EQ(f.ang_x, 1600);
    run(&g, 1000u);
    CHECK_EQ(zero_writes(&g), 1u);      /* once */
    /* CLEAR ZERO forgets it and writes nothing. */
    frame(&g, 1600, -300, 9900u, 9900u, 0u);
    CHECK(ang_node_unzero(&g.c));
    CHECK(!ang_node_unzero(&g.c));
    run(&g, 300u);
    CHECK_EQ(g.nw, 1u);
    frame(&g, 1600, -300, 9900u, 9900u, 0u);
    ang_node_view(&g.c, g.now, &v);
    CHECK(!v.zeroed);
    CHECK_EQ(v.ang_x, 1600);
}

TEST_CASE(zero_is_refused_while_the_node_warms_up_and_an_owed_one_waits)
{
    rig_t g;
    rig_up(&g);
    run(&g, ANG_CTL_MS);                /* the CONFIG ask's pause */
    frame(&g, 1500, -300, 9900u, 9900u, RCNODE_ANF_WARMING);
    CHECK(!ang_node_zero(&g.c, g.now));
    CHECK(!g.c.zeroed);
    ang_view_t v;
    ang_node_view(&g.c, g.now, &v);
    CHECK(v.fresh);
    CHECK((v.flags & RCNODE_ANF_WARMING) != 0u);
    run(&g, 1000u);
    CHECK_EQ(zero_writes(&g), 0u);
    /* Warmed up: ZERO is taken.  Then the node warms up again before the
     * write went: the write waits for a frame without the flag. */
    frame(&g, 1500, -300, 9900u, 9900u, 0u);
    CHECK(ang_node_zero(&g.c, g.now));
    frame(&g, 1500, -300, 9900u, 9900u, RCNODE_ANF_WARMING);
    run(&g, 1000u);
    CHECK_EQ(zero_writes(&g), 0u);
    CHECK(g.c.zeroed);                  /* the panel's zero stands */
    frame(&g, 1500, -300, 9900u, 9900u, 0u);
    run(&g, 5u);
    CHECK_EQ(zero_writes(&g), 1u);
}

TEST_CASE(a_zero_write_that_timed_out_goes_again_three_times_at_most)
{
    rig_t g;
    rig_up(&g);
    run(&g, ANG_CTL_MS);                /* the CONFIG ask's pause */
    frame(&g, 0, 0, 10000u, 10000u, 0u);
    g.fail_writes = 1u;
    g.fail_st = BLEU_STATUS_TIMEOUT;
    CHECK(ang_node_zero(&g.c, g.now));
    const uint32_t t0 = g.now;
    run(&g, 5u);
    CHECK_EQ(g.c.wr_failed, 1u);
    CHECK_EQ(zero_writes(&g), 0u);
    run(&g, ANG_CTL_MS - 10u);
    CHECK_EQ(zero_writes(&g), 0u);      /* 250ms between writes */
    run(&g, 20u);
    CHECK_EQ(zero_writes(&g), 1u);
    CHECK(g.w_ms[0] - t0 >= ANG_CTL_MS);
    /* Every try timing out: ANG_ZERO_TRIES writes, then none. */
    frame(&g, 0, 0, 10000u, 10000u, 0u);
    g.fail_writes = 100u;
    g.zero_tries = 0u;
    CHECK(ang_node_zero(&g.c, g.now));
    run(&g, 5000u);
    CHECK_EQ(g.zero_tries, ANG_ZERO_TRIES);
    CHECK(g.c.zeroed);
}

/* A node built before ZERO refuses it by its operation, ATT error 0x13
 * (0x113 from the host stack), or by its length, 0x0D: the refusal is
 * final.  The panel's zero stays, the refusal is counted for the band,
 * no write goes again on this link or the next, and the node's own
 * settings' writes go on. */
TEST_CASE(a_node_that_refuses_zero_gets_it_once_and_keeps_the_panel_zero)
{
    static const uint16_t k_st[] = { 0x113u, 0x10Du };
    for (size_t i = 0; i < sizeof k_st / sizeof k_st[0]; ++i) {
        rig_t g;
        rig_up(&g);
        run(&g, ANG_CTL_MS);
        frame(&g, 1500, 0, 10000u, 10000u, 0u);
        g.fail_writes = 100u;
        g.fail_st = k_st[i];
        CHECK(ang_node_zero(&g.c, g.now));
        const unsigned cfgs = g.cfgs;
        run(&g, 5000u);
        CHECK_EQ(g.zero_tries, 1u);
        CHECK_EQ(g.c.zero_refused, 1u);
        CHECK(g.c.zeroed);
        CHECK(!g.c.zero_due);
        frame(&g, 1600, 0, 10000u, 10000u, 0u);
        ang_view_t v;
        ang_node_view(&g.c, g.now, &v);
        CHECK_EQ(v.ang_x, 100);
        CHECK_EQ(v.zero_refused, 1u);
        CHECK(v.zero_none);
        /* A ZERO tapped again: the panel's zero moves, no write. */
        CHECK(ang_node_zero(&g.c, g.now));
        run(&g, 1000u);
        CHECK_EQ(g.zero_tries, 1u);
        CHECK_EQ(g.c.zero_refused, 2u);
        (void)cfgs;
        /* The next link asks again: the node may have new firmware. */
        bleu_evt_t d = ev(BLEU_EV_DISCONNECT, g.tok_conn);
        d.status = 0x208u;
        feed(&g, &d);
        run(&g, 5000u);
        CHECK(g.c.linked);
        CHECK_EQ(g.zero_tries, 1u);     /* nothing owed from the old link */
        frame(&g, 1600, 0, 10000u, 10000u, 0u);
        CHECK(ang_node_zero(&g.c, g.now));
        run(&g, ANG_CTL_MS + 10u);
        CHECK_EQ(g.zero_tries, 2u);
    }
}

TEST_CASE(clear_zero_drops_a_zero_write_still_owed)
{
    rig_t g;
    rig_up(&g);
    run(&g, ANG_CTL_MS);
    frame(&g, 2500, 0, 10000u, 10000u, 0u);
    g.drop_on_zero = true;
    CHECK(ang_node_zero(&g.c, g.now));
    run(&g, 5u);
    CHECK(!g.c.linked);
    CHECK(g.c.zero_due);
    CHECK(ang_node_unzero(&g.c));
    CHECK(!g.c.zero_due);
    run(&g, 5000u);
    CHECK(g.c.linked);
    CHECK_EQ(g.zero_tries, 1u);         /* the one the drop cut */
    CHECK_EQ(zero_writes(&g), 0u);
}

TEST_CASE(a_zero_waits_for_the_link_and_goes_with_a_bind)
{
    rig_t g;
    rig_up(&g);
    frame(&g, 4000, 0, 10000u, 10000u, 0u);
    CHECK(ang_node_zero(&g.c, g.now));
    /* The link drops before the write: it goes on the next link. */
    bleu_evt_t e = ev(BLEU_EV_DISCONNECT, g.tok_conn);
    e.status = 0x208u;
    feed(&g, &e);
    CHECK(!g.c.linked);
    CHECK(g.c.zeroed);                  /* the same node */
    run(&g, 5000u);
    CHECK(g.c.linked);
    CHECK_EQ(zero_writes(&g), 0u);      /* no frame of this link yet */
    frame(&g, 4000, 0, 10000u, 10000u, 0u);
    run(&g, 5u);
    CHECK_EQ(zero_writes(&g), 1u);
    /* OFF forgets it, as an unbind and a new address do. */
    config(&g, false, AR_ADDR);
    CHECK(!g.c.zeroed);
    CHECK(!g.c.have_frame);
    config(&g, true, AR_ADDR);
    run(&g, 5000u);
    frame(&g, 4000, 0, 10000u, 10000u, 0u);
    CHECK(ang_node_zero(&g.c, g.now));
    config(&g, true, "A0:B1:C2:7F:3A:11 R");
    CHECK(!g.c.zeroed);
    CHECK(!g.c.zero_due);
    run(&g, 5000u);
    frame(&g, 4000, 0, 10000u, 10000u, 0u);
    CHECK(ang_node_zero(&g.c, g.now));
    CHECK(ang_node_unbind(&g.c, g.now));
    CHECK(!g.c.zeroed);
    CHECK(!g.c.have_frame);
    CHECK_STR_EQ(g.c.cfg.addr, "");
    CHECK(!ang_node_unbind(&g.c, g.now));
}

TEST_CASE(a_zero_in_flight_when_the_link_drops_goes_on_the_next_link)
{
    rig_t g;
    rig_up(&g);
    run(&g, ANG_CTL_MS);                /* the CONFIG ask's pause */
    frame(&g, 2500, 0, 10000u, 10000u, 0u);
    g.drop_on_zero = true;
    CHECK(ang_node_zero(&g.c, g.now));
    run(&g, 5u);
    CHECK(!g.drop_on_zero);             /* the write went and was cut */
    CHECK(!g.c.linked);
    CHECK_EQ(zero_writes(&g), 0u);
    CHECK(g.c.zeroed);
    run(&g, 5000u);
    CHECK(g.c.linked);
    /* The frame kept from the link before releases nothing: the first
     * frame of this link does. */
    CHECK_EQ(zero_writes(&g), 0u);
    frame(&g, 2500, 0, 10000u, 10000u, 0u);
    run(&g, 5u);
    CHECK_EQ(zero_writes(&g), 1u);
}

static unsigned len_writes(const rig_t *g, uint16_t *out, unsigned max);

/* The node restarts while a ZERO is owed: the panel's last frame (warm)
 * stays, the new link's frames say WARMING.  The ZERO waits for the
 * first frame of the new link without the flag; LENGTH goes meanwhile. */
TEST_CASE(an_owed_zero_waits_for_a_warm_frame_of_the_new_link)
{
    rig_t g;
    uint16_t v[8] = { 0u };
    rig_up(&g);
    run(&g, ANG_CTL_MS);
    frame(&g, 2500, 0, 10000u, 10000u, 0u);
    g.drop_on_zero = true;
    CHECK(ang_node_zero(&g.c, g.now));
    run(&g, 5u);
    CHECK(!g.c.linked);
    run(&g, 5000u);                     /* back: INFO taken, no frame */
    CHECK(g.c.linked);
    CHECK(g.c.zero_due);
    CHECK_EQ(zero_writes(&g), 0u);
    frame(&g, 2600, 0, 10000u, 10000u, RCNODE_ANF_WARMING);
    g.len_mm = 80u;
    config(&g, true, AR_ADDR);
    run(&g, 2000u);
    CHECK_EQ(zero_writes(&g), 0u);
    CHECK_EQ(len_writes(&g, v, 8u), 1u);
    frame(&g, 2600, 0, 10000u, 10000u, 0u);
    run(&g, 5u);
    CHECK_EQ(zero_writes(&g), 1u);
}

/* The node took the write and refused it after its acknowledgement: its
 * frames newly carry ZERO_REFUSED, the ZERO is owed again and waits for
 * the warm-up; a flag that stays owes nothing more. */
TEST_CASE(a_zero_the_node_refused_after_its_ack_is_owed_again)
{
    rig_t g;
    rig_up(&g);
    run(&g, ANG_CTL_MS);
    frame(&g, 1500, 0, 10000u, 10000u, 0u);
    CHECK(ang_node_zero(&g.c, g.now));
    run(&g, 5u);
    CHECK_EQ(zero_writes(&g), 1u);
    CHECK(!g.c.zero_due);
    const uint16_t refused = RCNODE_ANF_ZERO_REFUSED | RCNODE_ANF_WARMING;
    frame(&g, 1500, 0, 10000u, 10000u, refused);
    CHECK(g.c.zero_due);
    run(&g, 1000u);
    frame(&g, 1500, 0, 10000u, 10000u, refused);
    run(&g, 1000u);
    CHECK_EQ(zero_writes(&g), 1u);      /* held by the warm-up */
    frame(&g, 1500, 0, 10000u, 10000u, RCNODE_ANF_ZERO_REFUSED);
    run(&g, 5u);
    CHECK_EQ(zero_writes(&g), 2u);
    /* The flag stays until the node's next frame: no third write. */
    frame(&g, 1500, 0, 10000u, 10000u, RCNODE_ANF_ZERO_REFUSED);
    run(&g, 1000u);
    CHECK_EQ(zero_writes(&g), 2u);
    frame(&g, 1500, 0, 10000u, 10000u, 0u);
    run(&g, 1000u);
    CHECK_EQ(zero_writes(&g), 2u);
    /* Without a panel zero a refusal owes nothing. */
    CHECK(ang_node_unzero(&g.c));
    frame(&g, 1500, 0, 10000u, 10000u, RCNODE_ANF_ZERO_REFUSED);
    run(&g, 1000u);
    CHECK_EQ(zero_writes(&g), 2u);
}

TEST_CASE(the_angle_from_the_zero_wraps_at_180)
{
    CHECK_EQ(ang_node_from_zero(17000, -17000), -2000);
    CHECK_EQ(ang_node_from_zero(-17000, 17000), 2000);
    CHECK_EQ(ang_node_from_zero(0, -18000), -18000);
    CHECK_EQ(ang_node_from_zero(17999, 0), 17999);
    CHECK_EQ(ang_node_from_zero(-18000, 0), -18000);
    CHECK_EQ(ang_node_from_zero(100, 100), 0);
    rig_t g;
    rig_up(&g);
    frame(&g, 17900, 0, 10000u, 10000u, 0u);
    CHECK(ang_node_zero(&g.c, g.now));
    frame(&g, -17900, 0, 10000u, 10000u, 0u);
    ang_view_t v;
    ang_node_view(&g.c, g.now, &v);
    CHECK_EQ(v.ang_x, 200);
}

TEST_CASE(status_carries_the_cell_and_flags_reach_the_view)
{
    rig_t g;
    rig_up(&g);
    status(&g, 3870u, RCNODE_ST_BAT_LOW);
    frame(&g, 0, 0, 4000u, 9000u,
          RCNODE_ANF_UNCAL | RCNODE_ANF_STEEP_X | RCNODE_ANF_ZEROED);
    CHECK_EQ(g.c.frames, 1u);           /* the STATUS is no frame */
    ang_view_t v;
    ang_node_view(&g.c, g.now, &v);
    CHECK(v.bat_known);
    CHECK_EQ(v.bat_mv, 3870u);
    CHECK_EQ(v.bat_flags, RCNODE_ST_BAT_LOW);
    CHECK_EQ(v.flags & RCNODE_ANF_UNCAL, RCNODE_ANF_UNCAL);
    CHECK_EQ(v.flags & RCNODE_ANF_STEEP_X, RCNODE_ANF_STEEP_X);
    CHECK_EQ(g.c.fw[1], 24u);
    CHECK(v.fw[0] == 0u && v.fw[1] == 24u && v.fw[2] == 3u);
    /* A packet that is no frame counts as bad. */
    bleu_evt_t e = ev(BLEU_EV_NOTIFY, 0u);
    e.h1 = AR_STREAM_VAL;
    e.len = 3u;
    feed(&g, &e);
    CHECK_EQ(g.c.bad, 1u);
    /* The node's own settings came never (CONFIG refused): its name is
     * rcnode_name()'s only with them. */
    CHECK(g.cfgs >= 1u);
    CHECK(!v.have_cfg);
    /* A dropped link: the battery is no longer the node's. */
    bleu_evt_t d = ev(BLEU_EV_DISCONNECT, g.tok_conn);
    d.status = 0x208u;
    feed(&g, &d);
    ang_node_view(&g.c, g.now, &v);
    CHECK(!v.bat_known);
    CHECK(v.fw[0] == 0u && v.fw[1] == 0u && v.fw[2] == 0u);
}

TEST_CASE(a_scan_lists_angle_nodes_and_is_refused_while_armed)
{
    rig_t g;
    rig_up(&g);
    CHECK_EQ(ang_node_scan(&g.c, true, g.now), ANG_SCAN_ARMED);
    CHECK_EQ(g.c.refused, 1u);
    CHECK_EQ(ang_node_scan(&g.c, false, g.now), ANG_SCAN_STARTED);
    step(&g);
    CHECK_EQ(ang_node_link(&g.c, g.now), ANG_LINK_SCANNING);
    adv(&g, 1u, -70, RCNODE_ROLE_POWER);
    adv(&g, 2u, -60, RCNODE_ROLE_ANGLE);
    adv(&g, 3u, -50, RCNODE_ROLE_BALANCE);
    adv(&g, 4u, -40, RCNODE_ROLE_ANGLE);
    CHECK_EQ(g.c.found_n, 2u);
    CHECK_STR_EQ(g.c.found[0].addr, "00:00:00:00:00:04 R");
    CHECK_EQ(g.c.hidden, 2u);
    /* A bind while the scan runs is refused; the switch to ARMED stops
     * it. */
    CHECK(!ang_node_bind(&g.c, 0u, g.now));
    bleu_act_t a;
    CHECK(ang_node_step(&g.c, g.now, true, &a));
    CHECK(g.c.scan_cut);
    step(&g);
    CHECK(ang_node_bind(&g.c, 1u, g.now));
    CHECK_STR_EQ(g.c.cfg.addr, "00:00:00:00:00:02 R");
    CHECK_EQ(g.c.cfg.bind_seq, g.c.bind_seq);
    ang_view_t v;
    ang_node_view(&g.c, g.now, &v);
    CHECK_STR_EQ(v.bound_addr, "00:00:00:00:00:02 R");
    CHECK_EQ(v.found_n, 2u);
}

TEST_CASE(writes_keep_250ms_apart_and_none_goes_before_info)
{
    rig_t g;
    rig_init(&g);
    frame(&g, 0, 0, 10000u, 10000u, 0u);   /* no link yet: no frame */
    CHECK(!ang_node_zero(&g.c, g.now));
    run(&g, 50u);
    frame(&g, 0, 0, 10000u, 10000u, 0u);
    CHECK(ang_node_zero(&g.c, g.now));
    CHECK_EQ(ang_node_name(&g.c, "RUDDER L", false), NCL_REQ_UNKNOWN);
    run(&g, 2000u);
    CHECK_EQ(zero_writes(&g), 1u);
    /* The CONFIG ask went ANG_CTL_MS from the ZERO at least. */
    CHECK(g.cfgs >= 1u);
    CHECK_EQ(g.c.writes, 1u);
    CHECK_EQ(ang_node_name(&g.c, "RUDDER L", true), NCL_REQ_ARMED);
}

TEST_CASE(off_ends_the_link_and_hides_the_frame)
{
    rig_t g;
    rig_up(&g);
    frame(&g, 10, 20, 10000u, 10000u, 0u);
    config(&g, false, AR_ADDR);
    CHECK_EQ(ang_node_link(&g.c, g.now), ANG_LINK_OFF);
    rcnode_ang_t f;
    uint32_t age = 0u;
    CHECK(!ang_node_frame(&g.c, g.now, &f, &age));
    ang_view_t v;
    ang_node_view(&g.c, g.now, &v);
    CHECK(!v.fresh);
    CHECK_STR_EQ(v.bound_addr, AR_ADDR);
    ang_node_radio(&g.c, IMU_RADIO_NO_SYNC, g.now);
    config(&g, true, AR_ADDR);
    CHECK_EQ(ang_node_link(&g.c, g.now), ANG_LINK_NO_BT);
}

/** @brief The LENGTH writes the node took, in their order.  @param g the
 *  rig @param out receives their values @param max room @return count */
static unsigned len_writes(const rig_t *g, uint16_t *out, unsigned max)
{
    unsigned n = 0u;
    for (unsigned i = 0u; i < g->nw; ++i) {
        if (g->w[i].op == RCNODE_OP_LENGTH && n < max) {
            out[n++] = g->w[i].len_mm;
        }
    }
    return n;
}

/* The link drops and comes back. */
static void relink(rig_t *g)
{
    bleu_evt_t d = ev(BLEU_EV_DISCONNECT, g->tok_conn);
    d.status = 0x208u;
    feed(g, &d);
    run(g, 3000u);
}

TEST_CASE(the_panels_length_goes_once_a_link_and_again_on_a_change)
{
    rig_t g;
    uint16_t v[8] = { 0u };
    rig_init(&g);
    g.len_mm = 60u;
    config(&g, true, AR_ADDR);
    run(&g, 2000u);
    CHECK_EQ(len_writes(&g, v, 8u), 1u);
    CHECK_EQ(v[0], 60u);
    run(&g, 2000u);
    CHECK_EQ(len_writes(&g, v, 8u), 1u);   /* once */
    g.len_mm = 120u;
    config(&g, true, AR_ADDR);
    run(&g, 1000u);
    CHECK_EQ(len_writes(&g, v, 8u), 2u);
    CHECK_EQ(v[1], 120u);
    /* Cleared on the panel: 0 once, the node's own LENGTH back. */
    g.len_mm = 0u;
    config(&g, true, AR_ADDR);
    run(&g, 1000u);
    CHECK_EQ(len_writes(&g, v, 8u), 3u);
    CHECK_EQ(v[2], 0u);
    run(&g, 1000u);
    CHECK_EQ(len_writes(&g, v, 8u), 3u);
    /* A new link: none while the panel has none, its LENGTH once set. */
    relink(&g);
    CHECK_EQ(len_writes(&g, v, 8u), 3u);
    g.len_mm = 75u;
    config(&g, true, AR_ADDR);
    run(&g, 1000u);
    CHECK_EQ(len_writes(&g, v, 8u), 4u);
    CHECK_EQ(v[3], 75u);
    relink(&g);
    CHECK_EQ(len_writes(&g, v, 8u), 5u);
    CHECK_EQ(v[4], 75u);
    /* A value outside the rule is not sent; the ZERO still goes first. */
    rig_up(&g);
    run(&g, ANG_CTL_MS);
    g.len_mm = 9u;
    config(&g, true, AR_ADDR);
    run(&g, 1000u);
    CHECK_EQ(len_writes(&g, v, 8u), 0u);
    g.len_mm = 40u;
    config(&g, true, AR_ADDR);
    frame(&g, 0, 0, 10000u, 10000u, 0u);
    CHECK(ang_node_zero(&g.c, g.now));
    run(&g, 1000u);
    CHECK_EQ(g.w[0].op, RCNODE_OP_ZERO);
    CHECK_EQ(len_writes(&g, v, 8u), 1u);
    CHECK(g.w_ms[1] - g.w_ms[0] >= ANG_CTL_MS);
}

TEST_CASE(a_zero_held_by_the_warm_up_lets_length_go)
{
    rig_t g;
    uint16_t v[8] = { 0u };
    rig_up(&g);
    run(&g, ANG_CTL_MS);                /* the CONFIG ask's pause */
    frame(&g, 1500, -300, 9900u, 9900u, 0u);
    CHECK(ang_node_zero(&g.c, g.now));
    frame(&g, 1500, -300, 9900u, 9900u, RCNODE_ANF_WARMING);
    g.len_mm = 60u;
    config(&g, true, AR_ADDR);
    run(&g, 1000u);
    CHECK_EQ(zero_writes(&g), 0u);      /* owed, held back */
    CHECK(g.c.zero_due);
    CHECK_EQ(len_writes(&g, v, 8u), 1u);
    CHECK_EQ(v[0], 60u);
    g.len_mm = 120u;
    config(&g, true, AR_ADDR);
    run(&g, 1000u);
    CHECK_EQ(len_writes(&g, v, 8u), 2u);
    /* Warmed up: the ZERO goes, once. */
    frame(&g, 1500, -300, 9900u, 9900u, 0u);
    run(&g, 1000u);
    CHECK_EQ(zero_writes(&g), 1u);
    CHECK(!g.c.zero_due);
    run(&g, 1000u);
    CHECK_EQ(zero_writes(&g), 1u);
}

TEST_CASE(a_node_built_before_length_refuses_it_once_a_link)
{
    rig_t g;
    rig_init(&g);
    g.refuse_len = true;
    g.len_mm = 60u;
    config(&g, true, AR_ADDR);
    run(&g, 3000u);
    CHECK_EQ(g.len_tries, 1u);
    CHECK_EQ(g.c.len_refused, 1u);
    g.len_mm = 61u;
    config(&g, true, AR_ADDR);
    run(&g, 3000u);
    CHECK_EQ(g.len_tries, 1u);   /* nothing more on this link */
    frame(&g, 0, 0, 10000u, 10000u, 0u);
    CHECK(ang_node_zero(&g.c, g.now));
    run(&g, 1000u);
    CHECK_EQ(zero_writes(&g), 1u);
    relink(&g);                  /* the next link tries once more */
    CHECK_EQ(g.len_tries, 2u);
}

TEST_CASE(a_config_with_length_is_the_nodes_settings_too)
{
    rig_t g;
    rig_up(&g);
    rcnode_config_t c;
    memset(&c, 0, sizeof c);
    c.hdr.type = RCNODE_T_CONFIG;
    c.flags = (uint8_t)(6u << RCNODE_CF_KIND_SHIFT);
    c.shunt_age_s = RCNODE_AGE_NONE;
    strcpy(c.name, "RUDDER");
    c.has_len = true;
    c.len_mm = 80u;
    bleu_evt_t e = ev(BLEU_EV_NOTIFY, 0u);
    e.h1 = AR_STREAM_VAL;
    e.len = (uint8_t)rcnode_enc_config(&c, e.data, sizeof e.data);
    CHECK_EQ(e.len, RCNODE_CONFIG_LEN2);
    const uint32_t bad = g.c.bad;
    feed(&g, &e);
    CHECK(g.c.nc.cfg.has_len);
    CHECK_EQ(g.c.nc.cfg.len_mm, 80u);
    CHECK_STR_EQ(g.c.nc.cfg.name, "RUDDER");
    CHECK_EQ(g.c.bad, bad);
}

TEST_CASE(the_nodes_unbind_flag_forgets_the_node)
{
    rig_t g;
    rig_up(&g);
    frame(&g, 100, 0, 10000u, 10000u, 0u);
    CHECK(ang_node_zero(&g.c, g.now));
    const uint32_t seq = g.c.bind_seq;
    status(&g, 3900u, RCNODE_ST_SUBSCRIBED);
    run(&g, 10u);
    CHECK_STR_EQ(g.c.cfg.addr, AR_ADDR);
    status(&g, 3900u, RCNODE_ST_SUBSCRIBED | RCNODE_ST_UNBIND);
    run(&g, 10u);
    CHECK_EQ(g.c.node_unbinds, 1u);
    CHECK_STR_EQ(g.c.cfg.addr, "");
    CHECK(g.c.bind_seq != seq);
    CHECK(!g.c.zeroed);
    CHECK_EQ(ang_node_link(&g.c, g.now), ANG_LINK_NONE);
    ang_view_t v;
    ang_node_view(&g.c, g.now, &v);
    CHECK_STR_EQ(v.bound_addr, "");
    run(&g, 5000u);
    CHECK_EQ(ang_node_link(&g.c, g.now), ANG_LINK_NONE);  /* not again */
    /* Before INFO the flag is not taken: frames and STATUS wait for it. */
    rig_init(&g);
    status(&g, 3900u, RCNODE_ST_UNBIND);
    run(&g, 1u);
    CHECK_EQ(g.c.node_unbinds, 0u);
}

int main(void)
{
    RUN(null_arguments_do_nothing);
    RUN(the_node_comes_up_and_its_frames_count);
    RUN(a_frame_older_than_300ms_is_stale);
    RUN(info_of_another_role_protocol_or_board_takes_no_frame);
    RUN(zero_takes_the_angles_now_and_writes_zero_once);
    RUN(zero_is_refused_while_the_node_warms_up_and_an_owed_one_waits);
    RUN(a_zero_write_that_timed_out_goes_again_three_times_at_most);
    RUN(a_node_that_refuses_zero_gets_it_once_and_keeps_the_panel_zero);
    RUN(clear_zero_drops_a_zero_write_still_owed);
    RUN(a_zero_waits_for_the_link_and_goes_with_a_bind);
    RUN(a_zero_in_flight_when_the_link_drops_goes_on_the_next_link);
    RUN(an_owed_zero_waits_for_a_warm_frame_of_the_new_link);
    RUN(a_zero_the_node_refused_after_its_ack_is_owed_again);
    RUN(the_angle_from_the_zero_wraps_at_180);
    RUN(status_carries_the_cell_and_flags_reach_the_view);
    RUN(a_scan_lists_angle_nodes_and_is_refused_while_armed);
    RUN(writes_keep_250ms_apart_and_none_goes_before_info);
    RUN(off_ends_the_link_and_hides_the_frame);
    RUN(the_panels_length_goes_once_a_link_and_again_on_a_change);
    RUN(a_zero_held_by_the_warm_up_lets_length_go);
    RUN(a_node_built_before_length_refuses_it_once_a_link);
    RUN(a_config_with_length_is_the_nodes_settings_too);
    RUN(the_nodes_unbind_flag_forgets_the_node);
    RUN(a_node_in_use_on_the_discontinued_c6147_stays_an_angle_node);
    RUN(the_ws169_board_carries_the_angle_role);
    return test_summary("ang_node");
}
