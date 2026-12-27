/**
 * @file
 * @brief The order in which the servo node's pump takes the panel's operations
 *         (firmware/node/main/servo/node_srv_pump.c), over the real queue and
 *         counts (node_srv_evq.c on a FreeRTOS queue of this file) into the
 *         real policy, card, grant and switch.
 *
 * The failures this is about: an ARM, a RUN, an ACCEPT, a card's hold or an
 * ON posted before a STOP or a SAFE and taken after it, on a node that
 * stands in STOPPED already, where a STOP owes no all-off writes; a STOP
 * that comes between the pump's look at the counts and its queue, or
 * between an operation's stamp and the queue; a SAFE lost to a full queue;
 * an ARM posted after the STOP refused with the older one.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "link_page_ids.h"
#include "link_pages_control.h"
#include "link_pages_identity.h"
#include "link_pages_pass.h"
#include "link_pages_power.h"
#include "link_pages_supply.h"
#include "link_version.h"
#include "node.h"
#include "node_srv.h"
#include "node_srv_ask.h"
#include "node_srv_card_ev.h"
#include "node_srv_evq.h"
#include "node_srv_grant.h"
#include "node_srv_policy.h"
#include "node_srv_pump.h"
#include "node_srv_pw.h"

#include <string.h>

static const uint8_t k_addr[6] = { 0x20, 0x5B, 0x4F, 0x3B, 0x01, 0x5C };

/** @brief Post an SRV_RUN of the panel.  @param on RCNODE_RUN_*. */
static void post_run(uint8_t on)
{
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_RUN;
    c.run_on = on;
    c.arm = on == RCNODE_RUN_BEGIN ? LINK_ARM_SURFACE : 0u;
    c.run = on == RCNODE_RUN_GRANTED ? 7u : 0u;
    node_srv_post_run_bonded(&c, k_addr);
}

/** @brief Post the GRANT of run 7: S3 at 5.00V. */
static void post_grant(void)
{
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_GRANT;
    c.run = 7u;
    c.run_port = 3u;
    c.arm = LINK_ARM_SURFACE;
    c.run_mv[0] = 5000u;
    node_srv_post_run_bonded(&c, k_addr);
}

/* ------------------------------------------- the queue and the clock */

/** @brief The queue of node_srv_evq.c, with the number of each post. */
struct node_stub_queue {
    srv_ev_t ev[NODE_SRV_EVQ_LEN];
    uint32_t id[NODE_SRV_EVQ_LEN];
    unsigned n;
};
static struct node_stub_queue s_q;
static uint32_t s_ms;               /**< the clock */
static uint32_t s_next;             /**< posts so far: each STOP, SAFE and operation takes one */
static uint32_t s_post;             /**< the operation being posted */
static uint32_t s_cur;              /**< the operation last taken from the queue */
static void (*s_at_send)(void);     /**< once, between the stamp and the queue */
static void (*s_at_take)(void);     /**< once, as the pump takes the next operation */

uint64_t node_us(void)
{
    return (uint64_t)s_ms * 1000u;
}

QueueHandle_t xQueueCreate(UBaseType_t len, UBaseType_t size)
{
    CHECK_EQ(len, NODE_SRV_EVQ_LEN);
    CHECK_EQ(size, sizeof(srv_ev_t));
    return &s_q;
}

/** @brief Run a hook once.  @param hook It. */
static void once(void (**hook)(void))
{
    void (*const f)(void) = *hook;
    *hook = NULL;
    if (f != NULL) {
        f();
    }
}

BaseType_t xQueueSend(QueueHandle_t q, const void *item, TickType_t wait)
{
    (void)wait;
    const uint32_t id = s_post;
    once(&s_at_send);
    if (q->n >= NODE_SRV_EVQ_LEN) {
        return pdFALSE;
    }
    memcpy(&q->ev[q->n], item, sizeof q->ev[0]);
    q->id[q->n++] = id;
    return pdTRUE;
}

BaseType_t xQueueReceive(QueueHandle_t q, void *item, TickType_t wait)
{
    (void)wait;
    once(&s_at_take);
    if (q->n == 0u) {
        return pdFALSE;
    }
    memcpy(item, &q->ev[0], sizeof q->ev[0]);
    s_cur = q->id[0];
    --q->n;
    memmove(&q->ev[0], &q->ev[1], q->n * sizeof q->ev[0]);
    memmove(&q->id[0], &q->id[1], q->n * sizeof q->id[0]);
    return pdTRUE;
}

/* ----------------------------------------------------------- the node */

static node_srv_pol_t  s_pol;
static nsa_t           s_ask;
static nsg_t           s_grant;
static nsp_t           s_pw;
static node_srv_out_t  s_out;
static node_srv_mark_t s_seen;
static uint8_t         s_sev;       /**< RCNODE_SEV_* of the pumps */
static uint16_t        s_ports;     /**< PORT_WANT as the IOmcu holds it */
static uint32_t        s_arm_id;    /**< the post that last started a switch to ARMED */
static uint32_t        s_on_id;     /**< the post of the ON last taken */
static uint32_t        s_on_at;     /**< when the pump took it, counted with the posts */
static uint32_t        s_port_id[9]; /**< each port: the post that switched it on */
static uint32_t        s_port_at[9]; /**< and when that was taken */
static uint32_t        s_stop_id;   /**< the last STOP posted */
static uint32_t        s_safe_id;   /**< the last SAFE posted */
static uint32_t        s_drops;     /**< operations dropped for a STOP or SAFE */

static void post_stop(void)
{
    s_stop_id = ++s_next;
    node_srv_post_stop();
}

static void post_safe(void)
{
    s_safe_id = ++s_next;
    node_srv_post_safe();
}

