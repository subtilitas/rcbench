/**
 * @file node_srv_evq.c
 * @brief The panel's operations on their way to the `srv` task's pump
 *        (node_srv_evq.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"
#include "node_srv.h"
#include "node_srv_evq.h"

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "link_pages_power.h"

static QueueHandle_t s_evq;        /**< srv_ev_t */
static atomic_uint   s_stops;      /**< STOPs posted */
static atomic_uint   s_here;       /**< of them, pressed on the node */
static atomic_uint   s_safes;      /**< SAFEs posted */
static atomic_uint   s_pw_off_req; /**< the screen's OFFs posted: NODE_SRV_PW_RAIL, port bits */
static atomic_uint   s_offs_here;  /**< OFFs pressed on this screen, counted */
static atomic_uint   s_off_what;   /**< what they named since node_srv_evq_off_here_take() */
static atomic_uint   s_off_ms;     /**< when the last one was pressed */
static atomic_bool   s_pw_rep;     /**< RCNODE_OP_SRV_PWREP on this link: RCNODE_T_SRV_PW goes too */
static portMUX_TYPE s_who_mux = portMUX_INITIALIZER_UNLOCKED; /**< s_who */
static char s_who[RCNODE_UNAME_MAX + 1u]; /**< the linked panel's name */

/** @brief The ms clock.  @return ms since the start, wrapping. */
static uint32_t now_ms(void)
{
    return (uint32_t)(node_us() / 1000u);
}

bool node_srv_evq_init(void)
{
    s_evq = xQueueCreate(NODE_SRV_EVQ_LEN, sizeof(srv_ev_t));
    return s_evq != NULL;
}

bool node_srv_evq_take(srv_ev_t *ev)
{
    return s_evq != NULL && xQueueReceive(s_evq, ev, 0) == pdTRUE;
}

node_srv_mark_t node_srv_evq_marks(void)
{
    /* First: a STOP of the node's counts as one before it counts as its own. */
    const uint32_t here = atomic_load(&s_here);
    const node_srv_mark_t m = { atomic_load(&s_stops), atomic_load(&s_safes), here,
                                atomic_load(&s_offs_here) };
    return m;
}

unsigned node_srv_evq_off_take(void)
{
    return atomic_exchange(&s_pw_off_req, 0u);
}

uint16_t node_srv_evq_off_here_take(uint32_t *at_ms)
{
    const uint16_t what = (uint16_t)atomic_exchange(&s_off_what, 0u);
    *at_ms = (uint32_t)atomic_load(&s_off_ms);
    return what;
}

uint8_t node_srv_evq_offs_here(void)
{
    return (uint8_t)atomic_load(&s_offs_here);
}

bool node_srv_evq_pwrep(void)
{
    return atomic_load(&s_pw_rep);
}

void node_srv_evq_pwrep_end(void)
{
    atomic_store(&s_pw_rep, false);
    taskENTER_CRITICAL(&s_who_mux);
    s_who[0] = '\0';
    taskEXIT_CRITICAL(&s_who_mux);
}

void node_srv_post_who(const char *name)
{
    char who[RCNODE_UNAME_MAX + 1u];
    (void)snprintf(who, sizeof who, "%s", name);
    taskENTER_CRITICAL(&s_who_mux);
    memcpy(s_who, who, sizeof s_who);
    taskEXIT_CRITICAL(&s_who_mux);
}

void node_srv_evq_who(char out[RCNODE_UNAME_MAX + 1u])
{
    taskENTER_CRITICAL(&s_who_mux);
    memcpy(out, s_who, sizeof s_who);
    taskEXIT_CRITICAL(&s_who_mux);
}

/**
 * @brief Queue an operation for the pump, its stamps set here.
 * @param ev The operation, its kind, value, address, bond and grant set.
 */
static void post_ev(srv_ev_t *ev)
{
    if (s_evq == NULL) {
        return;
    }
    ev->ms = now_ms();
    /* Before the queue: a STOP between the two makes the operation older. */
    ev->mark = node_srv_evq_marks();
    if (xQueueSend(s_evq, ev, 0) != pdTRUE) {
        ESP_LOGW(NODE_TAG, "srv: operation %u dropped, queue full", (unsigned)ev->kind);
    }
}

/**
 * @brief Queue an operation for the pump.
 * @param kind  EV_*.
 * @param value Its value.
 * @param addr  EV_ARM, EV_ACCEPT, EV_RUN: the central's address; NULL gives zeros.
 * @param bonded EV_ARM: the writing link is a bond.
 */
static void post_addr(uint8_t kind, uint16_t value, const uint8_t addr[6],
                      bool bonded)
{
    srv_ev_t ev;
    memset(&ev, 0, sizeof ev);
    ev.kind = kind;
    ev.value = value;
    ev.bonded = bonded;
    if (addr != NULL) {
        memcpy(ev.addr, addr, sizeof ev.addr);
    }
    post_ev(&ev);
}

