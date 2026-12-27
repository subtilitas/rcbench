/**
 * @file
 * @brief The servo node's channel stream and the central's channel
 *        operations (node_srv_win.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_win.h"

#include <string.h>

#include "node_srv_bind.h"
#include "node_srv_poll.h"
#include "link_can.h"
#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_pass.h"
#include "link_pages_power.h"
#include "link_pages_sense_map.h"
#include "link_pages_status.h"
#include "mstime.h"

_Static_assert(RCNODE_SRV_CH == NSB_OUTS && RCNODE_SRV_CH == LINK_PA_CHANNELS,
               "the stream's channels are the node's outputs");
_Static_assert((int)RCNODE_SOY_NO_PANEL == (int)NODE_SRV_PW_NO_PANEL
               && (int)RCNODE_SOY_STOP == (int)NODE_SRV_PW_STOP
               && (int)RCNODE_SOY_NO_IOMCU == (int)NODE_SRV_PW_NO_IOMCU
               && (int)RCNODE_SOY_OFF_OWED == (int)NODE_SRV_PW_OFF_OWED,
               "the operations' reasons 1 to 4 are the gate's");
_Static_assert(RCNODE_SSRC_OFF == LINK_PA_SRC_OFF && RCNODE_SSRC_PASS == LINK_PA_SRC_PASS
               && RCNODE_SSRC_BENCH == LINK_PA_SRC_BENCH,
               "the stream's sources are PASS's");
_Static_assert(RCNODE_SMV_MIN == LINK_PW_MV_MIN && RCNODE_SMV_MAX == LINK_PW_MV_MAX,
               "SETMV's range is RAIL_MV's");

void nsw_init(nsw_t *w)
{
    if (w != NULL) {
        memset(w, 0, sizeof *w);
    }
}

/**
 * @brief Name the operation that waited behind a refused THROTTLE.
 * @param w The state; nothing happens while the refusal is owed a packet.
 */
static void name_next(nsw_t *w)
{
    if (w->keep == 0u && w->next) {
        w->next = false;
        nsw_end(w, w->next_op, w->next_res, w->next_why);
    }
}

void nsw_link_end(nsw_t *w)
{
    if (w == NULL) {
        return;
    }
    w->steps = 0u;
    w->ka_have = false;
    w->n = 0u;
    /* No packet names the refusal on this link any more. */
    w->keep = 0u;
    name_next(w);
}

void nsw_winrep(nsw_t *w, uint8_t steps)
{
    if (w == NULL) {
        return;
    }
    if (steps != 0u && w->steps == 0u) {
        w->num = 0u;
        w->swin_seen = false;
    }
    w->steps = steps > RCNODE_WIN_STEPS_MAX ? (uint8_t)RCNODE_WIN_STEPS_MAX : steps;
}

void nsw_kat(nsw_t *w, uint16_t clock, uint32_t now)
{
    if (w == NULL) {
        return;
    }
    w->ka_have = true;
    w->ka_ms = clock;
    w->ka_at = now;
}

void nsw_end(nsw_t *w, uint8_t op, uint8_t res, uint8_t why)
{
    if (w == NULL) {
        return;
    }
    if (w->keep != 0u && op != RCNODE_OP_SRV_THR) {
        w->next = true;
        w->next_op = op;
        w->next_res = res;
        w->next_why = why;
        return;
    }
    ++w->op_seq;
    w->op = op;
    w->op_res = res;
    w->op_why = why;
    if (op != RCNODE_OP_SRV_THR) {
        w->next = false;    /* older than this one: not named after it */
    }
    w->keep = op == RCNODE_OP_SRV_THR && res == RCNODE_SOR_REFUSED
                  ? (uint8_t)NSW_THR_KEEP : (uint8_t)0u;
}

/**
 * @brief A packet went: the refused THROTTLE it named is owed one less, and
 *        the operation that waited behind the last one is named.
 * @param w The state.
 */