/** @brief The next post is a queued operation. */
static void op(void)
{
    s_post = ++s_next;
}

static void post_ka(bool stop)
{
    op();
    s_stop_id = stop ? s_post : s_stop_id;
    node_srv_post_keepalive(stop);
}

static void post_arm(void)
{
    op();
    node_srv_post_arm_bonded(LINK_ARM_SURFACE, k_addr);
}

static void post_on(unsigned k)
{
    op();
    node_srv_post_power_ble(true, (uint16_t)(1u << k));
}

static void take_stop(uint8_t *sev)
{
    (void)sev;
    node_srv_pol_stop(&s_pol, s_ms);
    (void)nsa_close(&s_ask, NSA_END_STOP);
    (void)nsg_end(&s_grant, NSG_END_STOP);
}

static void take_safe(uint8_t *sev)
{
    (void)sev;
    node_srv_pol_safe(&s_pol);
    (void)nsa_close(&s_ask, NSA_END_SAFE);
}

/** @brief node_srv_link.c's pump_event() for a bond in APP MODE. */
static void take_event(uint8_t *sev, const srv_ev_t *ev)
{
    (void)sev;
    const node_srv_arm_t was = s_pol.arm;
    switch (ev->kind) {
    case EV_KA:
        node_srv_pol_keepalive(&s_pol, ev->ms, ev->value != 0u);
        break;
    case EV_ARM: {
        node_srv_arm_why_t why = NODE_SRV_ARM_OK;
        (void)nsg_arm(&s_grant, &s_ask, &s_pol, ev->value, ev->addr,
                      ev->bonded, true, s_ms, &why);
        break;
    }
    case EV_ACCEPT:
        (void)nsg_end(&s_grant, NSG_END_OTHER);
        nsa_request_accept(&s_ask, ev->addr, s_ms);
        break;
    case EV_RUN:
        (void)nsg_run(&s_grant, &s_ask, &s_pol, ev->value, ev->addr, s_ms, NULL);
        break;
    case EV_RUN_END:
        (void)nsg_end(&s_grant, NSG_END_RUN);
        break;
    case EV_ASK_HOLD:
        (void)nsg_hold(&s_grant, &s_ask, &s_pol, (uint8_t)ev->value, s_ms);
        break;
    case EV_PW_ON:
    case EV_PW_ON_BLE: {
        node_srv_pw_why_t why = node_srv_pol_power_on(&s_pol, s_ms);
        if (ev->kind == EV_PW_ON_BLE && nsg_off_keeps(&s_grant, ev->value)) {
            why = NODE_SRV_PW_OFF_OWED;
        }
        const bool busy = nsp_busy(&s_pw);
        nsp_post_on(&s_pw, ev->value, why);
        if (!busy && nsp_busy(&s_pw)) {
            s_on_id = s_cur;
            s_on_at = ++s_next;
        }
        break;
    }
    default:
        break;
    }
    if (was == NODE_SRV_SAFE && s_pol.arm != NODE_SRV_SAFE) {
        s_arm_id = s_cur;
    }
}

static void take_off(void)
{
    uint32_t at = 0u;
    const uint16_t what = node_srv_evq_off_here_take(&at);
    CHECK(what != 0u);
    static const node_srv_view_t view;
    const nce_t c = { &s_grant, &s_ask, &s_pol, &view, &s_pw };
    nce_off_here(&c, what, at);
}

static void count_drop(const srv_ev_t *ev, nspm_late_t why)
{
    CHECK(ev->kind != EV_KA);
    CHECK(why != NSPM_FRESH);
    ++s_drops;
}

/** @brief One pump: node_srv_link.c's order.  @return A STOP was taken. */
static bool pump(void)
{
    nsp_post_off(&s_pw, (uint16_t)node_srv_evq_off_take());
    static const nspm_ops_t k_ops = { take_stop, take_safe, take_off, take_event, count_drop,
                                      &s_grant, &s_pol, &s_pw };
    const bool stop = nspm_run(&s_seen, &k_ops, &s_sev);
    node_srv_pol_ble(&s_pol, s_ms, true);
    node_srv_pol_step(&s_pol, s_ms, &s_out);
    (void)nsa_step(&s_ask, &s_pol, s_ms);
    (void)nsg_step(&s_grant, &s_pol, s_ms);
    nsp_pump(&s_pw, &s_pol, s_ms);
    return stop;
}

/** @brief The IOmcu's side of the switch: a pump before each write, and
 *         the write given up as node_srv_link.c's xchg() does. */
static bool pw_write(void *ctx, uint8_t page, uint8_t off, uint8_t n,
                     const uint16_t *regs, node_srv_x_t kind, bool once_only,
                     uint8_t *nack)
{
    (void)ctx;
    (void)n;
    (void)once_only;
    *nack = 0u;
    pump();
    if (!node_srv_pol_keep(&s_pol, &s_out, kind, 0u, 0u)) {
        return false;
    }
    CHECK_EQ(page, LINK_PAGE_POWER);
    if (off == LINK_PW_RAIL) {              /* its OFF; no suite switches it on */
        CHECK_EQ(regs[0], 0u);
        return true;
    }
    if (off == LINK_PW_PORT_CLR) {
        s_ports &= (uint16_t)~regs[0];
        return true;
    }
    CHECK_EQ(off, LINK_PW_PORT_SET);
    s_ports |= regs[0];
    for (unsigned k = 0; k < 9u; ++k) {
        if ((regs[0] & (1u << k)) != 0u) {
            s_port_id[k] = s_on_id;
            s_port_at[k] = s_on_at;
        }
    }
    return true;
}

