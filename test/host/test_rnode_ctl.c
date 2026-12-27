/**
 * @file
 * @brief The panel's rcnode central (rnode_ctl.h) under a third handler, the
 *         probe, which is neither the power node's nor the balance node's: a
 *         role runs on the core with its hooks alone.
 *
 * Under test: every function with a NULL argument; the link up with INFO
 * read once, the edge and info hooks called with what INFO named, an INFO
 * the hook refuses or of another role not accepted, an INFO that fails
 * ending the link; the link's states before INFO; SETUP's values read
 * before the last bind kept (the address before stays), the rebind hook
 * on a new address and on a bind of the same one, the off hook at OFF;
 * a scan of either kind listing the probe's role only, with the rest
 * counted hidden; a bind refused past the list and while a scan runs; an
 * unbind; a CONTROL write only on a link; the update's target; the view
 * and its comparison over the found list; NODE ROLE's ROLE write (a role
 * the board's image runs goes out after CONFIG; ARMED, no CONFIG, a node
 * built before the image kind and a role the image does not run are
 * refused and counted; a ROLE owed at a drop counts as dropped) and the
 * view's role and roles by board and image kind.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "bleota.h"
#include "devimg.h"
#include "rnode_ctl.h"

/** @brief The handles the rig serves, as bal_rig.h's. @{ */
#define PR_CONN        3u
#define PR_STREAM_VAL  0x0012u
#define PR_STREAM_CCCD 0x0013u
#define PR_STATUS_VAL  0x0015u
#define PR_CONTROL_VAL 0x0017u
#define PR_INFO_VAL    0x0019u
/** @} */

/** @brief The bound node's address. */
#define PR_ADDR "A0:B1:C2:7F:3A:10 R"

/* The probe: a controller of its own with the core first. */
typedef struct {
    RNODE_CORE;
    char     addr[RNODE_ADDR_MAX];
    char     name[RNODE_NAME_MAX];
    uint32_t seq;
    unsigned ups, downs, infos, rebinds, rebinds_same, offs;
    bool     match_seen;
    uint8_t  board_seen;
    bool     refuse;        /* the info hook refuses INFO */
} probe_t;

/* The hooks: count, and accept INFO when it matches unless told not to. */
static void p_edge(rnode_ctl_t *r, bool up)
{
    probe_t *p = (probe_t *)r;
    if (up) {
        ++p->ups;
        p->info_read = false;
        p->info_ok = false;
        ncl_link(&p->nc);
    } else {
        ++p->downs;
        p->info_ok = false;
    }
}

static bool p_info(rnode_ctl_t *r, const rcnode_info_t *i, bool match,
                   uint32_t now_ms)
{
    (void)now_ms;
    probe_t *p = (probe_t *)r;
    ++p->infos;
    p->match_seen = match;
    p->board_seen = i->board;
    return match && !p->refuse;
}

static void p_rebind(rnode_ctl_t *r, bool same)
{
    probe_t *p = (probe_t *)r;
    ++p->rebinds;
    p->rebinds_same += same ? 1u : 0u;
}

static void p_off(rnode_ctl_t *r)
{
    ++((probe_t *)r)->offs;
}

/* The balance role scanned the power node's way, and the power role the
 * balance node's: the scan kind is the handler's choice. */
static const rnode_role_t k_named = {
    .role = RCNODE_ROLE_BALANCE, .owner = 5u, .scan = RNODE_SCAN_NAMED,
    .edge = p_edge, .info = p_info, .rebind = p_rebind, .off = p_off,
};
static const rnode_role_t k_maker = {
    .role = RCNODE_ROLE_POWER, .owner = 5u, .scan = RNODE_SCAN_MAKER,
    .edge = p_edge, .info = p_info, .rebind = NULL, .off = NULL,
};