static void keep_sent(nsw_t *w)
{
    if (w->keep != 0u) {
        --w->keep;
    }
    name_next(w);
}

bool nsw_push(nsw_t *w, uint8_t op, uint8_t a, uint16_t b)
{
    if (w == NULL) {
        return false;
    }
    if (w->n >= NSW_FIFO) {
        nsw_end(w, op, RCNODE_SOR_NO_ANSWER, RCNODE_SOY_OK);
        return false;
    }
    w->fifo[w->n].op = op;
    w->fifo[w->n].a = a;
    w->fifo[w->n].b = b;
    w->fifo[w->n].late = false;
    ++w->n;
    return true;
}

void nsw_stop(nsw_t *w, uint32_t cmd_seq)
{
    if (w == NULL) {
        return;
    }
    for (unsigned k = 0; k < w->n; ++k) {
        w->fifo[k].late = true;
    }
    w->cmd_late = cmd_seq;
}

node_srv_pw_why_t nsw_cmd_gate(const nsw_t *w, uint32_t seq, node_srv_pw_why_t gate)
{
    return seq == w->cmd_late ? NODE_SRV_PW_STOP : gate;
}

void nsw_source_failed(nsw_t *w, uint16_t gen)
{
    if (w != NULL) {
        w->src_wait = true;
        w->src_gen = gen;
    }
}

bool nsw_waits(nsw_t *w, const node_srv_view_t *v)
{
    if (w == NULL || v == NULL || !w->src_wait) {
        return false;
    }
    if (v->pass_gen != w->src_gen || !v->linked || v->pol.iomcu_lost
        || !node_srv_view_pass(v)) {
        /* Read again, or nothing to wait for: the judge says the rest. */
        w->src_wait = false;
        return false;
    }
    return w->n != 0u && w->fifo[0].op == RCNODE_OP_SRV_SOURCE;
}

bool nsw_pop(nsw_t *w, node_srv_pw_why_t gate, nsw_op_t *out)
{
    if (w == NULL || out == NULL || w->n == 0u) {
        return false;
    }
    *out = w->fifo[0];
    out->gate = out->late ? NODE_SRV_PW_STOP : gate;
    --w->n;
    memmove(&w->fifo[0], &w->fifo[1], (size_t)w->n * sizeof w->fifo[0]);
    return true;
}

/**
 * @brief Whether the view's IOmcu counts: IDENTITY taken, not lost.
 * @param v The view.  @return true when the view's IOmcu counts.
 */
static bool iomcu(const node_srv_view_t *v)
{
    return v->linked && !v->pol.iomcu_lost && v->board != 0u;
}

/**
 * @brief Whether PASS is served and was read since the last IDENTITY.
 * @param v The view.  @return true when it was.
 */
static bool pass_read(const node_srv_view_t *v)
{
    return node_srv_view_pass(v) && (v->read_rows & (1u << NODE_SRV_ROW_PASS)) != 0u;
}

/**
 * @brief Channel @p k's sense window register @p r.
 * @param v The view.  @param k The channel.  @param r LINK_SX_E_*.
 * @return The register.
 */
static uint16_t sx(const node_srv_view_t *v, unsigned k, unsigned r)
{
    const uint16_t *page = k < LINK_SX_PER_PAGE ? v->win_a : v->win_b;
    return page[LINK_SX_E(k % LINK_SX_PER_PAGE, r)];
}

/**
 * @brief Whether the node or its IOmcu stands ARMED.
 * @param v The view.  @return true when either does.
 */
static bool armed(const node_srv_view_t *v)
{
    return v->pol.arm != NODE_SRV_SAFE
           || (v->linked && v->status[LINK_ST_STATE] == (uint16_t)LINK_STATE_ARMED);
}

