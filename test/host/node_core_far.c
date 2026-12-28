/**
 * @file
 * @brief See node_core_far.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_core_far.h"

#include <stdlib.h>
#include <string.h>

#include "bench_pair.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_pass.h"
#include "link_pages_power.h"
#include "link_pages_supply.h"
#include "link_version.h"
#include "node.h"
#include "node_ble_far.h"
#include "node_srv.h"
#include "node_srv_card_ev.h"
#include "node_srv_evq.h"
#include "node_srv_frame.h"
#include "node_srv_pump.h"
#include "node_srv_win.h"
#include "srv_accept.h"
#include "srv_pair.h"
#include "../../shared/ui/servo_node/srv_accept_test.h"

/* ---------------------------------------------------------------- the node */

/** @brief The queue of node_srv_evq.c. */
struct node_stub_queue {
    srv_ev_t ev[NODE_SRV_EVQ_LEN];
    unsigned n;
};

static struct node_stub_queue s_q;
static uint32_t        s_ms;       /**< the clock */
static node_srv_pol_t  s_pol;
static nsa_t           s_ask;
static nsg_t           s_grant;
static nsp_t           s_pw;
static node_srv_out_t  s_out;
static node_srv_view_t s_view;     /**< the IOmcu's pages */
static node_srv_mark_t s_seen;
static uint8_t         s_sev;      /**< RCNODE_SEV_* for the next frame */
static bool            s_app;      /**< APP MODE */
static uint32_t        s_stop_at;  /**< the STOP on its screen, 0 none */
static uint16_t        s_off_here; /**< the OFF on its screen, 0 none */
static uint32_t        s_off_at;   /**< when it is pressed */
static uint32_t        s_link_ms;  /**< each way over the radio */
static uint32_t        s_late_ms;  /**< the next ON was lost and sent again */
static core_did_t      s_did;
static bool            s_anew;     /**< the next STOP starts s_did anew */

static const nce_t k_core = { &s_grant, &s_ask, &s_pol, &s_view, &s_pw };
static const uint8_t k_panel[6] = { 0x20, 0x5B, 0x4F, 0x3B, 0x01, 0x5C };

uint64_t node_us(void) { return (uint64_t)s_ms * 1000u; }

QueueHandle_t xQueueCreate(UBaseType_t len, UBaseType_t size)
{
    (void)len;
    (void)size;
    s_q.n = 0u;
    return &s_q;
}

BaseType_t xQueueSend(QueueHandle_t q, const void *item, TickType_t wait)
{
    (void)wait;
    if (q->n >= NODE_SRV_EVQ_LEN) {
        return pdFALSE;
    }
    memcpy(&q->ev[q->n++], item, sizeof q->ev[0]);
    return pdTRUE;
}

BaseType_t xQueueReceive(QueueHandle_t q, void *item, TickType_t wait)
{
    (void)wait;
    if (q->n == 0u) {
        return pdFALSE;
    }
    memcpy(item, &q->ev[0], sizeof q->ev[0]);
    --q->n;
    memmove(&q->ev[0], &q->ev[1], q->n * sizeof q->ev[0]);
    return pdTRUE;
}

static bool s_alone;  /**< the radio is gone */
static bool s_bonded; /**< the link is a bond */
static bool s_mum;    /**< the IOmcu answers nothing */

/** @brief What the IOmcu does, to the suite's.  @param c It. */
static void does(const rcnode_ctl_t *c) { ble_does(c); }

/** @brief The rail or ports as the IOmcu switches them.
 *  @param on ON.  @param what RCNODE_SPT_RAIL or port bits. */
static void switched(bool on, uint16_t what)
{
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_POWER;
    c.pw_on = on ? 1u : 0u;
    c.pw_what = what;
    uint16_t *p = s_view.power;
    if (what == RCNODE_SPT_RAIL) {
        p[LINK_PW_RAIL] = on ? 1u : 0u;
    } else {
        p[LINK_PW_PORT_ON] = on ? (uint16_t)(p[LINK_PW_PORT_ON] | what)
                                : (uint16_t)(p[LINK_PW_PORT_ON] & ~what);
    }
    s_did.ons += on ? 1u : 0u;
    s_did.on |= on ? what : 0u;
    does(&c);
}

/** @brief SETMV and SOURCE as node_srv_chan.c's do_chan() judges them; the
 *         commands while ARMED.  @param c The write. */