/* The rig around the probe. */
typedef struct {
    probe_t  p;
    uint32_t now;
    uint8_t  role;          /* the role INFO names */
    uint8_t  board;         /* the board INFO names, 0 the C6-Zero */
    uint8_t  kind;          /* CONFIG's image kind; 0: CONFIG refused */
    bool     kind_none;     /* CONFIG taken, its kind 0 (built before) */
    unsigned fail_info;     /* INFO reads that fail */
    uint16_t tok_conn, tok_scan;
    unsigned writes;
    rcnode_ctl_t last;
} rig_t;

static bleu_evt_t ev(uint8_t kind, uint16_t token)
{
    bleu_evt_t e;
    memset(&e, 0, sizeof e);
    e.kind = kind;
    e.token = token;
    e.conn = PR_CONN;
    return e;
}

static void feed(rig_t *g, const bleu_evt_t *e)
{
    (void)rnode_event(&g->p.core, e, g->now);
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

/* The node's CONFIG on STREAM, with the rig's image kind, as a role's
 * handler hands it to the node's own settings. */
static void config_packet(rig_t *g)
{
    rcnode_config_t c;
    memset(&c, 0, sizeof c);
    c.hdr.type = RCNODE_T_CONFIG;
    c.flags = (uint8_t)(g->kind << RCNODE_CF_KIND_SHIFT);
    uint8_t b[RCNODE_CONFIG_LEN];
    const size_t n = rcnode_enc_config(&c, b, sizeof b);
    (void)ncl_packet(&g->p.nc, b, n, g->now);
}

/* Answer one action as the host stack and a node would. */
static void act(rig_t *g, const bleu_act_t *a)
{
    bleu_evt_t e;
    switch (a->kind) {
    case BLEU_ACT_SCAN:
        g->tok_scan = a->token;
        break;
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
        chr(g, a->token, RCNODE_ID_STREAM, PR_STREAM_VAL, BLEU_PROP_NOTIFY);
        chr(g, a->token, RCNODE_ID_STATUS, PR_STATUS_VAL,
            BLEU_PROP_READ | BLEU_PROP_NOTIFY);
        chr(g, a->token, RCNODE_ID_CONTROL, PR_CONTROL_VAL,
            BLEU_PROP_WRITE | BLEU_PROP_WRITE_NR);
        chr(g, a->token, RCNODE_ID_INFO, PR_INFO_VAL, BLEU_PROP_READ);
        e = ev(BLEU_EV_CHR_DONE, a->token);
        feed(g, &e);
        break;
    case BLEU_ACT_DISC_DSCS:
        e = ev(BLEU_EV_DSC, a->token);
        e.h1 = PR_STREAM_CCCD;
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
        i.proto = RCNODE_PROTO;
        i.role = g->role;
        i.board = g->board != 0u ? g->board : RCNODE_BOARD_C6_ZERO;
        e = ev(BLEU_EV_READ, a->token);
        e.len = (uint8_t)rcnode_enc_info(&i, e.data, sizeof e.data);
        if (g->fail_info > 0u) {
            --g->fail_info;
            e.len = 0u;
            e.status = 0x10Eu;
        }
        feed(g, &e);
        break;
    }
    case BLEU_ACT_WRITE:
    case BLEU_ACT_WRITE_NR:
        e = ev(BLEU_EV_WRITE_DONE, a->token);
        if (a->len >= 1u && a->data[0] == RCNODE_OP_CONFIG
            && g->kind == 0u && !g->kind_none) {
            e.status = 0x113u;          /* built before CONFIG */
        } else if (a->len >= 1u && a->data[0] == RCNODE_OP_CONFIG) {
            feed(g, &e);                /* taken; CONFIG on STREAM */
            config_packet(g);
            return;
        } else if (rcnode_dec_ctl(a->data, a->len, &g->last) == RCNODE_OK) {
            ++g->writes;
        }
        feed(g, &e);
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

/* One step as a role runs it: the central first, then the node's own
 * settings' write, which the probe always lets go. */
static void step(rig_t *g)
{
    bleu_act_t a;
    for (int i = 0; i < 64; ++i) {
        rnode_follow(&g->p.core, g->now);
        ncl_follow(&g->p.nc, &g->p.b, g->now);
        bool got = rnode_step(&g->p.core, g->now, false, &a);
        if (!got && ncl_send(&g->p.nc, &g->p.b, g->p.info_ok, false,
                             g->now)) {
            got = bleu_step(&g->p.b, g->now, &a);
        }
        if (!got) {
            return;
        }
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

/* SETUP's values: ON or OFF and the address, read with seq. */
static void config(rig_t *g, bool en, const char *addr, uint32_t seq)
{
    char was_addr[RNODE_ADDR_MAX];
    char was_name[RNODE_NAME_MAX];
    memcpy(was_addr, g->p.addr, sizeof was_addr);
    memcpy(was_name, g->p.name, sizeof was_name);
    const bool was_en = g->p.en;
    memset(g->p.addr, 0, sizeof g->p.addr);
    strncpy(g->p.addr, addr, sizeof g->p.addr - 1u);
    g->p.seq = seq;
    const rnode_cfg_t t = {
        .en = en, .was_en = was_en, .addr = g->p.addr, .name = g->p.name,
        .was_addr = was_addr, .was_name = was_name, .seq = &g->p.seq,
    };
    rnode_config(&g->p.core, &t, g->now);
}

/* The probe on @p h, ON, bound to PR_ADDR, Bluetooth synced. */
static void rig_init(rig_t *g, const rnode_role_t *h)
{
    memset(g, 0, sizeof *g);
    g->now = 1000u;
    g->role = h->role;
    rnode_init(&g->p.core, h);
    config(g, true, PR_ADDR, 0u);
    rnode_radio(&g->p.core, IMU_RADIO_READY, g->now);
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

static void scan_end(rig_t *g)
{
    bleu_evt_t e = ev(BLEU_EV_SCAN_END, g->tok_scan);
    feed(g, &e);
    step(g);
}

TEST_CASE(null_arguments_do_nothing)
{
    rig_t g;
    rig_init(&g, &k_named);
    rnode_view_t v;
    memset(&v, 0x5A, sizeof v);
    bleu_addr_t a;
    bool down = false;
    bleu_act_t out;
    const rcnode_ctl_t w = { .op = RCNODE_OP_LANG };
    rnode_init(NULL, &k_named);
    rnode_init(&g.p.core, NULL);
    CHECK(g.p.h == &k_named);
    CHECK(!rnode_on(NULL));
    rnode_config(NULL, NULL, 0u);
    rnode_config(&g.p.core, NULL, 0u);
    rnode_radio(NULL, IMU_RADIO_READY, 0u);
    rnode_hold(NULL, true, 0u);
    rnode_follow(NULL, 0u);
    CHECK_EQ(rnode_scan(NULL, false, 0u), RNODE_SCAN_NOT_READY);
    CHECK(!rnode_bind(NULL, 0u, g.p.addr, g.p.name, 0u));
    CHECK(!rnode_bind(&g.p.core, 0u, NULL, g.p.name, 0u));
    CHECK(!rnode_unbind(NULL, g.p.addr, g.p.name, 0u));
    CHECK(!rnode_unbind(&g.p.core, g.p.addr, NULL, 0u));
    CHECK(!rnode_event(NULL, NULL, 0u));
    CHECK(!rnode_event(&g.p.core, NULL, 0u));
    CHECK(!rnode_step(NULL, 0u, false, &out));
    CHECK(!rnode_step(&g.p.core, 0u, false, NULL));
    CHECK(!rnode_send(NULL, &w, 0u));
    CHECK(!rnode_send(&g.p.core, NULL, 0u));
    CHECK_EQ(rnode_link(NULL), RNODE_LINK_OFF);
    CHECK(!rnode_target(NULL, PR_ADDR, &a, &down));
    CHECK(!rnode_target(&g.p.core, NULL, &a, &down));
    rnode_view(NULL, "", "", 0u, &v);
    CHECK_EQ(v.found_n, 0x5Au);         /* left as it was */
    rnode_view(&g.p.core, "", "", 0u, NULL);
    CHECK(!rnode_view_same(NULL, &v, true));
    CHECK(!rnode_view_same(&v, NULL, false));
    CHECK_EQ(g.p.bind_seq, 0u);
}

TEST_CASE(a_third_role_comes_up_on_the_core)
{
    rig_t g;
    rig_init(&g, &k_named);
    CHECK_EQ(rnode_link(&g.p.core), RNODE_LINK_CONNECTING);
    run(&g, 50u);
    CHECK(g.p.linked);
    CHECK(g.p.info_read);
    CHECK(g.p.info_ok);
    CHECK_EQ(g.p.ups, 1u);
    CHECK_EQ(g.p.infos, 1u);            /* read once a link */
    CHECK(g.p.match_seen);
    CHECK_EQ(g.p.board_seen, RCNODE_BOARD_C6_ZERO);
    CHECK_EQ(g.p.info_role, RCNODE_ROLE_BALANCE);
    CHECK_EQ(g.p.info_proto, RCNODE_PROTO);
    CHECK_EQ(g.p.info_board, RCNODE_BOARD_C6_ZERO);
    CHECK_EQ(rnode_link(&g.p.core), RNODE_LINK_INFO);
    /* A CONTROL write goes on the link. */
    const rcnode_ctl_t w = { .op = RCNODE_OP_LANG, .lang = RCNODE_LANG_DE };
    CHECK(rnode_send(&g.p.core, &w, g.now));
    step(&g);
    CHECK_EQ(g.writes, 1u);
    CHECK_EQ(g.last.op, RCNODE_OP_LANG);
    CHECK_EQ(g.last.lang, RCNODE_LANG_DE);
    /* The update's target: bound, linked. */
    bleu_addr_t a;
    bool down = true;
    CHECK(rnode_target(&g.p.core, g.p.addr, &a, &down));
    CHECK(!down);
    CHECK_EQ(a.val[0], 0x10u);
}

TEST_CASE(info_of_another_role_or_refused_by_the_hook_is_not_taken)
{
    rig_t g;
    rig_init(&g, &k_named);
    g.role = RCNODE_ROLE_POWER;
    run(&g, 50u);
    CHECK(g.p.linked);
    CHECK(!g.p.match_seen);
    CHECK(!g.p.info_ok);
    CHECK_EQ(g.p.info_role, RCNODE_ROLE_POWER);
    rig_init(&g, &k_named);
    g.p.refuse = true;
    run(&g, 50u);
    CHECK(g.p.match_seen);
    CHECK(!g.p.info_ok);
}

TEST_CASE(an_info_that_fails_ends_the_link)
{
    rig_t g;
    rig_init(&g, &k_named);
    g.fail_info = 1u;
    run(&g, 50u);
    CHECK_EQ(g.p.info_failed, 1u);
    CHECK_EQ(g.p.downs, 1u);
    CHECK_EQ(g.p.infos, 0u);
    run(&g, 5000u);                     /* the backoff, then a link */
    CHECK(g.p.linked);
    CHECK(g.p.info_ok);
    CHECK_EQ(g.p.ups, 2u);
}

TEST_CASE(the_link_states_before_info)
{
    rig_t g;
    rig_init(&g, &k_named);
    rnode_radio(&g.p.core, IMU_RADIO_STARTING, g.now);
    CHECK_EQ(rnode_link(&g.p.core), RNODE_LINK_STARTING);
    rnode_radio(&g.p.core, IMU_RADIO_NO_SYNC, g.now);
    CHECK_EQ(rnode_link(&g.p.core), RNODE_LINK_NO_BT);
    rnode_radio(&g.p.core, IMU_RADIO_NO_LINK, g.now);
    CHECK_EQ(rnode_link(&g.p.core), RNODE_LINK_C6_FAILED);
    rnode_radio(&g.p.core, IMU_RADIO_READY, g.now);
    CHECK_EQ(rnode_link(&g.p.core), RNODE_LINK_CONNECTING);
    rnode_hold(&g.p.core, true, g.now);
    CHECK(!rnode_on(&g.p.core));
    CHECK_EQ(rnode_link(&g.p.core), RNODE_LINK_OFF);
    rnode_hold(&g.p.core, true, g.now);  /* twice is once */
    rnode_hold(&g.p.core, false, g.now);
    config(&g, true, "", 0u);
    CHECK_EQ(rnode_link(&g.p.core), RNODE_LINK_NONE);
    bleu_addr_t a;
    bool down = false;
    CHECK(!rnode_target(&g.p.core, g.p.addr, &a, &down));
    config(&g, false, "", 0u);
    CHECK_EQ(rnode_link(&g.p.core), RNODE_LINK_OFF);
}

TEST_CASE(setup_values_older_than_the_last_bind_keep_its_address)
{
    rig_t g;
    rig_init(&g, &k_named);
    CHECK_EQ(g.p.rebinds, 1u);          /* the first address */
    CHECK_EQ(g.p.rebinds_same, 0u);
    run(&g, 50u);
    CHECK(rnode_scan(&g.p.core, false, g.now) == RNODE_SCAN_STARTED);
    step(&g);
    adv(&g, 0x10u, -50, RCNODE_ROLE_BALANCE);
    scan_end(&g);
    CHECK_EQ(g.p.found_n, 1u);
    CHECK(rnode_bind(&g.p.core, 0u, g.p.addr, g.p.name, g.now));
    CHECK_EQ(g.p.bind_seq, 1u);
    CHECK_EQ(g.p.rebinds, 2u);
    CHECK_EQ(g.p.rebinds_same, 0u);     /* the list's text, not SETUP's */
    char bound[RNODE_ADDR_MAX];
    memcpy(bound, g.p.addr, sizeof bound);
    /* Read before SETUP kept the bind: the old text, seq 0. */
    config(&g, true, PR_ADDR, 0u);
    CHECK_STR_EQ(g.p.addr, bound);
    CHECK_EQ(g.p.seq, 1u);
    CHECK_EQ(g.p.rebinds, 2u);
    /* The same node bound again: the same address. */
    CHECK(rnode_bind(&g.p.core, 0u, g.p.addr, g.p.name, g.now));
    CHECK_EQ(g.p.rebinds_same, 1u);
    CHECK(rnode_unbind(&g.p.core, g.p.addr, g.p.name, g.now));
    CHECK_STR_EQ(g.p.addr, "");
    CHECK_EQ(g.p.bind_seq, 3u);
    CHECK(!rnode_unbind(&g.p.core, g.p.addr, g.p.name, g.now));
    config(&g, false, "", 3u);
    CHECK_EQ(g.p.offs, 1u);
}

TEST_CASE(a_named_scan_lists_the_role_at_its_end)
{
    rig_t g;
    rig_init(&g, &k_named);
    CHECK_EQ(rnode_scan(&g.p.core, true, g.now), RNODE_SCAN_ARMED);
    CHECK_EQ(g.p.refused, 1u);
    CHECK_EQ(rnode_scan(&g.p.core, false, g.now), RNODE_SCAN_STARTED);
    CHECK_EQ(rnode_scan(&g.p.core, false, g.now), RNODE_SCAN_NOT_READY);
    CHECK_EQ(g.p.scan_unready, 1u);
    step(&g);
    CHECK_EQ(rnode_link(&g.p.core), RNODE_LINK_SCANNING);
    adv(&g, 1u, -70, RCNODE_ROLE_POWER);
    adv(&g, 2u, -60, RCNODE_ROLE_BALANCE);
    adv(&g, 3u, -50, RCNODE_ROLE_BALANCE);
    CHECK_EQ(g.p.found_n, 0u);          /* listed at the end */
    CHECK(!rnode_bind(&g.p.core, 0u, g.p.addr, g.p.name, g.now));
    CHECK_EQ(g.p.bind_refused, 1u);
    scan_end(&g);
    CHECK(g.p.scan_done);
    CHECK_EQ(g.p.found_n, 2u);
    CHECK_EQ(g.p.hidden, 1u);
    CHECK(!rnode_bind(&g.p.core, 2u, g.p.addr, g.p.name, g.now));
    CHECK_EQ(g.p.bind_refused, 2u);
    rnode_view_t v;
    memset(&v, 0, sizeof v);
    rnode_view(&g.p.core, g.p.addr, g.p.name, g.now, &v);
    CHECK_EQ(v.found_n, 2u);
    CHECK_EQ(v.hidden, 1u);
    CHECK(v.scan_done);
    CHECK_STR_EQ(v.bound_addr, PR_ADDR);
    CHECK_EQ(v.scan_armed, 1u);
    CHECK_EQ(v.scan_unready, 1u);
    CHECK_EQ(v.bind_refused, 2u);
    /* The rows past found_n count only for a comparison of all rows. */
    rnode_view_t w = v;
    CHECK(rnode_view_same(&v, &w, true));
    w.found[5].rssi = -1;
    CHECK(rnode_view_same(&v, &w, false));
    CHECK(!rnode_view_same(&v, &w, true));
    w = v;
    w.found[1].rssi = -1;
    CHECK(!rnode_view_same(&v, &w, false));
    w = v;
    w.hidden = 9u;
    CHECK(!rnode_view_same(&v, &w, false));
}

TEST_CASE(a_maker_scan_lists_the_role_at_once_and_stops_at_arm)
{
    rig_t g;
    rig_init(&g, &k_maker);
    CHECK_EQ(rnode_scan(&g.p.core, false, g.now), RNODE_SCAN_STARTED);
    step(&g);
    adv(&g, 1u, -70, RCNODE_ROLE_POWER);
    adv(&g, 2u, -60, RCNODE_ROLE_BALANCE);
    adv(&g, 3u, -50, RCNODE_ROLE_POWER);
    CHECK_EQ(g.p.found_n, 2u);
    CHECK_STR_EQ(g.p.found[0].addr, "00:00:00:00:00:03 R");  /* strongest */
    CHECK_EQ(g.p.hidden, 1u);
    bleu_act_t a;
    CHECK(rnode_step(&g.p.core, g.now, true, &a));    /* the stop */
    CHECK(g.p.scan_cut);
    CHECK(!g.p.b.scanning);
    step(&g);
    CHECK(g.p.scan_done);
    CHECK(rnode_bind(&g.p.core, 1u, g.p.addr, g.p.name, g.now));
    CHECK_STR_EQ(g.p.addr, "00:00:00:00:00:01 R");
}

/* A node of the C6-Zero's power image (kind 2), bound as a balance node:
 * NODE ROLE writes POWER to it once CONFIG named the kind. */
static void role_rig(rig_t *g, uint8_t board, uint8_t kind)
{
    rig_init(g, &k_named);
    g->board = board;
    g->kind = kind;
    run(g, 50u);
}

TEST_CASE(a_role_the_image_runs_goes_to_the_node_after_config)
{
    rig_t g;
    role_rig(&g, RCNODE_BOARD_C6_ZERO, BLEOTA_KIND_NODE_POWER);
    CHECK(ncl_have(&g.p.nc));
    CHECK_EQ(ncl_kind(&g.p.nc), BLEOTA_KIND_NODE_POWER);
    CHECK_EQ(rnode_role(&g.p.core, RCNODE_ROLE_POWER, false), NCL_REQ_OK);
    step(&g);
    CHECK_EQ(g.writes, 1u);
    CHECK_EQ(g.last.op, RCNODE_OP_ROLE);
    CHECK_EQ(g.last.role, RCNODE_ROLE_POWER);
    CHECK_EQ(g.p.nc.req_no, 0u);
    /* The 1.85 in its power role takes ANGLE, the 1.69 and a node in use
     * on the discontinued C6-1.47 POWER. */
    role_rig(&g, RCNODE_BOARD_WS185, BLEOTA_KIND_NODE_WS185);
    CHECK_EQ(rnode_role(&g.p.core, RCNODE_ROLE_ANGLE, false), NCL_REQ_OK);
    step(&g);
    CHECK_EQ(g.last.op, RCNODE_OP_ROLE);
    CHECK_EQ(g.last.role, RCNODE_ROLE_ANGLE);
    role_rig(&g, RCNODE_BOARD_WS169, BLEOTA_KIND_NODE_WS169);
    CHECK_EQ(rnode_role(&g.p.core, RCNODE_ROLE_POWER, false), NCL_REQ_OK);
    step(&g);
    CHECK_EQ(g.last.role, RCNODE_ROLE_POWER);
    role_rig(&g, RCNODE_BOARD_C6147, BLEOTA_KIND_NODE_C6147);
    CHECK_EQ(rnode_role(&g.p.core, RCNODE_ROLE_POWER, false), NCL_REQ_OK);
    step(&g);
    CHECK_EQ(g.last.role, RCNODE_ROLE_POWER);
}

TEST_CASE(a_role_write_is_refused_armed_unknown_old_or_not_run)
{
    rig_t g;
    CHECK_EQ(rnode_role(NULL, RCNODE_ROLE_POWER, false), NCL_REQ_UNKNOWN);
    /* ARMED, an arm waiting: not while a run may use the node. */
    role_rig(&g, RCNODE_BOARD_C6_ZERO, BLEOTA_KIND_NODE_BAL);
    CHECK_EQ(rnode_role(&g.p.core, RCNODE_ROLE_POWER, true), NCL_REQ_ARMED);
    /* A role the image does not run: ANGLE on the C6-Zero, SERVO, 0, 8. */
    CHECK_EQ(rnode_role(&g.p.core, RCNODE_ROLE_ANGLE, false), NCL_REQ_BAD);
    CHECK_EQ(rnode_role(&g.p.core, RCNODE_ROLE_SERVO, false), NCL_REQ_BAD);
    CHECK_EQ(rnode_role(&g.p.core, 0u, false), NCL_REQ_BAD);
    CHECK_EQ(rnode_role(&g.p.core, 8u, false), NCL_REQ_BAD);
    CHECK_EQ(g.p.nc.req_no, 5u);
    CHECK_EQ(g.p.nc.req_why, NCL_REQ_BAD);
    step(&g);
    CHECK_EQ(g.writes, 0u);
    /* The display node runs POWER alone. */
    role_rig(&g, RCNODE_BOARD_ES3C28P, BLEOTA_KIND_NODE_POWER_S3);
    CHECK_EQ(rnode_role(&g.p.core, RCNODE_ROLE_BALANCE, false), NCL_REQ_BAD);
    /* A kind of another board: no role. */
    role_rig(&g, RCNODE_BOARD_ES3C28P, BLEOTA_KIND_NODE_POWER);
    CHECK_EQ(rnode_role(&g.p.core, RCNODE_ROLE_POWER, false), NCL_REQ_BAD);
    /* A node built before CONFIG: no settings known. */
    role_rig(&g, RCNODE_BOARD_C6_ZERO, 0u);
    CHECK(!ncl_have(&g.p.nc));
    CHECK_EQ(rnode_role(&g.p.core, RCNODE_ROLE_POWER, false),
             NCL_REQ_UNKNOWN);
    /* A node built before the image kind: CONFIG without one. */
    rig_init(&g, &k_named);
    g.kind_none = true;
    run(&g, 50u);
    CHECK(ncl_have(&g.p.nc));
    CHECK_EQ(rnode_role(&g.p.core, RCNODE_ROLE_POWER, false),
             NCL_REQ_UNKNOWN);
    CHECK_EQ(g.p.nc.req_why, NCL_REQ_UNKNOWN);
    step(&g);
    CHECK_EQ(g.writes, 0u);
}

TEST_CASE(a_role_owed_at_a_drop_counts_as_dropped_and_is_not_sent_again)
{
    rig_t g;
    role_rig(&g, RCNODE_BOARD_C6_ZERO, BLEOTA_KIND_NODE_POWER);
    CHECK_EQ(rnode_role(&g.p.core, RCNODE_ROLE_POWER, false), NCL_REQ_OK);
    ncl_link(&g.p.nc);                  /* the link drops before it goes */
    CHECK_EQ(g.p.nc.dropped, 1u);
    CHECK(!g.p.nc.role_owed);
    step(&g);
    CHECK_EQ(g.writes, 0u);
}

TEST_CASE(the_view_names_the_role_on_the_link_and_the_roles_of_the_image)
{
    rig_t g;
    rnode_view_t v;
    role_rig(&g, RCNODE_BOARD_C6_ZERO, BLEOTA_KIND_NODE_POWER);
    memset(&v, 0, sizeof v);
    rnode_view(&g.p.core, g.p.addr, g.p.name, g.now, &v);
    CHECK(v.have_cfg);
    CHECK_EQ(v.node_role, RCNODE_ROLE_BALANCE);
    CHECK_EQ(v.node_roles, DEVIMG_ROLE_BIT(RCNODE_ROLE_POWER)
                           | DEVIMG_ROLE_BIT(RCNODE_ROLE_BALANCE));
    /* Another role on the link: INFO names it, the roles stay unknown
     * without CONFIG, which the handler asks only of its own role. */
    rig_init(&g, &k_named);
    g.role = RCNODE_ROLE_POWER;
    g.kind = BLEOTA_KIND_NODE_POWER;
    run(&g, 50u);
    memset(&v, 0, sizeof v);
    rnode_view(&g.p.core, g.p.addr, g.p.name, g.now, &v);
    CHECK_EQ(v.node_role, RCNODE_ROLE_POWER);
    CHECK_EQ(v.node_roles, 0u);
    /* The 1.85: POWER and ANGLE. */
    role_rig(&g, RCNODE_BOARD_WS185, BLEOTA_KIND_NODE_WS185);
    memset(&v, 0, sizeof v);
    rnode_view(&g.p.core, g.p.addr, g.p.name, g.now, &v);
    CHECK_EQ(v.node_roles, DEVIMG_ROLE_BIT(RCNODE_ROLE_POWER)
                           | DEVIMG_ROLE_BIT(RCNODE_ROLE_ANGLE));
    rnode_view_t w = v;
    CHECK(rnode_view_same(&v, &w, true));
    w.node_roles = 0u;
    CHECK(!rnode_view_same(&v, &w, true));
    w = v;
    w.node_role = RCNODE_ROLE_ANGLE;
    CHECK(!rnode_view_same(&v, &w, true));
    /* No link: no role. */
    rig_init(&g, &k_named);
    memset(&v, 0, sizeof v);
    rnode_view(&g.p.core, g.p.addr, g.p.name, g.now, &v);
    CHECK_EQ(v.node_role, 0u);
    CHECK_EQ(v.node_roles, 0u);
}

int main(void)
{
    RUN(null_arguments_do_nothing);
    RUN(a_third_role_comes_up_on_the_core);
    RUN(info_of_another_role_or_refused_by_the_hook_is_not_taken);
    RUN(an_info_that_fails_ends_the_link);
    RUN(the_link_states_before_info);
    RUN(setup_values_older_than_the_last_bind_keep_its_address);
    RUN(a_named_scan_lists_the_role_at_its_end);
    RUN(a_maker_scan_lists_the_role_at_once_and_stops_at_arm);
    RUN(a_role_the_image_runs_goes_to_the_node_after_config);
    RUN(a_role_write_is_refused_armed_unknown_old_or_not_run);
    RUN(a_role_owed_at_a_drop_counts_as_dropped_and_is_not_sent_again);
    RUN(the_view_names_the_role_on_the_link_and_the_roles_of_the_image);
    return test_summary("rnode_ctl");
}