uint16_t nsw_active(const node_srv_view_t *v)
{
    if (v == NULL || !v->linked || v->board == 0u) {
        return 0u;
    }
    nsb_out_t outs[NSB_OUTS];
    nsb_outputs(v->board, v->outputs, v->chan_cfg, nsb_cfg_read(v->read_rows), outs);
    const uint16_t progs = nsb_prog_outputs(v->board, v->prog);
    const bool has_pass = node_srv_view_pass(v);
    uint16_t m = 0u;
    for (unsigned k = 0; k < NSB_OUTS; ++k) {
        const bool pass = has_pass
                          && v->pass[LINK_PA_SOURCE(k)] == (uint16_t)LINK_PA_SRC_PASS;
        if (pass || outs[k].driver != (uint8_t)LINK_DRIVER_NONE
            || (progs & (1u << k)) != 0u) {
            m |= (uint16_t)(1u << k);
        }
    }
    return m;
}

void nsw_fill_win(const node_srv_view_t *v, const nsw_t *w, uint32_t now,
                  rcnode_srv_win_t *out)
{
    if (out == NULL) {
        return;
    }
    const rcnode_hdr_t hdr = out->hdr;
    memset(out, 0, sizeof *out);
    out->hdr = hdr;
    if (w != NULL) {
        out->num = w->num;
        if (w->ka_have) {
            /* The Bluetooth host stamps a KAT, perhaps after the pump's clock. */
            const uint32_t age = mstime_since(now, w->ka_at);
            out->ka_ms = w->ka_ms;
            out->ka_age_ms = (uint16_t)(age > UINT16_MAX ? UINT16_MAX : age);
        }
        out->op_seq = w->op_seq;
        out->op = w->op;
        out->op_res = w->op_res;
        out->op_why = w->op_why;
    }
    if (v == NULL) {
        return;
    }
    out->state = (uint8_t)v->pol.arm;
    if (v->pol.arm == NODE_SRV_SAFE && v->ask.open && !v->ask.accept) {
        out->state = RCNODE_SRV_ARM_ASK;
    }
    if (!iomcu(v)) {
        return;
    }
    uint8_t f = RCNODE_SWF_IOMCU;
    out->active = nsw_active(v);
    if ((v->win_a[LINK_SX_FLAGS] & LINK_SX_HAVE) != 0u) {
        f |= RCNODE_SWF_SENSE;
        out->swin = v->win_a[LINK_SX_WINDOW];
        if (w != NULL && w->swin_seen && w->swin == out->swin) {
            f |= RCNODE_SWF_REPEAT;
        }
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            const uint16_t fl = sx(v, k, LINK_SX_E_FLAGS);
            const uint16_t bit = (uint16_t)(1u << k);
            if ((fl & LINK_SX_E_CURRENT) != 0u) {
                out->have_i |= bit;
                out->ch[k].mean_ma = (int16_t)sx(v, k, LINK_SX_E_MEAN_MA);
                out->ch[k].max_ma = (int16_t)sx(v, k, LINK_SX_E_MAX_MA);
            }
            if ((fl & (LINK_SX_E_CLIP_HI | LINK_SX_E_CLIP_LO)) != 0u) {
                out->clip |= bit;
            }
            if ((fl & LINK_SX_E_VOLTAGE) != 0u) {
                out->have_v |= bit;
                out->ch[k].mean_mv = sx(v, k, LINK_SX_E_MEAN_MV);
            }
        }
    }
    if (node_srv_view_pass(v)) {
        f |= RCNODE_SWF_PASS;
        const uint16_t pf = v->pass[LINK_PA_FLAGS];
        f |= (pf & LINK_PA_F_LAPPED) != 0u ? RCNODE_SWF_LAPPED : 0u;
        f |= (pf & LINK_PA_F_SESSION) != 0u ? RCNODE_SWF_SESSION : 0u;
        f |= (pf & LINK_PA_F_STALL) != 0u ? RCNODE_SWF_STALL : 0u;
        f |= (pf & LINK_PA_F_NO_CAPTURE) != 0u ? RCNODE_SWF_NO_CAPTURE : 0u;
        out->lost = (uint16_t)(v->pass[LINK_PA_LOST] & RCNODE_SPT_PORTS);
        out->glitch = (uint16_t)(v->pass[LINK_PA_GLITCH] & RCNODE_SPT_PORTS);
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            const uint16_t s = v->pass[LINK_PA_SOURCE(k)];
            out->src |= (uint32_t)(s <= LINK_PA_SRC_BENCH ? s : 0u) << (2u * k);
            out->ch[k].out_us = v->pass[LINK_PA_OUT_US(k)];
            out->ch[k].in_us = v->pass[LINK_PA_IN_US(k)];
        }
    } else if (armed(v)) {
        /* Board 4 before 4.46: no capture; the commanded pulse while ARMED. */
        nsb_out_t outs[NSB_OUTS];
        nsb_outputs(v->board, v->outputs, v->chan_cfg, nsb_cfg_read(v->read_rows), outs);
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            out->ch[k].out_us = nsb_pulse_us(&outs[k], v->channels, v->chan_cfg);
        }
    }
    out->flags = f;
}

