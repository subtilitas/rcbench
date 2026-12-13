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
#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "link_pages.h"

static QueueHandle_t s_evq;        /**< srv_ev_t */
static atomic_bool   s_stop_req;   /**< a STOP waits for the pump */
static atomic_uint   s_pw_off_req; /**< the screen's OFFs posted: NODE_SRV_PW_RAIL, port bits */
static atomic_bool   s_pw_rep;     /**< RCNODE_OP_SRV_PWREP on this link: RCNODE_T_SRV_PW goes too */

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

bool node_srv_evq_stop_take(void)
{
    return atomic_exchange(&s_stop_req, false);
}

unsigned node_srv_evq_off_take(void)
{
    return atomic_exchange(&s_pw_off_req, 0u);
}

bool node_srv_evq_pwrep(void)
{
    return atomic_load(&s_pw_rep);
}

void node_srv_evq_pwrep_end(void)
{
    atomic_store(&s_pw_rep, false);
}

/**
 * @brief Queue an operation for the pump.
 * @param kind  EV_*.
 * @param value Its value.
 * @param addr  EV_ARM, EV_ACCEPT, EV_RUN: the central's address; NULL gives zeros.
 */
static void post_addr(uint8_t kind, uint16_t value, const uint8_t addr[6])
{
    if (s_evq == NULL) {
        return;
    }
    srv_ev_t ev;
    memset(&ev, 0, sizeof ev);
    ev.kind = kind;
    ev.value = value;
    ev.ms = now_ms();
    if (addr != NULL) {
        memcpy(ev.addr, addr, sizeof ev.addr);
    }
    if (xQueueSend(s_evq, &ev, 0) != pdTRUE) {
        ESP_LOGW(NODE_TAG, "srv: operation %u dropped, queue full", (unsigned)kind);
    }
}

/**
 * @brief Post an operation without an address.
 * @param kind  EV_*.
 * @param value Its value.
 */
static void post(uint8_t kind, uint16_t value)
{
    post_addr(kind, value, NULL);
}

void node_srv_post_keepalive(bool stop)
{
    if (stop) {
        atomic_store(&s_stop_req, true);
    }
    post(EV_KA, stop ? 1u : 0u);
}

void node_srv_post_stop(void)
{
    atomic_store(&s_stop_req, true);
}

void node_srv_post_arm(uint16_t roles, const uint8_t addr[6])
{
    post_addr(EV_ARM, roles, addr);
}

void node_srv_post_accept(const uint8_t addr[6])
{
    post_addr(EV_ACCEPT, 0u, addr);
}

void node_srv_post_run(bool begin, uint16_t roles, const uint8_t addr[6])
{
    post_addr(begin ? EV_RUN : EV_RUN_END, roles, addr);
}

void node_srv_post_ask_hold(uint8_t seq)
{
    post(EV_ASK_HOLD, seq);
}

void node_srv_post_ask_release(uint8_t seq)
{
    post(EV_ASK_RELEASE, seq);
}

void node_srv_post_safe(void)
{
    post(EV_SAFE, 0u);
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