/**
 * @brief Post an operation without an address.
 * @param kind  EV_*.
 * @param value Its value.
 */
static void post(uint8_t kind, uint16_t value)
{
    post_addr(kind, value, NULL, false);
}

void node_srv_post_keepalive(bool stop)
{
    if (stop) {
        node_srv_post_stop();
    }
    post(EV_KA, stop ? 1u : 0u);
}

void node_srv_post_stop(void)
{
    (void)atomic_fetch_add(&s_stops, 1u);
}

void node_srv_post_stop_here(void)
{
    (void)atomic_fetch_add(&s_stops, 1u);
    (void)atomic_fetch_add(&s_here, 1u);
}

void node_srv_post_arm(uint16_t roles, const uint8_t addr[6])
{
    post_addr(EV_ARM, roles, addr, false);
}

void node_srv_post_arm_bonded(uint16_t roles, const uint8_t addr[6])
{
    post_addr(EV_ARM, roles, addr, true);
}

void node_srv_post_accept(const uint8_t addr[6])
{
    post_addr(EV_ACCEPT, 0u, addr, false);
}

void node_srv_post_accept_bonded(const uint8_t addr[6])
{
    post_addr(EV_ACCEPT, 0u, addr, true);
}

/** @brief RCNODE_OP_SRV_RUN or _GRANT into the queue.  @param c It.
 *  @param addr The central.  @param bonded Its link is a bond. */
static void post_run(const rcnode_ctl_t *c, const uint8_t addr[6], bool bonded)
{
    srv_ev_t ev;
    memset(&ev, 0, sizeof ev);
    ev.bonded = bonded;
    if (addr != NULL) {
        memcpy(ev.addr, addr, sizeof ev.addr);
    }
    if (c->op == RCNODE_OP_SRV_GRANT) {
        ev.kind = EV_GRANT;
        ev.go.run = c->run;
        ev.go.roles = c->arm;
        ev.go.port = c->run_port;
        memcpy(ev.go.mv, c->run_mv, sizeof ev.go.mv);
    } else if (c->run_on == RCNODE_RUN_GRANTED) {
        ev.kind = EV_RUN_GO;
        ev.value = c->run;
    } else {
        ev.kind = c->run_on == RCNODE_RUN_BEGIN ? EV_RUN : EV_RUN_END;
        ev.value = c->run_on == RCNODE_RUN_NEXT ? 1u : c->arm;
    }
    post_ev(&ev);
}

void node_srv_post_run(const rcnode_ctl_t *c, const uint8_t addr[6])
{
    post_run(c, addr, false);
}

void node_srv_post_run_bonded(const rcnode_ctl_t *c, const uint8_t addr[6])
{
    post_run(c, addr, true);
}

void node_srv_post_ask_hold(uint8_t seq)
{
    post(EV_ASK_HOLD, seq);
}

void node_srv_post_ask_release(uint8_t seq)
{
    post(EV_ASK_RELEASE, seq);
}

void node_srv_post_restart(void)
{
    post(EV_RESTART, 0u);
}

void node_srv_post_safe(void)
{
    /* As the STOP: no queue that could be full in between. */
    (void)atomic_fetch_add(&s_safes, 1u);
}

void node_srv_post_pwrep(void)
{
    atomic_store(&s_pw_rep, true);
}

void node_srv_post_power_ble(bool on, uint16_t what)
{
    const uint16_t w = (uint16_t)(what & (NODE_SRV_PW_RAIL | LINK_PW_PORT_ALL));
    if (w != 0u && on) {
        post(EV_PW_ON_BLE, w);
        return;
    }
    node_srv_post_power(on, what);
}

void node_srv_post_power(bool on, uint16_t what)
{
    const uint16_t w = (uint16_t)(what & (NODE_SRV_PW_RAIL | LINK_PW_PORT_ALL));
    if (w == 0u) {
        return;
    }
    if (on) {
        post(EV_PW_ON, w);
    } else {
        /* As the STOP: no queue that could be full in between. */
        (void)atomic_fetch_or(&s_pw_off_req, (unsigned)w);
    }
}

void node_srv_post_off_here(uint16_t what)
{
    if ((what & (NODE_SRV_PW_RAIL | LINK_PW_PORT_ALL)) == 0u) {
        return;
    }
    /* The count last: whoever sees it move finds what was pressed and when. */
    node_srv_post_power(false, what);
    atomic_store(&s_off_ms, now_ms());
    (void)atomic_fetch_or(&s_off_what, (unsigned)what);
    (void)atomic_fetch_add(&s_offs_here, 1u);
}
