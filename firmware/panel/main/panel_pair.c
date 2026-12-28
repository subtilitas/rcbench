/**
 * @file
 * @brief The bench's one state across the local IOmcu and the servo node
 *        on the panel (panel_pair.h).
 *
 * Two hand-overs, each under its own lock: the node's frame and the asks
 * of other callers from the `blec` task to the control task, and the
 * pair's writes from the control task to the `blec` task, batched in
 * their order (bench_pair_merge()).  The pair itself is the control
 * task's alone.
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_pair.h"

#include <stdatomic.h>
#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"

#include "arming.h"
#include "bench_pair.h"
#include "outputs.h"
#include "panel.h"
#include "panel_band.h"
#include "panel_bench.h"
#include "panel_cmd.h"
#include "panel_rio_prog.h"
#include "panel_services.h"
#include "panel_srv.h"
#include "srv_accept.h"
#include "srv_pair.h"
#include "ui_screen.h"
#include "ui_text.h"

/** @brief The console lines' tag. */
static const char *TAG = "pair";

_Static_assert(UI_NODE_NONE == PAIR_CHIP_NONE
               && UI_NODE_CONFIRM == PAIR_CHIP_CONFIRM
               && UI_NODE_ARMED == PAIR_CHIP_NODE
               && UI_NODE_LOST == PAIR_CHIP_LOST
               && UI_NODE_RAIL == PAIR_CHIP_RAIL
               && UI_NODE_PORT == PAIR_CHIP_PORT,
               "the band's node values are the pair's chips");

static portMUX_TYPE  s_mux = portMUX_INITIALIZER_UNLOCKED; /**< guards the hand-overs */
static pair_node_t   s_node;      /**< the node, written by `blec` */
static bool          s_have;      /**< s_node holds a frame's view */
static pair_act_t    s_todo;      /**< the pair's writes, for `blec` */
static atomic_uint   s_ask_arm;    /**< ARMs other callers asked, counted */
static atomic_uint   s_ask_safe;   /**< SAFEs other callers asked, counted */
static atomic_uint   s_ask_accept; /**< ACCEPTs other callers asked, counted */
static atomic_bool   s_acc_again;  /**< a person asks for the need's card anew */
static atomic_bool   s_node_live;  /**< srv_pair_node_live(), control task */
static atomic_bool   s_tun_need;   /**< a screen needs the tunnel, frame task */
static srv_accept_t  s_acc;        /**< the panel's own ACCEPT ask, control task */
static atomic_uint   s_ask_need;   /**< the last ARM's roles, bit 16 board 4 */
static srv_pair_seen_t s_seen;    /**< `blec`'s own: the controller's asks */

static bench_pair_t  s_pair;      /**< the pair, the control task's own */
static unsigned      s_arm_seen;   /**< asks taken, control task */
static unsigned      s_safe_seen;  /**< asks taken, control task */
static unsigned      s_accept_seen; /**< asks taken, control task */
static atomic_uint   s_seq;       /**< the stops and errors, from the pump */
static atomic_bool   s_seq_known; /**< s_seq was set */
static atomic_uint   s_lost;      /**< the controller's errors, from the pump */
static unsigned      s_lost_seen; /**< of them taken, control task */
static atomic_uint   s_errors;    /**< the pair's errors */
static uint32_t      s_err_told;  /**< the errors panel_pair_alert() named */
static atomic_uint   s_chip;      /**< UI_NODE_* for the frame task */
static atomic_uint   s_waits;     /**< pair_waits_t for the frame task */
static atomic_bool   s_loud;      /**< not bench_pair_quiet() */
static uint32_t      s_run_ask;   /**< a MOTOR & ESC run's stamp while its
                                       ARM waits, 0 none; control task */
static atomic_bool   s_run;       /**< the pair holds such a run */

void panel_pair_blec(srv_node_t *c, uint32_t now)
{
    srv_pair_asks_t asks;
    srv_pair_take(c, &s_seen, &asks);
    if (asks.arm) {
        /* Its roles and board before its count: the pair reads them with
         * it (srv_pair_ask_need()). */
        atomic_store(&s_ask_need, (unsigned)asks.arm_roles
                                      | (asks.board4 ? 0x10000u : 0u));
        atomic_fetch_add(&s_ask_arm, 1u);
    }
    if (asks.safe) {
        atomic_fetch_add(&s_ask_safe, 1u);
    }
    if (asks.accept) {
        atomic_fetch_add(&s_ask_accept, 1u);
    }
    pair_act_t act;
    taskENTER_CRITICAL(&s_mux);
    act = s_todo;
    memset(&s_todo, 0, sizeof(s_todo));
    taskEXIT_CRITICAL(&s_mux);
    srv_pair_own(c, &s_seen, &act, asks.safe, now);
    panel_band_node(c, now);
    pair_node_t n;
    srv_pair_node(c, now, &n);
    taskENTER_CRITICAL(&s_mux);
    n.events |= s_have ? s_node.events : 0u;
    s_node = n;
    s_have = true;
    taskEXIT_CRITICAL(&s_mux);
}

