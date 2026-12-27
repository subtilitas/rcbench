/**
 * @file node_srv_chan.c
 * @brief The `srv` task's side of the central's channel stream and
 *        operations (node_srv_chan.h, node_srv_win.h).
 *
 * The GATT callback posts here (node_srv_post_chan()): a KAT's clock and a
 * WINREP in atomics, a SETMV, SOURCE, PEAKS or TRIP in a queue, a CMD in a
 * mailbox the next one overwrites.  The pump takes them into node_srv_win's
 * state and sends the packets due; the task gives the operations a turn
 * after the screen's switch.
 *
 * Board 4's default source: while no central keeps the node linked (the
 * start, a link's end, PANEL LOST, a STOP) every channel that reads BENCH
 * is written back to PASS-THROUGH once the node is SAFE, one register a
 * write, so a channel whose pin a slot holds stays BENCH alone.  A write
 * that goes unanswered keeps its channel owed and is tried again 500ms
 * later (nsw_back_t), until a central links again.
 *
 * A TRIP writes one port's critical limit, POWER CRIT_MA (board 4, 4.49);
 * from the first TRIP on a link, report-only included, RCNODE_T_SRV_LIM
 * goes every 500ms with CRIT_MA read just before.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"
#include "node_srv_chan.h"
#include "node_srv_subq.h"
#include "node_srv_poll.h"
#include "node_srv_win.h"
#include "link_page_ids.h"
#include "link_pages_pass.h"
#include "link_pages_power.h"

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
static nsw_back_t      s_back = { .owed = 0x01FFu }; /**< board 4: PASS-THROUGH owed back */
static bool            s_back_linked; /**< a central kept the node linked at the last pump */
static atomic_bool     s_lim_rep;    /**< a TRIP on this link: RCNODE_T_SRV_LIM goes */
static nsw_lim_t       s_lim;        /**< POWER CRIT_MA as the IOmcu confirmed it */
static uint32_t        s_lim_ms;     /**< the last RCNODE_T_SRV_LIM */
static bool            s_lim_now;    /**< a RCNODE_T_SRV_LIM due at once */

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
    case RCNODE_OP_SRV_TRIP:
        atomic_store(&s_lim_rep, true);
        if (c->trip_ch == RCNODE_TRIP_REPORT) {
            return;   /* the report only: nothing to write */
        }
        o.a = c->trip_ch;
        o.b = c->trip_ma;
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
        p.hdr.t_node = (uint32_t)node_us();
        uint8_t b[RCNODE_SRV_PASS_LEN];
        if (nsw_fill_pass(v, &p)) {
            /* A seq only for a packet that goes: one not sent is no loss. */
            p.hdr.seq = node_ble_stream_seq();
            if (rcnode_enc_srv_pass(&p, b, sizeof b) == sizeof b) {
                node_ble_stream(b, sizeof b);
            }
        }
    }
}