/** @brief No read: the IOmcu has PORT_SET and PORT_CLR. */
static bool pw_read(void *ctx, uint8_t page, uint8_t n, uint16_t *out,
                    node_srv_x_t kind)
{
    (void)ctx;
    (void)page;
    (void)n;
    (void)out;
    (void)kind;
    return false;
}

static node_srv_pw_why_t pw_gate_now(void *ctx)
{
    (void)ctx;
    return node_srv_pol_power_on(&s_pol, s_ms);
}

static bool pw_yield(void *ctx)
{
    (void)ctx;
    (void)pump();
    return s_out.off || s_pol.off_owed;
}

/** @brief One turn of the `srv` task: a pump, then the all-off writes, the
 *         switch's OFF, the arming frame or the switch's ON. */
static void turn(void)
{
    static const nsp_ops_t k_ops = { NULL, pw_write, pw_read, pw_gate_now, pw_yield };
    uint16_t power[LINK_PW_COUNT_RSN9] = { 0u };
    (void)pump();
    node_srv_pol_answer(&s_pol, s_ms);
    if (s_out.off) {
        s_ports = 0u;
        node_srv_pol_off_done(&s_pol, s_out.off_gen);
        nsp_all_off_done(&s_pw);
    } else if (s_pol.pw_off) {
        (void)nsp_do_off(&s_pw, &k_ops, power);
    } else if (s_out.arm_write) {
        node_srv_pol_arm_done(&s_pol, s_ms, true);
    } else if (s_pw.on_what != 0u) {
        uint16_t supply[LINK_SP_COUNT] = { 0u };
        nsp_do_on(&s_pw, &k_ops, power, supply, s_ms);
    } else {
        node_srv_pol_status(&s_pol, s_ms, 0u);
    }
}

/** @brief A node at 1000ms: board 4 at 4.47 taken, the all-off writes
 *         done, a panel linked and its KEEPALIVE taken. */
static void linked(void)
{
    memset(&s_q, 0, sizeof s_q);
    s_at_send = NULL;
    s_at_take = NULL;
    s_ms = 1000u;
    s_sev = 0u;
    s_ports = 0u;
    CHECK(node_srv_evq_init());
    s_seen = node_srv_evq_marks();
    node_srv_pol_init(&s_pol, s_ms);
    nsa_init(&s_ask);
    nsg_init(&s_grant);
    nsp_init(&s_pw);
    nsp_board(&s_pw, NODE_SRV_IOMCU_BOARD_RSN9, LINK_PW_COUNT_RSN9, 47u);
    node_srv_pol_answer(&s_pol, s_ms);
    CHECK(node_srv_pol_identity(&s_pol, 4u, 47u, NODE_SRV_IOMCU_BOARD_RSN9));
    node_srv_pol_ble(&s_pol, s_ms, true);
    post_ka(false);
    turn();
    turn();
    CHECK(!s_pol.off_owed);
    CHECK_EQ(s_pol.panel, NODE_SRV_LINKED);
}

/** @brief @p linked(), then a STOP taken and its all-off writes done: a
 *         further STOP owes none. */
static void stopped(void)
{
    linked();
    post_stop();
    turn();
    turn();
    CHECK_EQ(s_pol.panel, NODE_SRV_STOPPED);
    CHECK(!s_pol.off_owed);
    s_sev = 0u;
}

/** @brief KEEPALIVEs and turns for @p ms. */
static void run(uint32_t ms)
{
    for (uint32_t t = 0u; t < ms; t += 20u) {
        s_ms += 20u;
        post_ka(false);
        turn();
    }
}

/** @brief @p linked(), then ARMED by the bond's ARM. */
static void armed(void)
{
    linked();
    post_arm();
    run(200u);
    CHECK_EQ(s_pol.arm, NODE_SRV_ARMED);
}

/** @brief The node stands in STOPPED, SAFE, without an edge or a card, and
 *         stays there. */
static void check_stopped(void)
{
    CHECK_EQ(s_pol.panel, NODE_SRV_STOPPED);
    CHECK_EQ(s_pol.arm, NODE_SRV_SAFE);
    CHECK(!s_out.beat);
    CHECK(!s_ask.open);
    run(400u);
    CHECK_EQ(s_pol.panel, NODE_SRV_STOPPED);
    CHECK_EQ(s_pol.arm, NODE_SRV_SAFE);
}

/* ---------------------------------------------------------- the cases */

TEST_CASE(an_arm_before_a_stop_is_dropped_on_a_stopped_node)
{
    stopped();
    post_arm();
    post_stop();
    CHECK(pump());
    CHECK_EQ(s_pol.arm_why, NODE_SRV_ARM_STOP);
    CHECK_EQ(s_sev, RCNODE_SEV_ARM_FAILED);
    check_stopped();
}

TEST_CASE(an_arm_before_a_keepalive_with_the_stop_flag_is_dropped)
{
    /* The flag's own KEEPALIVE finds the queue full. */
    stopped();
    post_arm();
    while (s_q.n < NODE_SRV_EVQ_LEN) {
        post_ka(false);
    }
    post_ka(true);
    CHECK_EQ(s_q.n, NODE_SRV_EVQ_LEN);
    CHECK(pump());
    check_stopped();
}

TEST_CASE(a_card_asked_before_a_stop_does_not_open)
{
    stopped();
    op();
    node_srv_post_accept(k_addr);
    post_stop();
    CHECK(pump());
    CHECK_EQ(s_sev, RCNODE_SEV_ASK_END);
    check_stopped();

    stopped();
    op();
    post_run(RCNODE_RUN_BEGIN);
    post_stop();
    CHECK(pump());
    CHECK_EQ(s_sev, RCNODE_SEV_ARM_FAILED);
    check_stopped();

    stopped();
    op();
    node_srv_post_arm(LINK_ARM_SURFACE, k_addr);
    post_stop();
    CHECK(pump());
    check_stopped();
}