static void chan(const rcnode_ctl_t *c)
{
    const node_srv_pw_why_t gate =
        node_srv_ble_on_why(node_srv_pol_power_on(&s_pol, s_ms), s_pol.card);
    uint16_t *set = &s_view.power[LINK_PW_RAIL_MV];
    if (c->op == RCNODE_OP_SRV_SETMV) {
        if (nsw_judge_setmv(&s_view, gate, c->mv, true) != RCNODE_SOY_OK
            || (c->mv > *set && !nsg_mv_ok(&s_grant, c->mv))) {
            return;
        }
        s_did.raises += c->mv > *set ? 1u : 0u;
        *set = c->mv;
        does(c);
    } else if (c->op == RCNODE_OP_SRV_SOURCE) {
        if (c->src == RCNODE_SSRC_OFF || gate == NODE_SRV_PW_OK) {
            does(c);
        }
    } else if (c->op == RCNODE_OP_SRV_CMD && s_pol.arm == NODE_SRV_ARMED) {
        does(c);
    }
}

static rcnode_ctl_t s_chan[8];  /**< its writes until the next turn */
static unsigned     s_chans;

/** @brief node_srv_chan.c's queue: judged after the pump took every event
 *         that came before.  @param c The write. */
static void chan_post(const rcnode_ctl_t *c)
{
    if (s_chans >= sizeof s_chan / sizeof s_chan[0]) {
        abort();
    }
    s_chan[s_chans++] = *c;
}

/** @brief A write that belongs to parts this rig leaves out.  @param c It. */
static void left_out(const rcnode_ctl_t *c) { (void)c; }

static uint16_t s_stall_ma;   /**< the last stall rule's threshold */
static uint32_t s_stall_ms;   /**< and its time */

/** @brief The stall rule, kept but not judged here.  @param c It. */
static void stall(const rcnode_ctl_t *c)
{
    if (c->stall_mask != 0u) {
        s_stall_ma = c->stall_ma;
        s_stall_ms = c->stall_wins * RCNODE_SRV_WIN_MS;
    }
}

static const node_srv_sink_t k_sink = {
    .keepalive = node_srv_post_keepalive,
    .stop = node_srv_post_stop,
    .arm = node_srv_post_arm_bonded,
    .safe = node_srv_post_safe,
    .pwrep = node_srv_post_pwrep,
    .power = node_srv_post_power_ble,
    .chan = chan_post,
    .accept = node_srv_post_accept_bonded,
    .tun = NULL,
    .thr = left_out,
    .sub = left_out,
    .stall = stall,
    .who = node_srv_post_who,
    .run = node_srv_post_run_bonded,
};

static void on_stop(uint8_t *sev)
{
    *sev |= nce_stop(&k_core, s_ms);
    if (s_anew) {
        s_anew = false;
        memset(&s_did, 0, sizeof s_did);
    }
}

static void on_safe(uint8_t *sev) { *sev |= nce_safe(&k_core); }

/** @brief node_srv_link.c's pump_event(). */
static void on_event(uint8_t *sev, const srv_ev_t *ev)
{
    if (ev->kind == EV_KA) {
        node_srv_pol_keepalive(&s_pol, ev->ms, ev->value != 0u);
    } else if (ev->kind == EV_PW_ON || ev->kind == EV_PW_ON_BLE) {
        nce_power_on(&k_core, ev, s_ms);
    } else {
        const nce_in_t in = { .now = s_ms, .bonded = s_bonded,
                              .app_mode = s_app,
                              .gate = node_srv_ble_on_why(
                                  node_srv_pol_power_on(&s_pol, s_ms),
                                  s_pol.card) };
        *sev |= nce_event(&k_core, ev, &in);
    }
}

/** @brief node_srv_link.c's pump_off(). */
static void on_off(void)
{
    uint32_t at = 0u;
    const uint16_t what = node_srv_evq_off_here_take(&at);
    if (what != 0u) {
        nce_off_here(&k_core, what, at);
    }
}

static void on_drop(const srv_ev_t *ev, nspm_late_t why)
{
    (void)ev;
    (void)why;
}

