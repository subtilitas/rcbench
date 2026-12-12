/**
 * @file node_srv_chan.c
 * @brief The `srv` task's side of the central's channel stream and
 *        operations (node_srv_chan.h, node_srv_win.h).
 *
 * The GATT callback posts here (node_srv_post_chan()): a KAT's clock and a
 * WINREP in atomics, a SETMV, SOURCE or PEAKS in a queue, a CMD in a
 * mailbox the next one overwrites.  The pump takes them into node_srv_win's
 * state and sends the packets due; the task gives the operations a turn
 * after the screen's switch.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"
#include "node_srv_chan.h"
#include "node_srv_subq.h"
#include "node_srv_win.h"

#include <stdatomic.h>
#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "mstime.h"

static QueueHandle_t   s_q;          /**< nsw_op_t from the GATT callback */
static atomic_uint     s_kat_word;   /**< 0x10000 | a KAT's clock, waiting for the pump */
static atomic_uint     s_kat_ms;     /**< its arrival */
static atomic_uint     s_winrep;     /**< 0x100 | a WINREP's steps, waiting for the pump */
static atomic_bool     s_peaks_req;  /**< a PEAKS for the screen's peaks */
static portMUX_TYPE    s_cmd_mux = portMUX_INITIALIZER_UNLOCKED; /**< guards the CMD below */
static uint16_t        s_cmd[RCNODE_SRV_CH]; /**< the last CMD */
static uint32_t        s_cmd_at;     /**< its arrival */
static uint32_t        s_cmd_seq;    /**< CMDs taken */
static uint32_t        s_cmd_done;   /**< s_cmd_seq as the task last took it */
static uint32_t        s_cmd_ms;     /**< the last CMD round */
static nsw_t           s_win;        /**< the stream and the operations (`srv`'s own) */
static uint32_t        s_win_ms;     /**< the last RCNODE_T_SRV_WIN's slot */
static uint32_t        s_pass_ms;    /**< the last RCNODE_T_SRV_PASS */

/** @brief The ms clock.  @return ms since the start, wrapping. */
static uint32_t now_ms(void)
{
    return (uint32_t)(node_us() / 1000u);
}

void node_srv_chan_init(void)
{
    nsw_init(&s_win);
    s_q = xQueueCreate(NSW_FIFO, sizeof(nsw_op_t));
}

void node_srv_chan_end(uint8_t op, uint8_t res, uint8_t why)
{
    nsw_end(&s_win, op, res, why);
}

void node_srv_post_chan(const rcnode_ctl_t *c)
{
    if (c == NULL) {
        return;
    }
    nsw_op_t o;
    memset(&o, 0, sizeof o);
    o.op = c->op;
    switch (c->op) {
    case RCNODE_OP_SRV_KAT:
        atomic_store(&s_kat_ms, now_ms());
        atomic_store(&s_kat_word, 0x10000u | c->ka_ms);
        return;
    case RCNODE_OP_SRV_WINREP:
        atomic_store(&s_winrep, 0x100u | c->win);
        return;
    case RCNODE_OP_SRV_CMD:
        taskENTER_CRITICAL(&s_cmd_mux);
        memcpy(s_cmd, c->cmd, sizeof s_cmd);
        s_cmd_at = now_ms();
        ++s_cmd_seq;
        taskEXIT_CRITICAL(&s_cmd_mux);
        return;
    case RCNODE_OP_SRV_SETMV:
        o.a = c->mv_flags;
        o.b = c->mv;
        break;
    case RCNODE_OP_SRV_SOURCE:
        o.a = c->src;
        o.b = c->src_mask;
        break;
    case RCNODE_OP_SRV_PEAKS:
        o.a = c->peaks;
        break;
    default:
        return;
    }
    if (s_q == NULL || xQueueSend(s_q, &o, 0) != pdTRUE) {
        ESP_LOGW(NODE_TAG, "srv: operation 0x%02X dropped, queue full", (unsigned)c->op);
    }
}

bool node_srv_link_take_peaks(void)
{
    return atomic_exchange(&s_peaks_req, false);
}

/**
 * @brief The stream: RCNODE_T_SRV_WIN every RCNODE_SRV_WIN_MS times its
 *        steps, RCNODE_T_SRV_PASS every RCNODE_SRV_PASS_MS.  The slots keep
 *        their period: a pump late by up to one period does not shift the
 *        next one.
 * @param now The clock.
 */