TEST_CASE(a_hold_before_a_stop_arms_nothing)
{
    stopped();
    op();
    node_srv_post_arm(LINK_ARM_SURFACE, k_addr);
    CHECK(!pump());
    CHECK(s_ask.open);
    op();
    node_srv_post_ask_hold(s_ask.seq);
    post_stop();
    CHECK(pump());
    CHECK_EQ(s_pol.arm_why, NODE_SRV_ARM_STOP);
    CHECK_EQ(s_sev, RCNODE_SEV_ARM_FAILED);
    check_stopped();
}

TEST_CASE(an_arm_after_the_stop_keeps_its_rules)
{
    /* On a stopped node the newer of the two arms. */
    stopped();
    post_arm();
    post_stop();
    post_arm();
    const uint32_t second = s_next;
    CHECK(pump());
    CHECK_EQ(s_pol.arm, NODE_SRV_ARM_WAIT);
    CHECK_EQ(s_arm_id, second);
    CHECK_EQ(s_pol.arm_why, 0u);
    run(200u);
    CHECK_EQ(s_pol.arm, NODE_SRV_ARMED);
    /* On a linked one the STOP owes the all-off writes: refused. */
    post_stop();
    post_arm();
    CHECK(pump());
    CHECK_EQ(s_pol.arm_why, NODE_SRV_ARM_OFF_OWED);
    check_stopped();
}

TEST_CASE(a_stop_between_the_flags_and_the_queue_is_taken_first)
{
    stopped();
    post_arm();
    s_at_take = post_stop;
    CHECK(pump());
    CHECK(s_at_take == NULL);
    check_stopped();
}

TEST_CASE(a_stop_between_the_stamp_and_the_queue_is_newer)
{
    /* The screen's or a central's post, cut by a STOP of another task. */
    stopped();
    s_at_send = post_stop;
    post_arm();
    CHECK(s_at_send == NULL);
    CHECK_EQ(s_q.n, 1u);
    CHECK(pump());
    check_stopped();
}

TEST_CASE(a_stop_after_the_last_look_is_the_next_pumps)
{
    /* The ARM is taken, the STOP comes as the pump finds the queue empty. */
    stopped();
    post_arm();
    CHECK(!pump());
    CHECK_EQ(s_pol.arm, NODE_SRV_ARM_WAIT);
    s_at_take = post_stop;
    CHECK(!pump());
    CHECK(pump());
    CHECK(s_pol.off_owed);
    check_stopped();
}

TEST_CASE(a_safe_is_taken_with_the_queue_full)
{
    armed();
    for (unsigned k = 0; k < NODE_SRV_EVQ_LEN; ++k) {
        post_ka(false);
    }
    post_safe();
    CHECK(!pump());
    CHECK_EQ(s_pol.arm, NODE_SRV_SAFE);
    CHECK_EQ(s_pol.panel, NODE_SRV_LINKED);
    run(400u);
    CHECK_EQ(s_pol.arm, NODE_SRV_SAFE);
}

TEST_CASE(a_safe_beats_the_arm_and_the_on_before_it)
{
    linked();
    post_arm();
    post_on(2u);
    post_safe();
    CHECK(!pump());
    CHECK_EQ(s_pol.arm, NODE_SRV_SAFE);
    CHECK(!nsp_busy(&s_pw));
    CHECK_EQ(s_sev, 0u);
    run(400u);
    CHECK_EQ(s_pol.arm, NODE_SRV_SAFE);
    CHECK_EQ(s_ports, 0u);
    /* The screen's own ON as a central's. */
    op();
    node_srv_pol_accept(&s_pol);
    node_srv_post_power(true, NODE_SRV_PW_RAIL);
    post_safe();
    CHECK(!pump());
    CHECK(!nsp_busy(&s_pw));
    CHECK_EQ(s_pw.end.what, NODE_SRV_PW_RAIL);
    CHECK_EQ(s_pw.end.why, NODE_SRV_PW_OFF_OWED);
    /* An ACCEPT: its central waits for no card. */
    op();
    node_srv_post_accept(k_addr);
    post_safe();
    CHECK(!pump());
    CHECK(!s_ask.open);
    CHECK_EQ(s_sev, RCNODE_SEV_ASK_END);
    /* The ARM after a SAFE arms, with no all-off write between. */
    post_safe();
    post_arm();
    run(200u);
    CHECK_EQ(s_pol.arm, NODE_SRV_ARMED);
    /* An ON taken before a SAFE stays: a SAFE switches no port off. */
    post_on(2u);
    run(40u);
    CHECK_EQ(s_ports, 4u);
    post_safe();
    run(40u);
    CHECK_EQ(s_pol.arm, NODE_SRV_SAFE);
    CHECK_EQ(s_ports, 4u);
}

TEST_CASE(a_dropped_on_ends_refused)
{
    linked();
    post_arm();
    run(20u);
    const uint8_t seq = s_pw.end.seq;
    post_on(1u);
    post_safe();
    (void)pump();
    CHECK_EQ(s_pw.end.seq, (uint8_t)(seq + 1u));
    CHECK_EQ(s_pw.end.result, NODE_SRV_PWR_REFUSED);
    CHECK_EQ(s_pw.end.why, NODE_SRV_PW_OFF_OWED);
    post_on(1u);
    post_safe();
    post_stop();
    CHECK(pump());
    CHECK_EQ(s_pw.end.seq, (uint8_t)(seq + 2u));
    CHECK_EQ(s_pw.end.why, NODE_SRV_PW_STOP);
}