/** @brief One pump, in node_srv_link.c's order. */
static void pump(void)
{
    static const nspm_ops_t k_ops = { on_stop, on_safe, on_off, on_event, on_drop,
                                      &s_grant, &s_pol, &s_pw };
    const node_srv_arm_t arm = s_pol.arm;
    const bool card = s_pol.card && s_pol.panel == NODE_SRV_LINKED;
    const bool open = s_ask.open;
    nsp_post_off(&s_pw, (uint16_t)node_srv_evq_off_take());
    (void)nspm_run(&s_seen, &k_ops, &s_sev);
    node_srv_pol_ble(&s_pol, s_ms, !s_alone);
    const nce_in_t in = { .now = s_ms, .bonded = s_bonded && !s_alone,
                          .app_mode = s_app };
    s_sev |= nce_link(&k_core, &in);
    s_sev |= nce_step(&k_core, s_ms, &s_out);
    s_sev |= node_srv_pol_events(&s_pol);
    s_did.arms += arm == NODE_SRV_SAFE && s_pol.arm != NODE_SRV_SAFE ? 1u : 0u;
    s_did.accepts += !card && s_pol.card && s_pol.panel == NODE_SRV_LINKED
                         ? 1u : 0u;
    s_did.cards += !open && s_ask.open ? 1u : 0u;
}

/** @brief A write of the switch (nsp_ops_t). */
static bool pw_write(void *ctx, uint8_t page, uint8_t off, uint8_t n,
                     const uint16_t *regs, node_srv_x_t kind, bool once,
                     uint8_t *nack)
{
    (void)ctx;
    (void)n;
    (void)once;
    *nack = 0u;
    pump();
    if (page != LINK_PAGE_POWER
        || !node_srv_pol_keep(&s_pol, &s_out, kind, 0u, 0u)) {
        return false;
    }
    if (off == LINK_PW_RAIL) {
        switched(regs[0] != 0u, RCNODE_SPT_RAIL);
    } else if (off == LINK_PW_PORT_SET || off == LINK_PW_PORT_CLR) {
        switched(off == LINK_PW_PORT_SET, regs[0]);
    }
    return true;
}

static bool pw_read(void *ctx, uint8_t page, uint8_t n, uint16_t *out,
                    node_srv_x_t kind)
{
    (void)ctx;
    (void)kind;
    if (page != LINK_PAGE_POWER) {
        return false;
    }
    memcpy(out, s_view.power, n * sizeof out[0]);
    return true;
}

static node_srv_pw_why_t pw_gate(void *ctx)
{
    (void)ctx;
    return node_srv_pol_power_on(&s_pol, s_ms);
}

static bool pw_yield(void *ctx)
{
    (void)ctx;
    pump();
    return s_out.off || s_pol.off_owed;
}

/** @brief One turn of the `srv` task, each ms. */
static void turn(void)
{
    static const nsp_ops_t k_ops = { NULL, pw_write, pw_read, pw_gate, pw_yield };
    if (s_stop_at != 0u && s_ms >= s_stop_at) {
        s_stop_at = 0u;
        node_srv_post_stop_here();
    }
    if (s_off_here != 0u && (int32_t)(s_ms - s_off_at) >= 0) {
        node_srv_post_off_here(s_off_here);
        s_off_here = 0u;
        memset(&s_did, 0, sizeof s_did);
    }
    pump();
    for (unsigned i = 0u; i < s_chans; ++i) {
        chan(&s_chan[i]);
    }
    s_chans = 0u;
    if (!s_mum) {
        node_srv_pol_answer(&s_pol, s_ms);
    }
    if (s_out.off) {
        if (s_view.power[LINK_PW_RAIL] != 0u) {
            switched(false, RCNODE_SPT_RAIL);
        }
        if (s_view.power[LINK_PW_PORT_ON] != 0u) {
            switched(false, LINK_PW_PORT_ALL);
        }
        node_srv_pol_off_done(&s_pol, s_out.off_gen);
        nsp_all_off_done(&s_pw);
    } else if (s_pol.pw_off) {
        (void)nsp_do_off(&s_pw, &k_ops, s_view.power);
    } else if (s_out.arm_write) {
        node_srv_pol_arm_done(&s_pol, s_ms, true);
    } else if (s_pw.on_what != 0u) {
        uint16_t supply[LINK_SP_COUNT] = { 0u };
        nsp_do_on(&s_pw, &k_ops, s_view.power, supply, s_ms);
    } else {
        node_srv_pol_status(&s_pol, s_ms, 0u);
    }
}

/* --------------------------------------------------------------- the panel */

static bench_pair_t    s_pair;
static srv_accept_t    s_acc;
static srv_pair_seen_t s_asks;     /**< the controller's asks taken */
static pair_act_t      s_todo;     /**< the pair's writes to come */
static pair_node_t     s_node;     /**< the node as the pair reads it */
static bool            s_latched;  /**< an error's STOP */

