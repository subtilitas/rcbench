/**
 * @file panel_rio_prog.c
 * @brief The servo programmers on the servo node's ports, on the panel
 *        (panel_rio_prog.h).
 *
 * The service runs every pass of the `rio` task (10ms): the commands the
 * control task queued, one pass of the node half (rio_prog_pass()), and
 * the publication under a lock.  Its exchanges block the task for a tunnel
 * job each, 30 to 100ms over the radio.
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_rio_prog.h"

#include <stdatomic.h>
#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "panel_rio.h"

/** @brief The console lines' tag. */
static const char *TAG = "rprog";

/** @brief Commands waiting at most. */
#define RPROG_Q_LEN 4

/** @brief One command for the node half. */
typedef struct {
    bool hitec;              /**< the HITEC model's, else the KST model's */
    bool busy;               /**< answer it BUSY, carry nothing out */
    union {
        kst_prog_cmd_t   k;  /**< the KST command */
        hitec_prog_cmd_t h;  /**< the HITEC command */
    } u;                     /**< the command */
} rprog_msg_t;

static rio_prog_t     s_rp;      /**< the node half, `rio`'s own */
static QueueHandle_t  s_q;       /**< control task -> `rio` */
static portMUX_TYPE   s_mux = portMUX_INITIALIZER_UNLOCKED; /**< guards s_pub */
static rio_prog_pub_t s_pub;     /**< the publication */
static rio_prog_pub_t s_next;    /**< `rio`'s publication before it goes */
static rprog_msg_t    s_msg;     /**< `rio`'s command taken, off its stack */
static atomic_uint    s_k;       /**< the target's node port */
static atomic_uint    s_board;   /**< the node IOmcu's board */
static atomic_bool    s_node_armed; /**< the node's frame not SAFE */
static atomic_bool    s_port_on; /**< the target's node port reads on */
static atomic_uint    s_rx;      /**< SET_HITEC_RX, link_hitec_rx_t */
static atomic_uint    s_stops;   /**< the panel's stops */
static atomic_bool    s_stopped; /**< its STOP latched */
static atomic_bool    s_armed;   /**< its own outputs ARMED */
static atomic_bool    s_held;    /**< a session holds a node port */
static atomic_uint    s_errors;  /**< rio_prog_errors() */

/**
 * @brief What the other tasks say, now.
 * @param now The clock.  @param out Receives it.
 */
static void bench_now(uint32_t now, rio_prog_in_t *out)
{
    memset(out, 0, sizeof(*out));
    out->k = (uint8_t)atomic_load(&s_k);
    out->board = (uint8_t)atomic_load(&s_board);
    out->node_armed = atomic_load(&s_node_armed);
    out->local_armed = atomic_load(&s_armed);
    out->port_on = atomic_load(&s_port_on);
    out->stopped = atomic_load(&s_stopped);
    out->stops = (uint32_t)atomic_load(&s_stops);
    out->rx_mode = (uint8_t)atomic_load(&s_rx);
    out->now = now;
}

/**
 * @brief The service: one turn on the `rio` task.
 * @param ctx Not used.
 * @param r   The context.
 * @param now The clock.
 */
static void service(void *ctx, rio_t *r, uint32_t now)
{
    (void)ctx;
    rio_prog_in_t in;
    bench_now(now, &in);
    while (xQueueReceive(s_q, &s_msg, 0) == pdTRUE) {
        const uint32_t id = s_msg.hitec ? s_msg.u.h.id : s_msg.u.k.id;
        if (s_msg.busy) {
            rio_prog_busy(&s_rp, s_msg.hitec, id);
        } else if (s_msg.hitec) {
            rio_prog_hitec_cmd(&s_rp, r, &in, &s_msg.u.h);
        } else {
            rio_prog_kst_cmd(&s_rp, r, &in, &s_msg.u.k);
        }
    }
    const uint32_t errs = rio_prog_errors(&s_rp);
    rio_prog_pass(&s_rp, r, &in);
    if (rio_prog_errors(&s_rp) != errs) {
        ESP_LOGW(TAG, "node session ended: %u errors",
                 (unsigned)rio_prog_errors(&s_rp));
    }
    rio_prog_publish(&s_rp, r, &in, &s_next);
    atomic_store(&s_held, s_next.held);
    atomic_store(&s_errors, s_next.errors);
    taskENTER_CRITICAL(&s_mux);
    s_pub = s_next;
    taskEXIT_CRITICAL(&s_mux);
}

/**
 * @brief The claim of a pass before its first exchange
 *        (rio_prog_claim_fn): the control task's ARM sees it at once.
 * @param ctx  Not used.
 * @param held A session holds or starts on a node port.
 */
static void claim(void *ctx, bool held)
{
    (void)ctx;
    atomic_store(&s_held, held);
}

void panel_rio_prog_start(void)
{
    rio_prog_init(&s_rp);
    rio_prog_on_claim(&s_rp, claim, NULL);
    s_pub.pport = RIO_PROG_NO_PORT;
    s_pub.why = RIO_PROG_NO_TARGET;
    s_q = xQueueCreate(RPROG_Q_LEN, sizeof(rprog_msg_t));
    if (s_q == NULL || !panel_rio_add_service(service, NULL)) {
        ESP_LOGE(TAG, "not started: no programming on the servo node");
    }
}

void panel_rio_prog_node(uint8_t k, uint8_t board, bool node_armed,
                         bool port_on)
{
    atomic_store(&s_port_on, port_on);
    atomic_store(&s_k, (unsigned)k);
    atomic_store(&s_board, (unsigned)board);
    atomic_store(&s_node_armed, node_armed);
}

void panel_rio_prog_bench(uint32_t stops, bool stopped, bool armed)
{
    atomic_store(&s_stops, stops);
    atomic_store(&s_stopped, stopped);
    atomic_store(&s_armed, armed);
}

void panel_rio_prog_rx(uint8_t mode)
{
    atomic_store(&s_rx, (unsigned)mode);
}

bool panel_rio_prog_routes(void)
{
    return atomic_load(&s_k) != 0u || atomic_load(&s_held);
}

bool panel_rio_prog_held(void)
{
    return atomic_load(&s_held);
}

bool panel_rio_prog_node_armed(void)
{
    return atomic_load(&s_node_armed);
}

/**
 * @brief Queue a command.
 * @param m The command.  @return false without a queue or with it full.
 */
static bool post(const rprog_msg_t *m)
{
    return s_q != NULL && xQueueSend(s_q, m, 0) == pdTRUE;
}

bool panel_rio_prog_kst(const kst_prog_cmd_t *c, bool busy)
{
    static rprog_msg_t m;   /* control task only: off its stack */
    m.hitec = false;
    m.busy = busy;
    m.u.k = *c;
    return post(&m);
}

bool panel_rio_prog_hitec(const hitec_prog_cmd_t *c, bool busy)
{
    static rprog_msg_t m;   /* control task only: off its stack */
    m.hitec = true;
    m.busy = busy;
    m.u.h = *c;
    return post(&m);
}

void panel_rio_prog_pub(rio_prog_pub_t *out)
{
    if (out == NULL) {
        return;
    }
    taskENTER_CRITICAL(&s_mux);
    *out = s_pub;
    taskEXIT_CRITICAL(&s_mux);
}

uint32_t panel_rio_prog_errors(void)
{
    return (uint32_t)atomic_load(&s_errors);
}