void node_srv_chan_pump(bool ble_up, bool stop, uint32_t now)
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
    if (stop) {
        /* An ARM taken after the STOP opens the gate again: what was
         * written before the STOP does not go through it. */
        taskENTER_CRITICAL(&s_cmd_mux);
        const uint32_t cmd = s_cmd_seq;
        taskEXIT_CRITICAL(&s_cmd_mux);
        nsw_stop(&s_win, cmd);
    }
    /* Board 4's default: while no central keeps the node linked (the
     * start, a link's end, PANEL LOST, a STOP) every BENCH channel goes
     * back to PASS-THROUGH; a linked central's own SOURCE stands. */
    const bool linked = ble_up && node_srv_link_own()->pol.panel == NODE_SRV_LINKED;
    if (linked) {
        nsw_back_stop(&s_back);
    } else if (s_back_linked) {
        nsw_back_arm(&s_back);
    }
    s_back_linked = linked;
    if (!ble_up) {
        /* The stream, the clock and the operations belong to one link. */
        nsw_link_end(&s_win);
        atomic_store(&s_lim_rep, false);
        nsw_lim_clear(&s_lim);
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
 * @brief The oldest SETMV, SOURCE or PEAKS: judged by its gate, then
 *        written.
 * @param o   The operation.
 */
static void do_chan(const nsw_op_t *o)
{
    const node_srv_view_t *v = node_srv_link_own();
    const node_srv_pw_why_t gate = o->gate;
    uint8_t why = RCNODE_SOY_OK;
    uint8_t res = RCNODE_SOR_TAKEN;
    if (o->op == RCNODE_OP_SRV_SETMV) {
        why = nsw_judge_setmv(v, gate, o->b, (o->a & RCNODE_SMV_HOLD) != 0u);
        const uint16_t set = v->power[LINK_PW_RAIL_MV];
        if (why == RCNODE_SOY_OK && (set == 0u || o->b > set)
            && !node_srv_link_mv_ok(o->b)) {
            why = RCNODE_SOY_GRANT;     /* a lower one is always taken */
        }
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

/** @brief nsw_cmd_send()'s clock.  @param ctx Not used.  @return ms. */
static uint32_t cmd_now(void *ctx)
{
    (void)ctx;
    return now_ms();
}

/**
 * @brief nsw_cmd_send()'s request: written and kept, no retry past the
 *        CMD's deadline.
 * @param ctx The CMD's arrival, a uint32_t.
 * @param page The page.  @param off The first register.
 * @param n The count.  @param regs The values.
 * @param why Receives the NACK's code.
 * @return RCNODE_SOR_*.
 */
static uint8_t cmd_write(void *ctx, uint8_t page, uint8_t off, uint8_t n,
                         const uint16_t *regs, uint8_t *why)
{
    const uint32_t at = *(const uint32_t *)ctx;
    const uint8_t res = node_srv_link_write_until(page, off, n, regs, why,
                                                  at + RCNODE_CMD_STALE_MS);
    if (res == RCNODE_SOR_TAKEN) {
        node_srv_link_took(page, off, n, regs);
    }
    return res;
}

/**
 * @brief The last CMD: judged, then written by nsw_cmd_send(), which
 *        judges its age again before each request.  A CMD taken whole is
 *        not counted as an end; a refused, stale or failed one is.
 * @param now The clock.
 */
static void do_cmd(uint32_t now)
{
    uint16_t cmd[RCNODE_SRV_CH];
    taskENTER_CRITICAL(&s_cmd_mux);
    memcpy(cmd, s_cmd, sizeof cmd);
    uint32_t at = s_cmd_at;
    s_cmd_done = s_cmd_seq;
    taskEXIT_CRITICAL(&s_cmd_mux);
    s_cmd_ms = now;
    const node_srv_view_t *v = node_srv_link_own();
    uint16_t mask = 0u;
    const node_srv_pw_why_t gate = nsw_cmd_gate(&s_win, s_cmd_done, node_srv_link_gate(now));
    /* The Bluetooth host stamps a CMD, perhaps after the pass's clock: its
     * age is taken from a clock read after the stamp, or a new CMD would be
     * refused as STALE. */
    uint8_t why = nsw_judge_cmd(v, gate, cmd, now_ms() - at, &mask);
    if (why != RCNODE_SOY_OK) {
        nsw_end(&s_win, RCNODE_OP_SRV_CMD, RCNODE_SOR_REFUSED, why);
        return;
    }
    nsw_cmd_at_t to[RCNODE_SRV_CH];
    (void)nsw_cmd_channels(v, to);
    const uint8_t res = nsw_cmd_send(to, mask, cmd, at, cmd_write, cmd_now, &at, &why);
    if (res != RCNODE_SOR_TAKEN) {
        nsw_end(&s_win, RCNODE_OP_SRV_CMD, res, why);
    }
}

/**
 * @brief POWER's CRIT_MA of ports 0 to 8 read into s_lim, on an IOmcu that
 *        serves them (nsw_has_crit()); a failed read drops the copy.
 * @param v The view.
 * @return true when a read went.
 */
static bool lim_read(const node_srv_view_t *v)
{
    nsw_lim_follow(&s_lim, v);
    if (!nsw_has_crit(v) || v->pol.iomcu_lost) {
        nsw_lim_clear(&s_lim);
        return false;
    }
    uint16_t regs[RCNODE_SRV_CH];
    uint8_t nack = 0u;
    const bool ok = node_srv_link_read(LINK_PAGE_POWER, (uint8_t)LINK_PW_CRIT_MA0,
                                       RCNODE_SRV_CH, regs, &nack) == RCNODE_SOR_TAKEN;
    nsw_lim_read(&s_lim, v, ok, regs);
    return true;
}

/**
 * @brief RCNODE_T_SRV_LIM from s_lim and POWER's RAIL_MA in the view.
 * @param v The view.
 */
static void lim_send(const node_srv_view_t *v)
{
    rcnode_srv_lim_t p;
    memset(&p, 0, sizeof p);
    p.hdr.t_node = (uint32_t)node_us();
    nsw_lim_follow(&s_lim, v);
    if (s_lim.valid != 0u) {
        p.flags |= RCNODE_SLM_LIMITS;
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            (void)nsw_lim_get(&s_lim, k, &p.limit_ma[k]);   /* 0: not read */
        }
    }
    if (nsw_has_crit(v)) {
        p.flags |= RCNODE_SLM_RAIL;
        p.rail_ma = v->power[LINK_PW_RAIL_MA];
    }
    if (v->linked && (v->read_rows & (1u << NODE_SRV_ROW_POWER)) != 0u) {
        p.flags |= RCNODE_SLM_TRIP;
        p.trip = (uint16_t)(v->power[LINK_PW_TRIPPED] & RCNODE_SLM_TRIP_ALL);
    }
    uint8_t b[RCNODE_SRV_LIM_LEN];
    p.hdr.seq = node_ble_stream_seq();
    if (rcnode_enc_srv_lim(&p, b, sizeof b) == sizeof b) {
        node_ble_stream(b, sizeof b);
    }
}

/**
 * @brief A TRIP's write: judged, written, the limits read back and
 *        reported at once.
 * @param o The operation.
 */
static void do_trip(const nsw_op_t *o)
{
    const node_srv_view_t *v = node_srv_link_own();
    nsw_lim_follow(&s_lim, v);
    uint16_t cur = 0u;
    const bool have = nsw_lim_get(&s_lim, o->a, &cur);
    uint8_t why = nsw_judge_trip(v, o->gate, have, cur, o->b);
    uint8_t res = RCNODE_SOR_REFUSED;
    if (why == RCNODE_SOY_OK) {
        res = node_srv_link_write(LINK_PAGE_POWER, (uint8_t)LINK_PW_CRIT_MA(o->a),
                                  1u, &o->b, &why);
        nsw_lim_wrote(&s_lim, o->a, o->b, res);
        (void)lim_read(v);
        s_lim_now = true;
    }
    if (why != RCNODE_SOY_OK && res == RCNODE_SOR_TAKEN) {
        res = RCNODE_SOR_REFUSED;
    }
    ESP_LOGI(NODE_TAG, "srv: TRIP S%u CRIT %umA: result %u, why %u", (unsigned)o->a + 1u,
             (unsigned)o->b, (unsigned)res, (unsigned)why);
    nsw_end(&s_win, o->op, res, why);
}

/**
 * @brief RCNODE_T_SRV_LIM's turn: every RCNODE_SRV_LIM_MS on a link
 *        whose central wrote a TRIP, SENSE_LIMIT read first.
 * @param now The clock.
 * @return true when it read.
 */
static bool lim_work(uint32_t now)
{
    if (!atomic_load(&s_lim_rep)) {
        s_lim_now = true;   /* the first packet at once on the next link */
        return false;
    }
    if (!s_lim_now && !mstime_elapsed(now, s_lim_ms, RCNODE_SRV_LIM_MS)) {
        return false;
    }
    s_lim_now = false;
    s_lim_ms = now;
    const node_srv_view_t *v = node_srv_link_own();
    const bool read = lim_read(v);
    lim_send(v);
    return read;
}

/**
 * @brief Board 4's channels back to PASS-THROUGH, one register a write: a
 *        channel whose pin a slot or a port holds is refused alone and
 *        stays BENCH.
 * @param now the millisecond clock
 * @return true when a write went.
 */
static bool do_pass_back(uint32_t now)
{
    const uint16_t m = nsw_back_due(&s_back, node_srv_link_own(), now);
    if (m == 0u) {
        return false;
    }
    const uint16_t pass = (uint16_t)LINK_PA_SRC_PASS;
    uint16_t taken = 0u;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        uint8_t why = 0u;
        if ((m & (1u << k)) == 0u) {
            continue;
        }
        const uint8_t res = write_keep(LINK_PAGE_PASS, (uint8_t)LINK_PA_SOURCE(k), 1u,
                                       &pass, &why);
        nsw_back_result(&s_back, k, res);   /* NO ANSWER stays owed */
        if (res == RCNODE_SOR_TAKEN) {
            taken |= (uint16_t)(1u << k);
        }
    }
    node_srv_link_poll_now(NODE_SRV_ROW_PASS);
    ESP_LOGI(NODE_TAG, "srv: no central: PASS-THROUGH back on 0x%03X of 0x%03X",
             (unsigned)taken, (unsigned)m);
    return true;
}

bool node_srv_chan_work(uint32_t now)
{
    nsw_op_t o;
    if (!s_back_linked && do_pass_back(now)) {
        return true;
    }
    if (lim_work(now)) {
        return true;
    }
    if (!nsw_waits(&s_win, node_srv_link_own()) && nsw_pop(&s_win, node_srv_link_gate(now), &o)) {
        if (o.op == RCNODE_OP_SRV_TRIP) {
            do_trip(&o);
        } else {
            do_chan(&o);
        }
        return true;
    }
    if (s_cmd_done != s_cmd_seq && mstime_elapsed(now, s_cmd_ms, NODE_SRV_CMD_MIN_MS)) {
        do_cmd(now);
        return true;
    }
    return false;
}