void nsw_sent(nsw_t *w, const rcnode_srv_win_t *p)
{
    if (w == NULL || p == NULL) {
        return;
    }
    ++w->num;
    keep_sent(w);
    w->swin_seen = (p->flags & RCNODE_SWF_SENSE) != 0u;
    w->swin = p->swin;
}

bool nsw_fill_pass(const node_srv_view_t *v, rcnode_srv_pass_t *out)
{
    if (v == NULL || out == NULL || !iomcu(v) || !node_srv_view_pass(v)
        || (v->read_rows & (1u << NODE_SRV_ROW_PASS_STAT)) == 0u) {
        return false;
    }
    const rcnode_hdr_t hdr = out->hdr;
    memset(out, 0, sizeof *out);
    out->hdr = hdr;
    out->glitches = v->pass_stat[LINK_PT_GLITCHES];
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        out->in[k].period_us = v->pass_stat[LINK_PT_PERIOD(k)];
        out->in[k].missed = v->pass_stat[LINK_PT_MISSED(k)];
        out->in[k].frames = v->pass_stat[LINK_PT_FRAMES(k)];
    }
    return true;
}

/**
 * @brief Whether the view has board 4's RAIL_MV: protocol 4.44 or later,
 *        POWER read.
 * @param v The view.  @return true when it has.
 */
static bool has_rail_mv(const node_srv_view_t *v)
{
    return v->board == NODE_SRV_IOMCU_BOARD_RSN9
           && v->identity[LINK_ID_PROTOCOL_MINOR] >= LINK_MINOR_RSN9_RAIL
           && (v->read_rows & (1u << NODE_SRV_ROW_POWER)) != 0u;
}

uint8_t nsw_judge_setmv(const node_srv_view_t *v, node_srv_pw_why_t gate,
                        uint16_t mv, bool hold)
{
    if (!iomcu(v)) {
        return RCNODE_SOY_NO_IOMCU;
    }
    if (!has_rail_mv(v)) {
        return RCNODE_SOY_NO_RAIL;
    }
    const uint16_t set = v->power[LINK_PW_RAIL_MV];
    if (set != 0u && mv <= set) {
        return RCNODE_SOY_OK;   /* lower or the same: the safe way, always */
    }
    if (gate != NODE_SRV_PW_OK) {
        return (uint8_t)gate;
    }
    const bool rail_on = v->power[LINK_PW_RAIL] != 0u || v->pw_rail_busy;
    return rail_on && !hold ? RCNODE_SOY_HOLD : RCNODE_SOY_OK;
}

bool nsw_can_go(const node_srv_view_t *v)
{
    return iomcu(v) && v->board == NODE_SRV_IOMCU_BOARD_RSN9
           && v->identity[LINK_ID_PROTOCOL_MINOR] >= LINK_MINOR_RSN9_RAIL;
}