/** @brief panel_pair.c's apply(). */
static void apply(const pair_act_t *act)
{
    bench_pair_merge(&s_todo, act);
    if (act->error) {
        s_latched = true;
        ble_stop(true);
    }
}

/** @brief panel_pair_blec() and panel_pair_service(), one after the other.
 *  @param c The controller.  @param now The clock. */
static void service(srv_node_t *c, uint32_t now)
{
    srv_pair_asks_t asks;
    srv_pair_take(c, &s_asks, &asks);
    const pair_act_t own = s_todo;
    memset(&s_todo, 0, sizeof s_todo);
    srv_pair_own(c, &s_asks, &own, asks.safe, now);
    srv_pair_node(c, now, &s_node);
    const pair_local_t l = { .stopped = c->stopped || s_latched,
                             .stops = c->stop_seq,
                             .latched = c->stopped || s_latched };
    pair_act_t act;
    if (asks.arm) {
        pair_need_t need;
        srv_pair_ask_need(&asks, &need);
        (void)bench_pair_arm(&s_pair, &need, &l, &s_node, now, &act);
        apply(&act);
    }
    if (asks.safe) {
        bench_pair_disarm(&s_pair, &l, &s_node, now, &act);
        apply(&act);
    }
    if (asks.accept) {
        (void)bench_pair_accept(&s_pair, &l, &s_node, now, &act);
        apply(&act);
    }
    if (srv_accept_step(&s_acc, ble_need(),
                        &s_node, &l, s_pair.st == PAIR_IDLE)) {
        (void)bench_pair_accept(&s_pair, &l, &s_node, now, &act);
        apply(&act);
    }
    bench_pair_step(&s_pair, &l, &s_node, now, &act);
    apply(&act);
}

/* --------------------------------------------------- behind node_ble_far.c */

/** @brief The panel's writes on their way, in their order. */
static struct {
    rcnode_ctl_t w;
    uint32_t     at;    /**< when it arrives */
} s_way[64];
static unsigned s_ways;
static ble_core_frame_t s_frame;    /**< the last frame built */
static uint32_t         s_frame_at; /**< when it arrives */

static bool s_mute; /**< the GRANT writes get lost */
static bool s_no_end; /**< a run's end gets lost */
static bool s_deaf; /**< the panel reads no count of the OFFs */

static void core_write(const rcnode_ctl_t *w)
{
    if ((s_mute && w->op == RCNODE_OP_SRV_GRANT)
        || (s_no_end && w->op == RCNODE_OP_SRV_RUN
            && w->run_on == RCNODE_RUN_END)) {
        return;
    }
    if (s_ways >= sizeof s_way / sizeof s_way[0]) {
        abort();                /* more on their way than a link holds */
    }
    uint32_t at = s_ms + s_link_ms;
    if (w->op == RCNODE_OP_SRV_POWER && w->pw_on != 0u) {
        at += s_late_ms;
        s_late_ms = 0u;
    }
    if (s_ways > 0u && (int32_t)(s_way[s_ways - 1u].at - at) > 0) {
        at = s_way[s_ways - 1u].at;     /* the radio keeps their order */
    }
    s_way[s_ways].w = *w;
    s_way[s_ways++].at = at;
}

/** @brief The writes that arrive now. */
static void arrive(void)
{
    unsigned n = 0u;
    for (; n < s_ways && (int32_t)(s_ms - s_way[n].at) >= 0; ++n) {
        (void)node_srv_frame_control(&s_way[n].w, k_panel, &k_sink);
    }
    s_ways -= n;
    memmove(&s_way[0], &s_way[n], s_ways * sizeof s_way[0]);
}

static void core_ms(srv_node_t *c, uint32_t now, ble_core_frame_t *f)
{
    s_ms = now;
    arrive();
    turn();
    service(c, now);    /* before the controller's poll, as panel_srv_blec_poll() */
    s_view.pol = s_pol;
    s_view.ask = s_ask;
    s_view.offs_here = node_srv_evq_offs_here();
    rcnode_srv_t o;
    memset(&o, 0, sizeof o);
    node_srv_frame_fill(&s_view, s_sev, &o);
    node_srv_frame_bond(&o, s_bonded, s_app, nsw_can_go(&s_view));
    const ble_core_frame_t is = { .panel = o.panel, .arm = o.arm,
                                  .flags = s_deaf ? o.flags & (uint16_t)~RCNODE_SF_OFFS_MASK
                                                  : o.flags,
                                  .events = o.events,
                                  .set_mv = s_view.power[LINK_PW_RAIL_MV] };
    if (s_link_ms == 0u) {
        *f = is;
        return;
    }
    /* Built every 100ms; read at the first 100ms after its way. */
    static ble_core_frame_t read;
    if ((int32_t)(now - s_frame_at) >= 0) {
        read = s_frame;
    }
    if (now % 100u == 0u) {
        s_frame = is;
        s_frame_at = now + s_link_ms;
        s_sev = 0u;
    }
    *f = read;
}