TEST_CASE(what_arms_nothing_is_taken_past_a_stop)
{
    stopped();
    op();
    post_run(RCNODE_RUN_END);
    s_grant.on = true;
    post_safe();
    CHECK(!pump());
    CHECK(!s_grant.on);     /* the run's end, and no other rule */
    CHECK_EQ(s_grant.last, NSG_END_RUN);
    s_ms += 100u;
    post_ka(false);
    post_stop();
    CHECK(pump());
    CHECK_EQ(s_pol.ka_ms, s_ms);
}

TEST_CASE(a_dropped_arm_ends_the_grant_and_a_dropped_run_does_not)
{
    linked();
    s_grant.on = true;
    s_grant.roles = LINK_ARM_SURFACE;
    s_pol.card = true;
    op();
    post_run(RCNODE_RUN_BEGIN);
    post_safe();
    (void)pump();
    CHECK_EQ(s_pol.arm, NODE_SRV_SAFE);
    CHECK(s_grant.on);
    post_arm();
    post_safe();
    (void)pump();
    CHECK_EQ(s_pol.arm, NODE_SRV_SAFE);
    CHECK(!s_grant.on);
    CHECK_EQ(s_grant.last, NSG_END_OTHER);
}

TEST_CASE(a_grant_and_its_run_go_through_the_queue_whole)
{
    linked();
    post_grant();
    post_run(RCNODE_RUN_GRANTED);
    srv_ev_t ev;
    CHECK(node_srv_evq_take(&ev));
    CHECK_EQ(ev.kind, EV_GRANT);
    CHECK_EQ(ev.go.run, 7u);
    CHECK_EQ(ev.go.port, 3u);
    CHECK_EQ(ev.go.roles, LINK_ARM_SURFACE);
    CHECK_EQ(ev.go.mv[0], 5000u);
    CHECK_EQ(ev.go.mv[1], 0u);
    CHECK(ev.bonded);
    CHECK_EQ(memcmp(ev.addr, k_addr, 6), 0);
    node_srv_post_accept_bonded(k_addr);
    CHECK(node_srv_evq_take(&ev));
    CHECK_EQ(ev.kind, EV_RUN_GO);
    CHECK_EQ(ev.value, 7u);
    CHECK(ev.bonded);
    CHECK(node_srv_evq_take(&ev));
    CHECK_EQ(ev.kind, EV_ACCEPT);
    CHECK(ev.bonded);
}

/** @brief A board 4 on protocol 4.46 with its pages read: 5.00V set, all off.
 *  @param v Receives it. */
static void board4(node_srv_view_t *v)
{
    memset(v, 0, sizeof *v);
    v->board = NODE_SRV_IOMCU_BOARD_RSN9;
    v->linked = true;
    v->identity[LINK_ID_PROTOCOL_MAJOR] = LINK_PROTOCOL_MAJOR;
    v->identity[LINK_ID_PROTOCOL_MINOR] = LINK_MINOR_RSN9_PASS;
    v->read_rows = ~0u;
    v->power[LINK_PW_RAIL_MV] = 5000u;
}

/* ACCEPT, GRANT and RUN as the pump runs them: free only with the bond at the
 * write, the bond now and APP MODE; short of one, the card. */
TEST_CASE(the_panels_hold_goes_through_the_node_only_as_a_bond_in_app_mode)
{
    static node_srv_view_t v;
    board4(&v);
    static const uint8_t k_ops[] = { RCNODE_OP_SRV_ACCEPT, RCNODE_OP_SRV_GRANT,
                                     RCNODE_OP_SRV_RUN };
    for (unsigned k = 0u; k < 8u; ++k) {
        linked();
        const bool wrote = (k & 1u) != 0u;      /* the write's link */
        const nce_in_t in = { .now = s_ms, .bonded = (k & 2u) != 0u,
                              .app_mode = (k & 4u) != 0u, .gate = NODE_SRV_PW_OK };
        const nce_t c = { &s_grant, &s_ask, &s_pol, &v, &s_pw };
        const bool all = k == 7u;
        s_pol.card = false;                     /* a new link */
        for (unsigned i = 0u; i < 3u; ++i) {
            srv_ev_t ev;
            memset(&ev, 0, sizeof ev);
            ev.kind = k_ops[i] == RCNODE_OP_SRV_ACCEPT ? (uint8_t)EV_ACCEPT
                      : k_ops[i] == RCNODE_OP_SRV_GRANT ? (uint8_t)EV_GRANT
                                                        : (uint8_t)EV_RUN_GO;
            memcpy(ev.addr, k_addr, sizeof ev.addr);
            ev.bonded = wrote;
            ev.value = 7u;
            ev.go.run = 7u;
            ev.go.port = 3u;
            ev.go.roles = LINK_ARM_SURFACE;
            ev.go.mv[0] = 5000u;
            const uint8_t out = nce_event(&c, &ev, &in);
            if (i == 0u) {
                CHECK_EQ(s_pol.card, all);
                CHECK_EQ(s_ask.open, !all);
                s_pol.card = true;              /* held on the node */
            } else if (i == 1u) {
                CHECK_EQ(s_grant.on, all);
            } else {
                CHECK_EQ(out, all ? 0u : RCNODE_SEV_ARM_FAILED);
                CHECK_EQ(s_pol.arm != NODE_SRV_SAFE, all);
            }
        }
    }
}

/* The RUN page comes with the first ON the grant takes, before its output; not
 * with one it refuses. */