bool nsw_go_mv_ok(const node_srv_view_t *v, node_srv_pw_why_t gate,
                  const nsg_go_t *go)
{
    /* The gate for each, also where a SETMV of it would be a lower one: the
     * grant is for the ON that follows. */
    bool ok = gate == NODE_SRV_PW_OK && go->mv[0] != 0u;
    for (unsigned i = 0u; i < RCNODE_GRANT_MVS && go->mv[i] != 0u; ++i) {
        ok = ok && go->mv[i] >= RCNODE_SMV_MIN && go->mv[i] <= RCNODE_SMV_MAX
             && nsw_judge_setmv(v, gate, go->mv[i], true) == RCNODE_SOY_OK;
    }
    return ok;
}

bool nsw_has_crit(const node_srv_view_t *v)
{
    return v != NULL && v->linked && v->board == NODE_SRV_IOMCU_BOARD_RSN9
           && v->identity[LINK_ID_PROTOCOL_MINOR] >= LINK_MINOR_RAIL_MA
           && (v->read_rows & (1u << NODE_SRV_ROW_POWER)) != 0u;
}

void nsw_lim_clear(nsw_lim_t *c)
{
    memset(c->ma, 0, sizeof c->ma);
    c->valid = 0u;
}

void nsw_lim_follow(nsw_lim_t *c, const node_srv_view_t *v)
{
    if (!nsw_has_crit(v) || v->id_gen != c->id_gen) {
        nsw_lim_clear(c);
        if (v != NULL) {
            c->id_gen = v->id_gen;
        }
    }
}

void nsw_lim_read(nsw_lim_t *c, const node_srv_view_t *v, bool ok,
                  const uint16_t regs[RCNODE_SRV_CH])
{
    nsw_lim_follow(c, v);
    for (unsigned k = 0; ok && k < RCNODE_SRV_CH; ++k) {
        ok = regs[k] != 0u && rcnode_trip_ma_ok(regs[k]);
    }
    if (!ok || !nsw_has_crit(v)) {
        nsw_lim_clear(c);
        return;
    }
    memcpy(c->ma, regs, sizeof c->ma);
    c->valid = (uint16_t)((1u << RCNODE_SRV_CH) - 1u);
}

void nsw_lim_wrote(nsw_lim_t *c, unsigned k, uint16_t ma, uint8_t res)
{
    if (k >= RCNODE_SRV_CH) {
        return;
    }
    const uint16_t bit = (uint16_t)(1u << k);
    if (res == RCNODE_SOR_TAKEN && rcnode_trip_ma_ok(ma)) {
        c->ma[k] = ma == 0u ? (uint16_t)RCNODE_TRIP_MA_MAX : ma;
        c->valid |= bit;
    } else {
        c->ma[k] = 0u;
        c->valid &= (uint16_t)~bit;
    }
}

bool nsw_lim_get(const nsw_lim_t *c, unsigned k, uint16_t *ma)
{
    const bool have = k < RCNODE_SRV_CH && (c->valid & (1u << k)) != 0u;
    *ma = have ? c->ma[k] : 0u;
    return have;
}

uint8_t nsw_judge_trip(const node_srv_view_t *v, node_srv_pw_why_t gate,
                       bool have, uint16_t cur, uint16_t ma)
{
    if (v == NULL || !iomcu(v)) {
        return RCNODE_SOY_NO_IOMCU;
    }
    if (!nsw_has_crit(v)) {
        return RCNODE_SOY_NO_CRIT;
    }
    if (have && cur != 0u && ma != 0u && ma <= cur) {
        return RCNODE_SOY_OK;   /* a lower limit: the safe way, always */
    }
    return gate != NODE_SRV_PW_OK ? (uint8_t)gate : RCNODE_SOY_OK;
}