/**
 * @brief The node, and the events since the last take.
 * @param take Take the events: false leaves them for the pass.
 * @param out  Receives the view.
 */
static void node_now(bool take, pair_node_t *out)
{
    taskENTER_CRITICAL(&s_mux);
    if (s_have) {
        *out = s_node;
        if (take) {
            s_node.events = 0u;
        }
    } else {
        memset(out, 0, sizeof(*out));
        out->win_age_ms = UINT32_MAX;
        out->pw_state = PAIR_PW_STATE_NONE;
    }
    taskEXIT_CRITICAL(&s_mux);
    if (!take) {
        out->events = 0u;
    }
}

/**
 * @brief The local bench now.
 * @param now The clock, ms.  @param out Receives it.
 */
static void local_now(uint32_t now, pair_local_t *out)
{
    out->armed = outputs_armed(&s_out);
    out->arming = s_arm.arming;
    out->stopped = arming_stopped(&s_arm) || arming_touch_dead(&s_arm, now);
    out->latched = arming_stopped(&s_arm);
    out->stops = atomic_load(&s_seq_known) ? (uint32_t)atomic_load(&s_seq)
                                           : arming_stop_count(&s_arm);
}

/**
 * @brief Do what the pair asks: its writes to `blec`, its local acts, its
 *        refusal's line, its error counted.
 * @param act The actions.
 * @param now The clock, ms.
 */
static void apply(const pair_act_t *act, uint32_t now)
{
    if (act->srv_safe || act->power_off || act->srv_arm || act->srv_accept
        || act->power_on) {
        taskENTER_CRITICAL(&s_mux);
        bench_pair_merge(&s_todo, act);
        taskEXIT_CRITICAL(&s_mux);
    }
    if (act->local_disarm) {
        atomic_store(&s_disarm_request, true);
    }
    if (act->local_arm && s_run_ask != 0u) {
        /* A MOTOR & ESC run on the node: its screen's stamp goes along. */
        arming_request_arm_ask(&s_arm, now, act->local_roles, s_run_ask);
        s_run_ask = 0u;
    } else if (act->local_arm) {
        arming_request_arm_roles(&s_arm, now, act->local_roles);
    }
    if (act->refused && s_run_ask != 0u) {
        arming_refuse_ask(&s_arm, s_run_ask);
        s_run_ask = 0u;
    }
    if (act->refused) {
        const ui_text_id_t t = srv_pair_why_text_arm(s_pair.why, s_pair.why_arm);
        ESP_LOGW(TAG, "not taken: reason %d, node arm_why %u", (int)s_pair.why,
                 (unsigned)s_pair.why_arm);
        if (t != TX_COUNT) {
            control_alert(ui_tr(t));
        }
    }
    if (act->error) {
        ESP_LOGW(TAG, "error %d, node arm_why %u", (int)s_pair.err,
                 (unsigned)s_pair.err_why);
        atomic_store(&s_errors, bench_pair_errors(&s_pair));
    }
}