static void win_step(uint32_t now)
{
    if (s_win.steps == 0u) {
        return;
    }
    const node_srv_view_t *v = node_srv_link_own();
    const uint32_t period = (uint32_t)s_win.steps * RCNODE_SRV_WIN_MS;
    if (mstime_elapsed(now, s_win_ms, period)) {
        s_win_ms += period;
        if (mstime_elapsed(now, s_win_ms, period)) {
            s_win_ms = now;
        }
        rcnode_srv_win_t w;
        memset(&w, 0, sizeof w);
        w.hdr.seq = node_ble_stream_seq();
        w.hdr.t_node = (uint32_t)node_us();
        nsw_fill_win(v, &s_win, now, &w);
        uint8_t b[RCNODE_SRV_WIN_LEN];
        if (rcnode_enc_srv_win(&w, b, sizeof b) == sizeof b) {
            node_ble_stream(b, sizeof b);
            nsw_sent(&s_win, &w);
        }
    }
    if (mstime_elapsed(now, s_pass_ms, RCNODE_SRV_PASS_MS)) {
        s_pass_ms = now;
        rcnode_srv_pass_t p;
        memset(&p, 0, sizeof p);
        p.hdr.seq = node_ble_stream_seq();
        p.hdr.t_node = (uint32_t)node_us();
        uint8_t b[RCNODE_SRV_PASS_LEN];
        if (nsw_fill_pass(v, &p) && rcnode_enc_srv_pass(&p, b, sizeof b) == sizeof b) {
            node_ble_stream(b, sizeof b);
        }
    }
}

void node_srv_chan_pump(bool ble_up, uint32_t now)
{
    const unsigned rep = atomic_exchange(&s_winrep, 0u);
    if (rep != 0u) {
        const bool start = s_win.steps == 0u && (rep & 0xFFu) != 0u;
        nsw_winrep(&s_win, (uint8_t)(rep & 0xFFu));
        if (start) {
            s_win_ms = now - RCNODE_SRV_WIN_MS;   /* the first packet now */
            s_pass_ms = now - RCNODE_SRV_PASS_MS;
        }
    }
    const unsigned kat = atomic_exchange(&s_kat_word, 0u);
    if (kat != 0u) {
        nsw_kat(&s_win, (uint16_t)(kat & 0xFFFFu), (uint32_t)atomic_load(&s_kat_ms));
    }
    nsw_op_t o;
    while (s_q != NULL && xQueueReceive(s_q, &o, 0) == pdTRUE) {
        (void)nsw_push(&s_win, o.op, o.a, o.b);
    }
    if (!ble_up) {
        /* The stream, the clock and the operations belong to one link. */
        nsw_link_end(&s_win);
        taskENTER_CRITICAL(&s_cmd_mux);
        s_cmd_done = s_cmd_seq;
        taskEXIT_CRITICAL(&s_cmd_mux);
    }
    win_step(now);
}

/**
 * @brief Write and keep: on TAKEN the registers go into the view.
 * @param page The page.  @param off The first register.
 * @param n The count.  @param regs The values.
 * @param why Receives the NACK's code.
 * @return RCNODE_SOR_*.
 */
static uint8_t write_keep(uint8_t page, uint8_t off, uint8_t n,
                          const uint16_t *regs, uint8_t *why)
{
    const uint8_t res = node_srv_link_write(page, off, n, regs, why);
    if (res == RCNODE_SOR_TAKEN) {
        node_srv_link_took(page, off, n, regs);
    }
    return res;
}

/**
 * @brief The oldest SETMV, SOURCE or PEAKS: judged now, then written.
 * @param o   The operation.
 * @param now The clock.
 */