uint16_t nsw_pass_back(const node_srv_view_t *v, bool *ready)
{
    *ready = false;
    if (v == NULL || !iomcu(v)) {
        return 0u;
    }
    if (v->board != NODE_SRV_IOMCU_BOARD_RSN9) {
        *ready = true;   /* board 3 keeps BENCH */
        return 0u;
    }
    if (!pass_read(v) || armed(v)) {
        return 0u;
    }
    *ready = true;
    if ((v->pass[LINK_PA_FLAGS] & LINK_PA_F_NO_CAPTURE) != 0u) {
        return 0u;
    }
    uint16_t m = 0u;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if (v->pass[LINK_PA_SOURCE(k)] == (uint16_t)LINK_PA_SRC_BENCH) {
            m |= (uint16_t)(1u << k);
        }
    }
    return m;
}

void nsw_back_arm(nsw_back_t *b)
{
    b->owed = (uint16_t)((1u << RCNODE_SRV_CH) - 1u);
    b->tried = false;
}

void nsw_back_stop(nsw_back_t *b)
{
    b->owed = 0u;
    b->tried = false;
}

uint16_t nsw_back_due(nsw_back_t *b, const node_srv_view_t *v, uint32_t now)
{
    if (b->owed == 0u) {
        return 0u;
    }
    bool ready = false;
    const uint16_t bench = nsw_pass_back(v, &ready);
    if (!ready) {
        return 0u;   /* not SAFE, PASS unread or no IOmcu: still owed */
    }
    b->owed &= bench;   /* what reads otherwise is settled */
    if (b->owed == 0u || (b->tried && !mstime_elapsed(now, b->last_ms, NSW_BACK_RETRY_MS))) {
        return 0u;
    }
    b->tried = true;
    b->last_ms = now;
    return b->owed;
}

void nsw_back_result(nsw_back_t *b, unsigned k, uint8_t res)
{
    if (k < RCNODE_SRV_CH && res != RCNODE_SOR_NO_ANSWER) {
        b->owed &= (uint16_t)~(1u << k);   /* TAKEN or the IOmcu's refusal */
    }
}

uint8_t nsw_judge_source(const node_srv_view_t *v, node_srv_pw_why_t gate,
                         uint8_t src)
{
    if (!iomcu(v)) {
        return RCNODE_SOY_NO_IOMCU;
    }
    if (!pass_read(v)) {
        return RCNODE_SOY_NO_PASS;
    }
    if (src == RCNODE_SSRC_OFF) {
        return RCNODE_SOY_OK;   /* an OFF: the IOmcu's own rule decides */
    }
    if (gate != NODE_SRV_PW_OK) {
        return (uint8_t)gate;
    }
    return armed(v) ? RCNODE_SOY_ARMED : RCNODE_SOY_OK;
}

uint8_t nsw_judge_counts(const node_srv_view_t *v, node_srv_pw_why_t gate)
{
    if (!iomcu(v)) {
        return RCNODE_SOY_NO_IOMCU;
    }
    if (!node_srv_view_pass(v)) {
        return RCNODE_SOY_NO_PASS;
    }
    return gate != NODE_SRV_PW_OK ? (uint8_t)gate : RCNODE_SOY_OK;
}

void nsw_source_regs(const node_srv_view_t *v, uint8_t src, uint16_t mask,
                     uint16_t *out)
{
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        const uint16_t s = v->pass[LINK_PA_SOURCE(k)];
        out[k] = (mask & (1u << k)) != 0u ? src : s;
    }
}