void panel_pair_service(void)
{
    const uint32_t now = now_ms();
    pair_local_t l;
    pair_node_t n;
    pair_act_t act;
    local_now(now, &l);
    node_now(true, &n);
    const unsigned lost = atomic_load(&s_lost);
    if (lost != s_lost_seen) {
        s_lost_seen = lost;
        bench_pair_lost(&s_pair, now);
    }
    /* SETUP > WIRELESS's and the SERVO NODE screen's ARM is ARM NODE: every
     * role, board 3 or 4.  The SERVO screen's run on a node port asks
     * SURFACE on board 4 (srv_pair_ask_need()).  No local arm, no power. */
    const unsigned arm = atomic_load(&s_ask_arm);
    if (arm != s_arm_seen) {
        s_arm_seen = arm;
        const unsigned v = atomic_load(&s_ask_need);
        const srv_pair_asks_t asked = {
            .arm = true,
            .arm_roles = (uint16_t)(v & 0xFFFFu),
            .board4 = (v & 0x10000u) != 0u,
        };
        pair_need_t need;
        srv_pair_ask_need(&asked, &need);
        if (s_prog_taken || panel_rio_prog_held()) {
            /* Programming a servo and an armed bench are exclusive, a node
             * port's session as a local one (panel_arm.c): no card. */
            control_alert(s_prog_taken && panel_esc_taken()
                              ? TR(ALERT_ARM_ESC) : TR(ALERT_ARM_PROG));
        } else {
            (void)bench_pair_arm(&s_pair, &need, &l, &n, now, &act);
            apply(&act, now);
        }
    }
    const unsigned safe = atomic_load(&s_ask_safe);
    if (safe != s_safe_seen) {
        s_safe_seen = safe;
        bench_pair_disarm(&s_pair, &l, &n, now, &act);
        apply(&act, now);
    }
    const unsigned accept = atomic_load(&s_ask_accept);
    if (accept != s_accept_seen) {
        s_accept_seen = accept;
        (void)bench_pair_accept(&s_pair, &l, &n, now, &act);
        apply(&act, now);
    }
    /* A screen that needs the tunnel: the node's ACCEPT card, once a need,
     * never while anything is ARMED or a card waits (srv_accept.h). */
    if (atomic_exchange(&s_acc_again, false)) {
        srv_accept_again(&s_acc);
    }
    if (srv_accept_step(&s_acc, atomic_load(&s_tun_need), &n, &l,
                        s_pair.st == PAIR_IDLE)) {
        ESP_LOGI(TAG, "ACCEPT asked for the page tunnel");
        (void)bench_pair_accept(&s_pair, &l, &n, now, &act);
        apply(&act, now);
    }
    bench_pair_step(&s_pair, &l, &n, now, &act);
    apply(&act, now);
    if (bench_pair_state(&s_pair) == PAIR_IDLE) {
        /* A wait that ended without a refusal (a stop, a DISARM): the
         * screen's own stop answered it. */
        s_run_ask = 0u;
        atomic_store(&s_run, false);
    }
    atomic_store(&s_node_live, srv_pair_node_live(&n, (uint8_t)s_pair.st));
    atomic_store(&s_chip, (unsigned)bench_pair_chip(&s_pair, &l, &n));
    atomic_store(&s_waits, (unsigned)bench_pair_waits(&s_pair, &l, &n));
    atomic_store(&s_loud, !bench_pair_quiet(&s_pair, &l, &n));
}

pair_why_t panel_pair_arm_run(const pair_need_t *need, uint32_t ask)
{
    const uint32_t now = now_ms();
    pair_local_t l;
    pair_node_t n;
    pair_act_t act;
    local_now(now, &l);
    node_now(false, &n);
    s_run_ask = ask;
    const pair_why_t why = bench_pair_arm(&s_pair, need, &l, &n, now, &act);
    apply(&act, now);
    /* Now, not at the next pass: panel_pair_node_live() names the ARM under
     * way before the control task counts it taken (arms_taken_publish()). */
    atomic_store(&s_node_live, srv_pair_node_live(&n, (uint8_t)s_pair.st));
    atomic_store(&s_run, why == PAIR_OK || why == PAIR_WAITING
                         || atomic_load(&s_run));
    return why;
}

pair_state_t panel_pair_run_state(void)
{
    return atomic_load(&s_run) ? bench_pair_state(&s_pair) : PAIR_IDLE;
}

bool panel_pair_node_live(void)
{
    return atomic_load(&s_node_live);
}

void panel_pair_set_tun_need(bool need)
{
    atomic_store(&s_tun_need, need);
}

void panel_pair_accept_again(void)
{
    atomic_store(&s_acc_again, true);
}

void panel_pair_local_disarm(void)
{
    const uint32_t now = now_ms();
    pair_local_t l;
    pair_node_t n;
    local_now(now, &l);
    if (!bench_pair_local_safe(&s_pair, &l)) {
        return;
    }
    node_now(false, &n);
    pair_act_t act;
    bench_pair_disarm(&s_pair, &l, &n, now, &act);
    act.local_disarm = false;   /* the caller disarms */
    apply(&act, now);
}

void panel_pair_seq(uint32_t stop_seq, uint32_t lost)
{
    atomic_store(&s_seq, stop_seq);
    atomic_store(&s_seq_known, true);
    atomic_store(&s_lost, lost);
}

uint32_t panel_pair_errors(void)
{
    return (uint32_t)atomic_load(&s_errors);
}

const char *panel_pair_alert(void)
{
    /* Asked every time, so the tunnel's count it keeps stays current. */
    const char *node = panel_srv_alert();
    const uint32_t e = panel_pair_errors();
    if (e != s_err_told) {
        s_err_told = e;
        return ui_tr(srv_pair_err_text_why(s_pair.err, s_pair.err_why));
    }
    return node;
}

uint8_t panel_pair_chip(void)
{
    return (uint8_t)atomic_load(&s_chip);
}

uint8_t panel_pair_waits(void)
{
    return (uint8_t)atomic_load(&s_waits);
}

bool panel_pair_quiet(void)
{
    return !atomic_load(&s_loud);
}
