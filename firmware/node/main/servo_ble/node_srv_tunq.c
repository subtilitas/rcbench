/**
 * @file node_srv_tunq.c
 * @brief The page tunnel's glue on the `srv` task (node_srv_tunq.h).
 *
 * The GATT callback puts a batch into a mailbox of one (node_srv_post_tun());
 * a batch that finds it full is answered BUSY at once.  The pump moves it
 * into the tunnel (ntun_take()), or drops both while a STOP or the all-off
 * writes are owed or the link is down.  The task runs one frame per turn
 * after the channel operations.  The gates: a WRITE needs
 * node_srv_link_gate(), SRV_POWER's ON rule; a READ needs a link accepted
 * by a hold on the node's card (ARM or ACCEPT).
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_pages_power.h"
#include "node.h"
#include "node_srv.h"
#include "node_srv_bind.h"
#include "node_srv_chan.h"
#include "node_srv_thr.h"
#include "node_srv_tunq.h"

#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"

static portMUX_TYPE  s_mux = portMUX_INITIALIZER_UNLOCKED; /**< guards the mailbox */
static rcnode_tun_t  s_box;       /**< the GATT callback's batch */
static bool          s_box_full;  /**< s_box waits for the pump */
static rcnode_tun_t  s_in;        /**< the pump's copy of it (`srv`'s own) */
static ntun_t         s_tun;       /**< the tunnel (`srv`'s own) */
static rcnode_tans_t s_end;       /**< an answer to send (`srv`'s own) */

/** @brief The ms clock.  @return ms since the start, wrapping. */
static uint32_t now_ms(void)
{
    return (uint32_t)(node_us() / 1000u);
}

/**
 * @brief Send an answer on STREAM.
 * @param a The answer; its header is filled here.
 */
static void send_end(rcnode_tans_t *a)
{
    a->hdr.seq = node_ble_stream_seq();
    a->hdr.t_node = (uint32_t)node_us();
    uint8_t b[RCNODE_TANS_MAX];
    const size_t n = rcnode_enc_tans(a, b, sizeof b);
    if (n > 0u) {
        node_ble_stream(b, n);
    }
    ESP_LOGI(NODE_TAG, "srv: tunnel batch %u: %u answered, status %u",
             (unsigned)a->tag, (unsigned)a->n, (unsigned)a->status);
}

void node_srv_post_tun(const rcnode_tun_t *t)
{
    if (t == NULL) {
        return;
    }
    taskENTER_CRITICAL(&s_mux);
    const bool full = s_box_full;
    if (!full) {
        s_box = *t;
        s_box_full = true;
    }
    taskEXIT_CRITICAL(&s_mux);
    if (full) {
        /* The GATT callback's own: one host task, off the task's stack. */
        static rcnode_tans_t s_busy;
        ntun_busy(NULL, t->tag, &s_busy);
        send_end(&s_busy);
    }
}

void node_srv_tunq_pump(bool ble_up, bool off, bool stop)
{
    bool have = false;
    taskENTER_CRITICAL(&s_mux);
    if (s_box_full) {
        s_in = s_box;
        s_box_full = false;
        have = true;
    }
    taskEXIT_CRITICAL(&s_mux);
    static rcnode_tans_t ends[2];
    const unsigned n = ntun_pump(&s_tun, ble_up && !off, stop, have ? &s_in : NULL, ends);
    for (unsigned k = 0; k < n; ++k) {
        send_end(&ends[k]);
    }
}

static uint8_t s_xgen; /**< the tunnel's gen at the exchange's start */

/** @brief Whether the exchange's batch still stands.
 *  @return ntun_live() of the gen it started with. */
static bool ops_live(void)
{
    return ntun_live(&s_tun, s_xgen);
}

/** @brief ntun_ops_t's exchange.  @param ctx Not used.  @param req The
 *  request.  @param reply Receives the answer.  @return ntun_x_t. */
static ntun_x_t ops_xchg(void *ctx, const link_msg_t *req, link_msg_t *reply)
{
    (void)ctx;
    s_xgen = s_tun.gen;
    /* A WRITE to a binding page: the rows it may change, stale from here
     * (node_srv_link_xchg()), are read again at once. */
    const uint32_t stale = req->op == LINK_OP_WRITE ? nthr_wrote(req->page) : 0u;
    const ntun_x_t x = node_srv_link_xchg(req, reply, ops_live);
    for (unsigned r = 0; r < (unsigned)NODE_SRV_ROWS; ++r) {
        if ((stale & (1u << r)) != 0u) {
            node_srv_link_poll_now((node_srv_row_t)r);
        }
    }
    return x;
}

/** @brief ntun_ops_t's clock.  @param ctx Not used.  @return ms. */
static uint32_t ops_now(void *ctx)
{
    (void)ctx;
    return now_ms();
}

/** @brief ntun_ops_t's WRITE gate.  @param ctx Not used.
 *  @return SRV_POWER's ON rule holds. */
static bool ops_may_write(void *ctx)
{
    (void)ctx;
    return node_srv_link_gate(now_ms()) == NODE_SRV_PW_OK;
}

/** @brief ntun_ops_t's READ gate.  @param ctx Not used.
 *  @return The link stands and took a hold on the node's card. */
static bool ops_may_read(void *ctx)
{
    (void)ctx;
    const node_srv_view_t *v = node_srv_link_own();
    return v->pol.ble && v->pol.card;
}

/** @brief ntun_ops_t's gate for a session's supply.  @param ctx Not used.
 *  @return No OFF pressed on the node stands for an output of a programming
 *          port; every output while PROG is not read. */
static bool ops_may_power(void *ctx)
{
    (void)ctx;
    const node_srv_view_t *v = node_srv_link_own();
    const uint32_t row = 1u << NODE_SRV_ROW_PROG;
    const uint16_t outs = (v->read_rows & ~v->stale_rows & row) != 0u
                              ? nsb_prog_outputs(v->board, v->prog)
                              : (uint16_t)LINK_PW_PORT_ALL;
    if (node_srv_link_off_keeps(outs)) {
        return false;
    }
    node_srv_link_powers();
    return true;
}

/** @brief The tunnel's side of the node. */
static const ntun_ops_t k_ops = { ops_xchg, ops_now, ops_may_write, ops_may_read,
                                  ops_may_power, NULL };

bool node_srv_tunq_work(void)
{
    const ntun_step_t r = ntun_work(&s_tun, &k_ops, &s_end);
    if (r == NTUN_END) {
        send_end(&s_end);
    }
    return r != NTUN_IDLE;
}