TEST_CASE(a_granted_runs_page_comes_with_its_first_on)
{
    static node_srv_view_t v;
    board4(&v);
    linked();
    s_pol.card = true;                      /* accepted on this link */
    s_pol.accepted = true;
    const nce_in_t in = { .now = s_ms, .bonded = true, .app_mode = true,
                          .gate = NODE_SRV_PW_OK };
    const nce_t c = { &s_grant, &s_ask, &s_pol, &v, &s_pw };
    srv_ev_t ev;
    memset(&ev, 0, sizeof ev);
    ev.kind = EV_GRANT;
    memcpy(ev.addr, k_addr, sizeof ev.addr);
    ev.bonded = true;
    ev.go = (nsg_go_t){ .run = 7u, .port = 3u, .roles = LINK_ARM_SURFACE,
                        .mv = { 5000u } };
    (void)nce_event(&c, &ev, &in);
    CHECK(s_grant.on);
    bool next = true;
    ev.kind = EV_PW_ON_BLE;
    ev.value = 0x0008u;                     /* S4 */
    nce_power_on(&c, &ev, s_ms);
    CHECK_EQ(nsg_shown(&s_grant, s_ms, &next), 0u);
    ev.value = 0x0004u;                     /* its own */
    nce_power_on(&c, &ev, s_ms);
    CHECK_EQ(nsg_shown(&s_grant, s_ms, &next), 3u);
    CHECK_EQ(v.power[LINK_PW_PORT_ON], 0u);
}

/* The panel's name stands until the link ends. */
TEST_CASE(the_panels_name_goes_with_the_link)
{
    linked();
    char who[RCNODE_UNAME_MAX + 1u];
    node_srv_post_who("rcbench-1A2B");
    node_srv_evq_who(who);
    CHECK_STR_EQ(who, "rcbench-1A2B");
    node_srv_evq_pwrep_end();
    node_srv_evq_who(who);
    CHECK_STR_EQ(who, "");
}

/* The hold before a STOP is no hold after it: dropped, its number used up.
 * A SAFE after it, a session's, leaves it.  Its run is dropped by both. */
TEST_CASE(a_grant_older_than_a_stop_is_used_up_and_one_before_a_safe_stands)
{
    linked();
    s_grant.used = 0u;
    post_grant();
    post_stop();
    (void)pump();
    CHECK(!s_grant.on);
    CHECK_EQ(s_grant.used, 7u);
    node_srv_mark_t now = node_srv_evq_marks();
    srv_ev_t ev;
    memset(&ev, 0, sizeof ev);
    ev.mark = now;
    ++now.safe;
    ev.kind = EV_GRANT;
    CHECK_EQ(nspm_late(&ev, &now), NSPM_FRESH);
    ev.kind = EV_RUN_GO;
    CHECK_EQ(nspm_late(&ev, &now), NSPM_SAFED);
    ++now.stop;
    CHECK_EQ(nspm_late(&ev, &now), NSPM_STOPPED);
    ev.kind = EV_GRANT;
    CHECK_EQ(nspm_late(&ev, &now), NSPM_STOPPED);
}

/** @brief A pseudo-random number below @p n (xorshift32). */
static uint32_t rnd(uint32_t n)
{
    static uint32_t x = 0x2545F491u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return x % n;
}

/** @brief One random post. */
static void random_post(void)
{
    void (*const halt)(void) = rnd(2u) == 0u ? post_stop : post_safe;
    if (rnd(12u) == 0u) {
        s_at_send = halt;
    }
    switch (rnd(12u)) {
    case 0:  post_stop(); break;
    case 1:  post_safe(); break;
    case 2:  op(); node_srv_post_accept(k_addr); break;
    case 3:  op(); post_run(RCNODE_RUN_BEGIN); break;
    case 4:  op(); node_srv_post_arm(LINK_ARM_SURFACE, k_addr); break;
    case 5:  op(); node_srv_post_ask_hold(s_ask.seq); break;
    case 6:
    case 7:  post_arm(); break;
    case 8:
    case 9:  post_on(rnd(9u)); break;
    case 10: node_srv_post_power_ble(false, (uint16_t)(1u << rnd(9u))); break;
    default: post_ka(rnd(8u) == 0u); break;
    }
    s_at_send = NULL;
}

/** @brief Turns until the queue is empty and nothing is owed, then what
 *         stands ARMED or on came after every STOP, and after every SAFE
 *         that found it not yet taken. */
static void check_nothing_older(void)
{
    s_at_take = NULL;
    do {
        turn();
    } while (s_out.off || s_pol.off_owed);
    if (s_pol.arm != NODE_SRV_SAFE) {
        CHECK(s_arm_id > s_stop_id);
        CHECK(s_arm_id > s_safe_id);
    }
    for (unsigned k = 0; k < 9u; ++k) {
        if ((s_ports & (1u << k)) != 0u) {
            CHECK(s_port_id[k] > s_stop_id);
            CHECK(s_port_id[k] > s_safe_id || s_port_at[k] < s_safe_id);
        }
    }
}

TEST_CASE(random_posts_and_pumps_leave_nothing_older_than_a_stop_or_safe)
{
    uint32_t arms = 0u;
    uint32_t ons = 0u;
    linked();
    s_drops = 0u;
    for (unsigned i = 0; i < 200000u; ++i) {
        for (uint32_t n = rnd(16u) == 0u ? 20u : rnd(4u); n > 0u; --n) {
            random_post();
        }
        if (rnd(4u) == 0u) {
            s_at_take = rnd(2u) == 0u ? post_stop : post_safe;
        }
        if (rnd(3u) == 0u) {
            turn();
        }
        check_nothing_older();
        arms += s_pol.arm == NODE_SRV_ARMED ? 1u : 0u;
        ons += s_ports != 0u ? 1u : 0u;
        /* Quiet spans, so a switch to ARMED ends. */
        if (rnd(8u) == 0u) {
            run(160u);
            check_nothing_older();
        }
        s_ms += rnd(8u);
        post_ka(false);
        s_at_take = NULL;
    }
    CHECK(arms > 1000u);
    CHECK(ons > 1000u);
    CHECK(s_drops > 1000u);
}