static void core_sent(void) { s_sev = s_link_ms == 0u ? 0u : s_sev; }

/** @brief A ms without the radio: what is on its way gets lost. */
static uint8_t core_alone(uint32_t now)
{
    s_ms = now;
    s_alone = true;
    s_ways = 0u;
    turn();
    return (uint8_t)s_pol.arm;
}

static const ble_core_t k_ble = { core_write, core_ms, core_sent, core_alone };

void core_up(uint16_t mv)
{
    memset(&s_view, 0, sizeof s_view);
    memset(&s_did, 0, sizeof s_did);
    s_ms = ble_now();
    s_sev = 0u;
    s_app = true;
    s_alone = false;
    s_bonded = true;
    s_mum = false;
    s_mute = false;
    s_no_end = false;
    s_deaf = false;
    s_stop_at = 0u;
    s_off_here = 0u;
    s_link_ms = 0u;
    s_late_ms = 0u;
    s_ways = 0u;
    s_chans = 0u;
    s_latched = false;
    s_anew = false;
    s_view.linked = true;
    s_view.board = NODE_SRV_IOMCU_BOARD_RSN9;
    s_view.identity[LINK_ID_PROTOCOL_MAJOR] = LINK_PROTOCOL_MAJOR;
    s_view.identity[LINK_ID_PROTOCOL_MINOR] = LINK_MINOR_RSN9_PASS;
    s_view.read_rows = ~0u;
    s_view.power[LINK_PW_RAIL_MV] = mv;
    (void)node_srv_evq_init();
    s_seen = node_srv_evq_marks();
    node_srv_pol_init(&s_pol, s_ms);
    nsa_init(&s_ask);
    nsg_init(&s_grant);
    nsp_init(&s_pw);
    nsp_board(&s_pw, NODE_SRV_IOMCU_BOARD_RSN9, LINK_PW_COUNT_RSN9,
              LINK_MINOR_RSN9_PASS);
    node_srv_pol_answer(&s_pol, s_ms);
    (void)node_srv_pol_identity(&s_pol, LINK_PROTOCOL_MAJOR,
                                LINK_MINOR_RSN9_PASS,
                                NODE_SRV_IOMCU_BOARD_RSN9);
    bench_pair_init(&s_pair);
    srv_accept_init(&s_acc);
    memset(&s_asks, 0, sizeof s_asks);
    memset(&s_todo, 0, sizeof s_todo);
    ble_core(&k_ble);
}

void core_down(void) { ble_core(NULL); }

void core_stop(uint32_t in_ms) { s_stop_at = s_ms + in_ms + 1u; }

void core_off_in(uint16_t what, uint32_t in_ms)
{
    s_off_here = what;
    s_off_at = s_ms + in_ms;
}

void core_off(uint16_t what) { core_off_in(what, 0u); }

void core_link(uint32_t ms)
{
    s_link_ms = ms;
    s_frame_at = s_ms + 0x7FFFFFFFu;    /* none built yet */
}

void core_late(uint32_t ms) { s_late_ms = ms; }

bool core_granted(void) { return s_grant.on; }

bool core_latched(void) { return s_latched; }

void core_release(void)
{
    s_latched = false;
    ble_stop(false);
}

void core_app_mode(bool on) { s_app = on; }

uint16_t core_stall_rule(uint32_t *ms)
{
    *ms = s_stall_ms;
    return s_stall_ma;
}

void core_unbond(void) { s_bonded = false; }

void core_iomcu_mum(void) { s_mum = true; }

void core_mute(bool on) { s_mute = on; }

void core_lose_end(bool on) { s_no_end = on; }

void core_deaf(bool on) { s_deaf = on; }

bool core_thr_ok(void) { return nsg_thr_ok(&s_grant); }

uint8_t core_page(bool *next) { return nsg_shown(&s_grant, s_ms, next); }

void core_count_from_stop(void) { s_anew = true; }

const core_did_t *core_did(void) { return &s_did; }
