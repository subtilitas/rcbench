/**
 * @file node_srv_subq.c
 * @brief The glue of a central's THROTTLE and page subscriptions on the
 *        `srv` task (node_srv_subq.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"
#include "node_srv.h"
#include "node_srv_chan.h"
#include "node_srv_sub.h"
#include "node_srv_subq.h"
#include "node_srv_thr.h"

#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"

static portMUX_TYPE  s_mux = portMUX_INITIALIZER_UNLOCKED; /**< guards the mailboxes */
static rcnode_ctl_t  s_thr_box;   /**< the newest THROTTLE */
static uint32_t      s_thr_at;    /**< its arrival, ms */
static bool          s_thr_full;  /**< s_thr_box waits for the pump */
static rcnode_ctl_t  s_sub_box[RCNODE_SUB_SLOTS]; /**< each slot's newest SUB */
static uint8_t       s_sub_full;  /**< bit k: s_sub_box[k] waits */
static nthr_t        s_thr;       /**< the judgement (`srv`'s own) */
static nsub_t        s_sub;       /**< the slots (`srv`'s own) */
static bool          s_aged;      /**< the policy's thr_aged at the last pump, for the log */
static bool          s_started;   /**< s_thr and s_sub set up */

/** @brief The ms clock.  @return ms since the start, wrapping. */
static uint32_t now_ms(void)
{
    return (uint32_t)(node_us() / 1000u);
}

void node_srv_post_thr(const rcnode_ctl_t *c)
{
    if (c == NULL) {
        return;
    }
    const uint32_t at = now_ms();
    taskENTER_CRITICAL(&s_mux);
    s_thr_box = *c;
    s_thr_at = at;
    s_thr_full = true;
    taskEXIT_CRITICAL(&s_mux);
}

void node_srv_post_sub(const rcnode_ctl_t *c)
{
    if (c == NULL || c->sub_slot >= RCNODE_SUB_SLOTS) {
        return;
    }
    taskENTER_CRITICAL(&s_mux);
    s_sub_box[c->sub_slot] = *c;
    s_sub_full |= (uint8_t)(1u << c->sub_slot);
    taskEXIT_CRITICAL(&s_mux);
}

/**
 * @brief Push a packet on STREAM.
 * @param pk The packet; its header is filled here.
 */
static void push(rcnode_page_t *pk)
{
    pk->hdr.seq = node_ble_stream_seq();
    pk->hdr.t_node = (uint32_t)node_us();
    uint8_t b[RCNODE_PAGE_MAX];
    const size_t n = rcnode_enc_page(pk, b, sizeof b);
    if (n > 0u) {
        node_ble_stream(b, n);
    }
}

/**
 * @brief The THROTTLE waiting, judged and handed to the policy.
 * @param p The policy.
 * @param granted nsg_thr_ok().
 */
static void take_thr(node_srv_pol_t *p, bool granted)
{
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    uint32_t at = 0u;
    bool have = false;
    taskENTER_CRITICAL(&s_mux);
    if (s_thr_full) {
        c = s_thr_box;
        at = s_thr_at;
        s_thr_full = false;
        have = true;
    }
    taskEXIT_CRITICAL(&s_mux);
    if (!have) {
        return;
    }
    /* The last value's age first, at the new one's arrival. */
    node_srv_pol_thr_age(p, at);
    const nthr_verdict_t r = nthr_judge(&s_thr, p, node_srv_link_own(), &c, granted);
    if (r.take) {
        node_srv_pol_throttle(p, at, c.thr);
    }
    if (r.report) {
        node_srv_chan_end(RCNODE_OP_SRV_THR,
                          (uint8_t)(r.why == RCNODE_SOY_OK ? RCNODE_SOR_TAKEN : RCNODE_SOR_REFUSED),
                          r.why);
        ESP_LOGI(NODE_TAG, "srv: THROTTLE %u, channels 0x%03X: %s (%u)",
                 (unsigned)c.thr, (unsigned)c.thr_mask,
                 r.take ? "taken" : "refused", (unsigned)r.why);
    }
}

void node_srv_subq_pump(node_srv_pol_t *p, bool ble_up, bool accepted,
                        bool granted, uint32_t now)
{
    if (!s_started) {
        nthr_init(&s_thr);
        nsub_init(&s_sub);
        s_started = true;
    }
    if (!ble_up) {
        taskENTER_CRITICAL(&s_mux);
        s_thr_full = false;
        s_sub_full = 0u;
        taskEXIT_CRITICAL(&s_mux);
        nthr_init(&s_thr);
        nsub_end_all(&s_sub);
        s_aged = p->thr_aged;
        return;
    }
    take_thr(p, granted);
    if (p->thr_aged && !s_aged) {
        ESP_LOGW(NODE_TAG, "srv: THROTTLE older than 150ms: 0 written and held "
                 "until a THROTTLE of 0");
    }
    s_aged = p->thr_aged;
    /* Off the stack: the pump runs inside the task's exchanges. */
    static rcnode_ctl_t subs[RCNODE_SUB_SLOTS];
    static rcnode_page_t pk;
    uint8_t full = 0u;
    taskENTER_CRITICAL(&s_mux);
    full = s_sub_full;
    s_sub_full = 0u;
    memcpy(subs, s_sub_box, sizeof subs);
    taskEXIT_CRITICAL(&s_mux);
    for (unsigned k = 0; k < RCNODE_SUB_SLOTS; ++k) {
        if ((full & (1u << k)) != 0u && nsub_take(&s_sub, &subs[k], accepted, now, &pk)) {
            push(&pk);
        }
    }
}

/** @brief nsub_ops_t's read.  @param ctx Not used.  @param page The page.
 *  @param off The register.  @param n The count.  @param regs Receives them.
 *  @param nack Receives a NACK's code.  @return RCNODE_SOR_*. */
static uint8_t ops_read(void *ctx, uint8_t page, uint8_t off, uint8_t n,
                        uint16_t *regs, uint8_t *nack)
{
    (void)ctx;
    return node_srv_link_read(page, off, n, regs, nack);
}

/** @brief nsub_ops_t's clock.  @param ctx Not used.  @return ms. */
static uint32_t ops_now(void *ctx)
{
    (void)ctx;
    return now_ms();
}

/** @brief The subscriptions' side of the node. */
static const nsub_ops_t k_ops = { ops_read, ops_now, NULL };

bool node_srv_subq_work(bool poll_due)
{
    if (!s_started || nsub_give_way(&s_sub, poll_due)) {
        return false;
    }
    rcnode_page_t pk;
    const nsub_step_t r = nsub_work(&s_sub, &k_ops, &pk);
    if (r == NSUB_PUSH) {
        push(&pk);
    }
    return r != NSUB_IDLE;
}