TEST_CASE(only_an_off_pressed_on_this_screen_is_counted)
{
    const uint8_t was = node_srv_evq_offs_here();
    (void)node_srv_evq_off_take();
    /* A central's OFF, and the node's own. */
    node_srv_post_power_ble(false, NODE_SRV_PW_RAIL);
    node_srv_post_power(false, 0x0001u);
    CHECK_EQ(node_srv_evq_off_take(), NODE_SRV_PW_RAIL | 0x0001u);
    /* An ON of this screen, and an OFF of nothing. */
    node_srv_post_power(true, 0x0001u);
    node_srv_post_off_here(0u);
    CHECK_EQ(node_srv_evq_off_take(), 0u);
    CHECK_EQ(node_srv_evq_offs_here(), was);
    /* PORT OFF, RAIL OFF and ALL OFF: one each, and the OFF is owed. */
    node_srv_post_off_here(0x0004u);
    CHECK_EQ(node_srv_evq_off_take(), 0x0004u);
    node_srv_post_off_here(NODE_SRV_PW_RAIL);
    CHECK_EQ(node_srv_evq_off_take(), NODE_SRV_PW_RAIL);
    node_srv_post_off_here((uint16_t)(NODE_SRV_PW_RAIL | LINK_PW_PORT_ALL));
    CHECK_EQ(node_srv_evq_off_take(), NODE_SRV_PW_RAIL | LINK_PW_PORT_ALL);
    CHECK_EQ(node_srv_evq_offs_here(), (uint8_t)(was + 3u));
}

/** @brief A STOP pressed on the node, between the pump's two looks. */
static void press_here(void)
{
    node_srv_post_stop_here();
}

/* The node's own STOP is told apart from the panel's, whatever the pump was
 * at: a person on the panel has to answer it.  The panel's after it lifts
 * that, and a STOP of the panel alone sets nothing. */
TEST_CASE(a_stop_pressed_here_is_the_nodes_own)
{
    for (unsigned i = 0u; i < 3u; ++i) {
        linked();
        s_sev = 0u;
        if (i == 0u) {
            press_here();
        } else if (i == 1u) {
            post_ka(false);
            s_at_take = press_here;
        } else {
            node_srv_post_stop();
        }
        turn();
        turn();
        CHECK_EQ(s_pol.panel, NODE_SRV_STOPPED);
        CHECK_EQ(s_pol.stop_here, i != 2u);
        run(200u);                              /* KEEPALIVEs lift nothing */
        CHECK_EQ(s_pol.stop_here, i != 2u);
        node_srv_post_keepalive(true);          /* the panel's own */
        turn();
        CHECK(!s_pol.stop_here);
    }
    /* The look fell between the post's two counts: the STOP is taken, whose
     * it is comes with the next look. */
    linked();
    press_here();
    turn();
    s_pol.stop_here = false;
    --s_seen.here;
    turn();
    CHECK(s_pol.stop_here);
}

/* An ON refused for want of a grant: the reason goes with the link, since the
 * next panel may be one that refuses a power packet with it. */
TEST_CASE(a_refusal_for_a_grant_ends_with_its_link)
{
    static node_srv_view_t view;
    const nce_t core = { &s_grant, &s_ask, &s_pol, &view, &s_pw };
    linked();
    const nsp_end_t was = s_pw.end;
    s_pw.end = (nsp_end_t){ 7u, NODE_SRV_PWR_REFUSED, NODE_SRV_PW_GRANT, 0u,
                            NODE_SRV_PW_RAIL };
    for (unsigned up = 2u; up-- > 0u;) {
        node_srv_pol_ble(&s_pol, s_ms, up != 0u);
        (void)nce_step(&core, s_ms, &s_out);
        CHECK_EQ(s_pw.end.why, up != 0u ? NODE_SRV_PW_GRANT
                                        : NODE_SRV_PW_NO_PANEL);
        CHECK_EQ(s_pw.end.seq, 7u);             /* no new end */
    }
    s_pw.end = was;
}

static void press_rail_off(void)
{
    node_srv_post_off_here(NODE_SRV_PW_RAIL);
}

/* RAIL OFF as the pump takes the ON that waited before it, or after a port's
 * ON was taken and before it went out: neither goes out, and a central's next
 * one only 2500ms after the press. */
TEST_CASE(an_on_in_the_queue_does_not_pass_an_off_pressed_here)
{
    linked();
    post_arm();
    run(200u);
    CHECK_EQ(s_pol.arm, NODE_SRV_ARMED);
    for (unsigned i = 0u; i < 2u; ++i) {
        post_on(2u);
        if (i == 0u) {
            s_at_take = press_rail_off;
        } else {
            CHECK(!pump());
            CHECK(nsp_busy(&s_pw));
            press_rail_off();
        }
        CHECK(!pump());
        CHECK(!nsp_busy(&s_pw));
        CHECK_EQ(s_pw.end.what, 1u << 2);
        CHECK_EQ(s_pw.end.why, NODE_SRV_PW_OFF_OWED);
        run(2400u);
        CHECK_EQ(s_pol.arm, NODE_SRV_ARMED);    /* no STOP, no SAFE */
        post_on(2u);
        run(40u);
        CHECK_EQ(s_ports, 0u);
        run(100u);
        post_on(2u);
        run(40u);
        CHECK_EQ(s_ports, 4u);
        node_srv_post_power_ble(false, 1u << 2);
        run(40u);
        CHECK_EQ(s_ports, 0u);
    }
}