uint16_t nsw_cmd_channels(const node_srv_view_t *v, nsw_cmd_at_t *at)
{
    if (at != NULL) {
        memset(at, 0, RCNODE_SRV_CH * sizeof at[0]);
    }
    /* Without CHAN_CFG and CHAN_CFG_HI read a PWM slot's ROLE is not
     * known: it may be a throttle, so no channel takes a command. */
    if (v == NULL || !iomcu(v) || !nsb_cfg_read(v->read_rows)
        || (v->read_rows & (1u << NODE_SRV_ROW_PROG)) == 0u) {
        return 0u;
    }
    nsb_out_t outs[NSB_OUTS];
    nsb_outputs(v->board, v->outputs, v->chan_cfg, true, outs);
    const bool has_pass = node_srv_view_pass(v);
    if (has_pass && !pass_read(v)) {
        return 0u;
    }
    /* A DShot programming port is a throttle too: never commanded. */
    const uint16_t motors = nsb_prog_throttles(v->board, v->prog);
    uint16_t m = 0u;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if ((motors & (1u << k)) != 0u) {
            continue;
        }
        const bool bench = !has_pass
                           || v->pass[LINK_PA_SOURCE(k)] == (uint16_t)LINK_PA_SRC_BENCH;
        if (!bench || outs[k].driver == (uint8_t)LINK_DRIVER_NONE || outs[k].throttle
            || outs[k].channel >= LINK_CH_ALL) {
            continue;
        }
        m |= (uint16_t)(1u << k);
        if (at != NULL) {
            at[k].page = outs[k].channel < LINK_CH_COUNT ? (uint8_t)LINK_PAGE_CHANNELS
                                                         : (uint8_t)LINK_PAGE_CHANNELS_HI;
            at[k].reg = (uint8_t)(outs[k].channel % LINK_CH_COUNT);
        }
    }
    return m;
}

uint8_t nsw_cmd_send(const nsw_cmd_at_t *to, uint16_t mask, const uint16_t *cmd,
                     uint32_t at, nsw_cmd_write_t write, uint32_t (*now)(void *ctx),
                     void *ctx, uint8_t *why)
{
    static const uint8_t k_pages[2] = { LINK_PAGE_CHANNELS, LINK_PAGE_CHANNELS_HI };
    for (unsigned p = 0; p < 2u; ++p) {
        uint16_t regs[LINK_CH_COUNT];
        uint8_t have = 0u;
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            if ((mask & (1u << k)) != 0u && to[k].page == k_pages[p]) {
                regs[to[k].reg] = cmd[k];
                have |= (uint8_t)(1u << to[k].reg);
            }
        }
        for (unsigned r = 0; r < LINK_CH_COUNT;) {
            if ((have & (1u << r)) == 0u) {
                ++r;
                continue;
            }
            unsigned e = r;
            while (e + 1u < LINK_CH_COUNT && (have & (1u << (e + 1u))) != 0u
                   && e + 1u - r < LINK_CAN_REGS_PER_FRAME) {
                ++e;
            }
            /* The deadline holds for every request, not only the first. */
            if ((uint32_t)(now(ctx) - at) > RCNODE_CMD_STALE_MS) {
                *why = RCNODE_SOY_STALE;
                return RCNODE_SOR_REFUSED;
            }
            const uint8_t res = write(ctx, k_pages[p], (uint8_t)r, (uint8_t)(e - r + 1u),
                                      &regs[r], why);
            if (res != RCNODE_SOR_TAKEN) {
                return res;
            }
            r = e + 1u;
        }
    }
    return RCNODE_SOR_TAKEN;
}

uint8_t nsw_judge_cmd(const node_srv_view_t *v, node_srv_pw_why_t gate,
                      const uint16_t *cmd, uint32_t age_ms, uint16_t *mask)
{
    if (mask != NULL) {
        *mask = 0u;
    }
    if (gate != NODE_SRV_PW_OK) {
        return (uint8_t)gate;
    }
    if (age_ms > RCNODE_CMD_STALE_MS) {
        return RCNODE_SOY_STALE;
    }
    uint16_t m = nsw_cmd_channels(v, NULL);
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if (cmd[k] > RCNODE_CMD_MAX) {
            m &= (uint16_t)~(1u << k);
        }
    }
    if (m == 0u) {
        return RCNODE_SOY_NO_BENCH;
    }
    if (mask != NULL) {
        *mask = m;
    }
    return RCNODE_SOY_OK;
}