static void do_chan(const nsw_op_t *o, uint32_t now)
{
    const node_srv_view_t *v = node_srv_link_own();
    const node_srv_pw_why_t gate = node_srv_link_gate(now);
    uint8_t why = RCNODE_SOY_OK;
    uint8_t res = RCNODE_SOR_TAKEN;
    if (o->op == RCNODE_OP_SRV_SETMV) {
        why = nsw_judge_setmv(v, gate, o->b, (o->a & RCNODE_SMV_HOLD) != 0u);
        if (why == RCNODE_SOY_OK) {
            res = write_keep(LINK_PAGE_POWER, LINK_PW_RAIL_MV, 1u, &o->b, &why);
            node_srv_link_poll_now(NODE_SRV_ROW_POWER);
        }
    } else if (o->op == RCNODE_OP_SRV_SOURCE) {
        why = nsw_judge_source(v, gate, o->a);
        if (why == RCNODE_SOY_OK) {
            uint16_t regs[RCNODE_SRV_CH];
            nsw_source_regs(v, o->a, o->b, regs);
            /* The page takes the 9 SOURCE registers whole or not at all. */
            res = write_keep(LINK_PAGE_PASS, LINK_PA_SOURCE0, RCNODE_SRV_CH, regs, &why);
            if (res != RCNODE_SOR_TAKEN) {
                /* Part of it may stand on the IOmcu: SOURCE as read is
                 * stale until PASS is read again. */
                nsw_source_failed(&s_win, v->pass_gen);
            }
            node_srv_link_poll_now(NODE_SRV_ROW_PASS);
        }
    } else if (o->op == RCNODE_OP_SRV_PEAKS) {
        if ((o->a & RCNODE_SPK_PEAKS) != 0u) {
            atomic_store(&s_peaks_req, true);
        }
        if ((o->a & RCNODE_SPK_COUNTS) != 0u) {
            why = nsw_judge_counts(v, gate);
            if (why == RCNODE_SOY_OK) {
                const uint16_t one = 1u;
                res = node_srv_link_write(LINK_PAGE_PASS_STAT, LINK_PT_RESET, 1u, &one, &why);
                node_srv_link_poll_now(NODE_SRV_ROW_PASS_STAT);
            }
        }
    }
    if (why != RCNODE_SOY_OK && res == RCNODE_SOR_TAKEN) {
        res = RCNODE_SOR_REFUSED;
    }
    ESP_LOGI(NODE_TAG, "srv: central op 0x%02X 0x%02X 0x%04X: result %u, why %u",
             (unsigned)o->op, (unsigned)o->a, (unsigned)o->b, (unsigned)res, (unsigned)why);
    nsw_end(&s_win, o->op, res, why);
}

/**
 * @brief The last CMD: judged, then each run of neighbouring registers on
 *        CHANNELS and CHANNELS_HI in one write.  A CMD taken whole is not
 *        counted as an end; a refused or failed one is.
 * @param now The clock.
 */
static void do_cmd(uint32_t now)
{
    uint16_t cmd[RCNODE_SRV_CH];
    taskENTER_CRITICAL(&s_cmd_mux);
    memcpy(cmd, s_cmd, sizeof cmd);
    const uint32_t at = s_cmd_at;
    s_cmd_done = s_cmd_seq;
    taskEXIT_CRITICAL(&s_cmd_mux);
    s_cmd_ms = now;
    const node_srv_view_t *v = node_srv_link_own();
    uint16_t mask = 0u;
    uint8_t why = nsw_judge_cmd(v, node_srv_link_gate(now), cmd, now - at, &mask);
    if (why != RCNODE_SOY_OK) {
        nsw_end(&s_win, RCNODE_OP_SRV_CMD, RCNODE_SOR_REFUSED, why);
        return;
    }
    nsw_cmd_at_t to[RCNODE_SRV_CH];
    (void)nsw_cmd_channels(v, to);
    static const uint8_t k_pages[2] = { LINK_PAGE_CHANNELS, LINK_PAGE_CHANNELS_HI };
    uint8_t res = RCNODE_SOR_TAKEN;
    for (unsigned p = 0; p < 2u && res == RCNODE_SOR_TAKEN; ++p) {
        uint16_t regs[LINK_CH_COUNT];
        uint8_t have = 0u;
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            if ((mask & (1u << k)) != 0u && to[k].page == k_pages[p]) {
                regs[to[k].reg] = cmd[k];
                have |= (uint8_t)(1u << to[k].reg);
            }
        }
        for (unsigned r = 0; r < LINK_CH_COUNT && res == RCNODE_SOR_TAKEN;) {
            if ((have & (1u << r)) == 0u) {
                ++r;
                continue;
            }
            unsigned e = r;
            while (e + 1u < LINK_CH_COUNT && (have & (1u << (e + 1u))) != 0u) {
                ++e;
            }
            res = write_keep(k_pages[p], (uint8_t)r, (uint8_t)(e - r + 1u), &regs[r], &why);
            r = e + 1u;
        }
    }
    if (res != RCNODE_SOR_TAKEN) {
        nsw_end(&s_win, RCNODE_OP_SRV_CMD, res, why);
    }
}

bool node_srv_chan_work(uint32_t now)
{
    nsw_op_t o;
    if (!nsw_waits(&s_win, node_srv_link_own()) && nsw_pop(&s_win, &o)) {
        do_chan(&o, now);
        return true;
    }
    if (s_cmd_done != s_cmd_seq && mstime_elapsed(now, s_cmd_ms, NODE_SRV_CMD_MIN_MS)) {
        do_cmd(now);
        return true;
    }
    return false;
}