/** @brief node_srv_card_ev.c's answer to one event of the central k_addr. */
static uint8_t card_event(uint8_t kind, uint16_t value, bool bonded, bool app)
{
    static const node_srv_view_t view;
    const nce_t c = { &s_grant, &s_ask, &s_pol, &view, &s_pw };
    const nce_in_t in = { s_ms, bonded, app, NODE_SRV_PW_OK };
    srv_ev_t ev;
    memset(&ev, 0, sizeof ev);
    ev.kind = kind;
    ev.value = value;
    ev.bonded = bonded;
    memcpy(ev.addr, k_addr, sizeof ev.addr);
    return nce_event(&c, &ev, &in);
}

TEST_CASE(a_card_ends_with_its_own_hold_or_release_only)
{
    /* No bond: the card, and nothing arms before its hold. */
    linked();
    CHECK_EQ(card_event(EV_ARM, LINK_ARM_SURFACE, false, true), 0u);
    CHECK(s_ask.open);
    CHECK_EQ(s_pol.arm, NODE_SRV_SAFE);
    const uint8_t seq = s_ask.seq;
    CHECK_EQ(card_event(EV_ASK_RELEASE, (uint8_t)(seq + 1u), false, true), 0u);
    CHECK(s_ask.open);
    CHECK_EQ(card_event(EV_ASK_RELEASE, seq, false, true), RCNODE_SEV_ASK_END);
    CHECK(!s_ask.open);
    /* A hold on the card that went arms nothing, and says so. */
    CHECK_EQ(card_event(EV_ASK_HOLD, seq, false, true),
             RCNODE_SEV_ASK_END | RCNODE_SEV_ARM_FAILED);
    CHECK_EQ(s_pol.arm, NODE_SRV_SAFE);
    /* The hold on the open card arms. */
    CHECK_EQ(card_event(EV_ARM, LINK_ARM_SURFACE, true, false), 0u);
    CHECK(s_ask.open);
    CHECK_EQ(card_event(EV_ASK_HOLD, s_ask.seq, true, false), 0u);
    CHECK_EQ(s_pol.arm, NODE_SRV_ARM_WAIT);
}

TEST_CASE(an_arm_without_the_card_needs_the_bond_and_app_mode_now)
{
    linked();
    CHECK_EQ(card_event(EV_ARM, LINK_ARM_SURFACE, true, true), 0u);
    CHECK(!s_ask.open);
    CHECK_EQ(s_pol.arm, NODE_SRV_ARM_WAIT);
    /* While a STOP owes the all-off writes: refused, and told. */
    linked();
    post_stop();
    CHECK(pump());
    CHECK_EQ(card_event(EV_ARM, LINK_ARM_SURFACE, true, true),
             RCNODE_SEV_ARM_FAILED);
    CHECK_EQ(s_pol.arm, NODE_SRV_SAFE);
}

TEST_CASE(a_run_opens_the_card_and_its_hold_grants_the_run)
{
    linked();
    CHECK_EQ(card_event(EV_RUN, LINK_ARM_SURFACE, false, false), 0u);
    CHECK(s_ask.open);
    CHECK(!s_grant.on);
    CHECK_EQ(card_event(EV_ASK_HOLD, s_ask.seq, false, false), 0u);
    CHECK(s_grant.on);
    /* The grant's next ARM takes no card; one of a stopped node fails. */
    run(200u);
    node_srv_pol_safe(&s_pol);
    CHECK_EQ(card_event(EV_RUN, LINK_ARM_SURFACE, false, false), 0u);
    CHECK(!s_ask.open);
    CHECK_EQ(s_pol.arm, NODE_SRV_ARM_WAIT);
    CHECK_EQ(card_event(EV_RUN_END, 0u, false, false), 0u);
    CHECK(!s_grant.on);
}

int main(void)
{
    RUN(an_on_in_the_queue_does_not_pass_an_off_pressed_here);
    RUN(a_refusal_for_a_grant_ends_with_its_link);
    RUN(a_stop_pressed_here_is_the_nodes_own);
    RUN(an_arm_before_a_stop_is_dropped_on_a_stopped_node);
    RUN(an_arm_before_a_keepalive_with_the_stop_flag_is_dropped);
    RUN(a_card_asked_before_a_stop_does_not_open);
    RUN(a_hold_before_a_stop_arms_nothing);
    RUN(an_arm_after_the_stop_keeps_its_rules);
    RUN(a_stop_between_the_flags_and_the_queue_is_taken_first);
    RUN(a_stop_between_the_stamp_and_the_queue_is_newer);
    RUN(a_stop_after_the_last_look_is_the_next_pumps);
    RUN(a_safe_is_taken_with_the_queue_full);
    RUN(a_safe_beats_the_arm_and_the_on_before_it);
    RUN(a_dropped_on_ends_refused);
    RUN(what_arms_nothing_is_taken_past_a_stop);
    RUN(a_dropped_arm_ends_the_grant_and_a_dropped_run_does_not);
    RUN(a_grant_and_its_run_go_through_the_queue_whole);
    RUN(the_panels_hold_goes_through_the_node_only_as_a_bond_in_app_mode);
    RUN(a_granted_runs_page_comes_with_its_first_on);
    RUN(the_panels_name_goes_with_the_link);
    RUN(a_grant_older_than_a_stop_is_used_up_and_one_before_a_safe_stands);
    RUN(random_posts_and_pumps_leave_nothing_older_than_a_stop_or_safe);
    RUN(only_an_off_pressed_on_this_screen_is_counted);
    RUN(a_card_ends_with_its_own_hold_or_release_only);
    RUN(an_arm_without_the_card_needs_the_bond_and_app_mode_now);
    RUN(a_run_opens_the_card_and_its_hold_grants_the_run);
    return test_summary("node_srv_pump");
}
