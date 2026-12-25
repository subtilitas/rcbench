/**
 * @file
 * @brief A single-servo run of the SERVO screen on a servo node port; see
 *        servo_node_run.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_node_run.h"

#include <string.h>

#include "rcnode.h"
#include "srvn_model.h"

/**
 * @brief The time from @p then to @p now, signed: a packet the view took
 *        after the frame read its clock reads as 0 or less, not as a
 *        wrapped 49 days.
 * @param now The frame's clock, ms.  @param then The earlier time, ms.
 * @return ms, negative when @p then is after @p now.
 */
static int32_t elapsed(uint32_t now, uint32_t then)
{
    return (int32_t)(now - then);
}

snr_gap_t snr_gap_judge(uint32_t gap_ms, uint32_t period_ms, bool late_any,
                        uint32_t since_late_ms)
{
    if (gap_ms >= SNR_STALE_MS) {
        return SNR_GAP_STALE;
    }
    if (gap_ms < 2u * period_ms + SNR_LATE_EXTRA_MS) {
        return SNR_GAP_OK;
    }
    return (late_any && since_late_ms < SNR_LATE_EVERY_MS) ? SNR_GAP_TWICE
                                                           : SNR_GAP_LATE;
}

uint8_t snr_stall_answer(const srv_view_t *v, uint8_t *rule, bool *seq_ok,
                         uint8_t *seq)
{
    if (!srvn_win(v) || *rule == 0u) {
        return 0u;
    }
    const rcnode_srv_win_t *w = &v->w.win;
    if (w->op != RCNODE_OP_SRV_STALL || (*seq_ok && w->op_seq == *seq)) {
        return 0u;
    }
    if (w->op_res == RCNODE_SOR_TAKEN && w->op_why >= 1u
        && w->op_why <= RCNODE_SRV_CH) {
        return w->op_why;   /* a stall stop */
    }
    if (*rule == 1u) {
        *rule = w->op_res == RCNODE_SOR_TAKEN ? 2u : 3u;
        *seq = w->op_seq;
        *seq_ok = true;
    }
    return 0u;
}

uint8_t snr_stall_wins(uint32_t ms, uint32_t period_ms)
{
    const uint32_t p = period_ms != 0u ? period_ms : RCNODE_SRV_WIN_MS;
    uint32_t n = (ms + p - 1u) / p;
    if (n < 1u) {
        n = 1u;
    }
    return (uint8_t)(n > SNR_STALL_WINS_MAX ? SNR_STALL_WINS_MAX : n);
}

/**
 * @brief A request to the node.
 * @param r The run.  @param kind The request.  @param on Its on.
 * @param a Its a.  @param b Its b.
 */
static void ask(const snr_t *r, srvn_req_kind_t kind, uint8_t on, uint16_t a,
                uint16_t b)
{
    if (r->io.ask != NULL) {
        r->io.ask(r->io.ctx, kind, on, a, b);
    }
}

/**
 * @brief The stream's period, ms.
 * @param v The view.  @return 50 or 100.
 */
static uint32_t period_ms(const srv_view_t *v)
{
    return (v != NULL && v->win_steps == 2u) ? 2u * RCNODE_SRV_WIN_MS
                                             : RCNODE_SRV_WIN_MS;
}

void snr_init(snr_t *r, const snr_io_t *io)
{
    if (r == NULL) {
        return;
    }
    memset(r, 0, sizeof(*r));
    if (io != NULL) {
        r->io = *io;
    }
}

bool snr_start(snr_t *r, unsigned port, uint16_t stall_ma, uint32_t stall_ms,
               const snr_in_t *in, uint32_t now_ms)
{
    if (r == NULL || r->on || port < 1u || port > RCNODE_SRV_CH
        || stall_ma == 0u || stall_ma > SNR_STALL_MA_MAX || in == NULL
        || !srvn_win(in->v)) {
        return false;
    }
    const srv_view_t *v = in->v;
    const snr_io_t io = r->io;
    const uint32_t errors = r->errors;
    const uint8_t err_end = r->err_end;
    memset(r, 0, sizeof(*r));
    r->io = io;
    r->errors = errors;
    r->err_end = err_end;
    r->on = true;
    r->port = (uint8_t)port;
    r->stall_ma = stall_ma;
    /* The node counts its 50ms sense windows, whatever rate the stream
     * sends them at. */
    r->stall_wins = snr_stall_wins(stall_ms, RCNODE_SRV_WIN_MS);
    r->trips0 = v->trips;
    r->sess0 = in->sessions;
    r->start_ms = now_ms;
    /* Packets already in the view are from before the start. */
    while (srv_win_next(&v->w, &r->cur) != NULL) {
    }
    r->stall_seq = v->w.win.op_seq;
    r->stall_seq_ok = true;
    r->stall_rule = 1u;
    ask(r, SRVN_REQ_STALL, r->stall_wins, (uint16_t)(1u << (port - 1u)),
        stall_ma);
    return true;
}

/**
 * @brief The run ends: the stall rule ended, and for every end but DONE
 *        SAFE, the port OFF and the rail OFF.
 *        Every end but the operator's (USER), the panel's STOP, a SAFE or
 *        an OFF of the rail or port while an ask waits, and DONE
 *        is an error, as servo_test_abort_error() classes its abort, and
 *        so is ENGINE, the run's own engine's error: the panel latches
 *        STOP for it and shows the run's alert.
 * @param r The run.  @param why The end.
 */
static void finish(snr_t *r, snr_end_t why)
{
    const bool error = why == SNR_END_ENGINE
                       || servo_test_abort_error(snr_abort_of(why));
    if (!r->on) {
        return;
    }
    r->on = false;
    r->end = (uint8_t)why;
    if (r->stall_rule != 0u) {
        ask(r, SRVN_REQ_STALL, 0u, 0u, 0u);   /* the rule ends */
    }
    if (why != SNR_END_DONE) {
        ask(r, SRVN_REQ_SAFE, 0u, 0u, 0u);
        ask(r, SRVN_REQ_PORT, 0u, (uint16_t)(1u << (r->port - 1u)), 0u);
        ask(r, SRVN_REQ_RAIL, 0u, 0u, 0u);
    }
    if (error) {
        ++r->errors;
        r->err_end = (uint8_t)why;
    }
}

void snr_stop(snr_t *r, snr_end_t why)
{
    if (r != NULL && why != SNR_END_NONE) {
        finish(r, why);
    }
}

bool snr_running(const snr_t *r)
{
    return r != NULL && r->on;
}

/**
 * @brief The panel's stall judgment of one sense window.
 *
 * The row counts the windows the panel received, each once: a window
 * that follows the last taken one (swin one on) adds 1; after a window
 * the stream did not carry (100ms packets carry every second one) the
 * row starts again at 1, as the panel cannot read the window between.
 * @param r The run.  @param ch The port's channel.  @param expect The run
 *        expects the node ARMED.  @param swin The window's number.
 * @return true when it ends the run.
 */
static bool stall_judge(snr_t *r, const rcnode_srv_ch_t *ch, bool expect,
                        uint16_t swin)
{
    const bool next = r->have_swin && (uint16_t)(swin - r->last_swin) == 1u;
    r->have_swin = true;
    r->last_swin = swin;
    /* The signed mean, as the node's rule takes it: a negative current is
     * no stall there either. */
    if (!expect || (int32_t)ch->mean_ma < (int32_t)r->stall_ma) {
        r->stall_row = 0u;
        return false;
    }
    const uint32_t row = next ? (uint32_t)r->stall_row + 1u : 1u;
    r->stall_row = (uint8_t)(row > UINT8_MAX ? UINT8_MAX : row);
    return r->stall_row >= (unsigned)r->stall_wins + SNR_STALL_EXTRA;
}

size_t snr_windows(snr_t *r, const snr_in_t *in, uint32_t now_ms,
                   servo_test_win_t *out, size_t max)
{
    (void)now_ms;
    if (r == NULL || in == NULL || in->v == NULL) {
        return 0u;
    }
    const srv_view_t *v = in->v;
    size_t n = 0u;
    const srv_win_rec_t *rec;
    while ((rec = srv_win_next(&v->w, &r->cur)) != NULL) {
        if (!r->on) {
            continue;               /* ended: passed by */
        }
        if (r->have_win) {
            const int32_t d = elapsed(rec->ms, r->last_ms);
            const uint32_t gap = d > 0 ? (uint32_t)d : 0u;
            const int32_t dl = elapsed(rec->ms, r->late_ms);
            const uint16_t step = (uint16_t)(rec->win.num - r->last_num);
            if (step > 1u && step < 0x8000u) {
                r->lost += (uint32_t)(step - 1u);
                r->stall_row = 0u;  /* no row across a lost window */
            }
            if (gap > r->longest_ms) {
                r->longest_ms = gap;
            }
            switch (snr_gap_judge(gap, period_ms(v), r->late_any,
                                  dl > 0 ? (uint32_t)dl : 0u)) {
            case SNR_GAP_STALE:
                finish(r, SNR_END_STREAM);
                return 0u;
            case SNR_GAP_TWICE:
                finish(r, SNR_END_LATE);
                return 0u;
            case SNR_GAP_LATE:
                r->late_any = true;
                r->late_ms = rec->ms;
                ++r->lates;
                break;
            default:
                break;
            }
        }
        r->have_win = true;
        r->last_ms = rec->ms;
        r->last_num = rec->win.num;
        const rcnode_srv_win_t *w = &rec->win;
        if ((w->flags & RCNODE_SWF_SENSE) == 0u
            || (w->flags & RCNODE_SWF_REPEAT) != 0u) {
            continue;               /* no new sense window in it */
        }
        const unsigned k = (unsigned)r->port - 1u;
        const rcnode_srv_ch_t *ch = &w->ch[k];
        const bool cur = (w->have_i & (1u << k)) != 0u;
        if (!cur) {
            r->stall_row = 0u;      /* no reading: the row starts again, as
                                       the node's (node_srv_stall.c) */
        } else if (stall_judge(r, ch, in->expect_armed, w->swin)) {
            finish(r, SNR_END_STALL_P);
            return 0u;
        }
        if (out == NULL || n >= max) {
            continue;
        }
        /* A clipped sample is not in the currents: the window carries it
         * as the engines' clipped, also without a sample that is not. */
        const bool clip = (w->clip & (1u << k)) != 0u;
        servo_test_win_t *o = &out[n++];
        memset(o, 0, sizeof(*o));
        o->number   = w->swin;
        o->current  = cur || clip;
        o->clipped  = clip ? 1u : 0u;
        o->voltage  = (w->have_v & (1u << k)) != 0u;
        o->mean_ma  = cur ? ch->mean_ma : 0;
        o->max_ma   = cur ? ch->max_ma : 0;
        o->min_ma   = o->mean_ma;
        o->mean_mv  = o->voltage ? ch->mean_mv : 0u;
        o->min_mv   = o->mean_mv;
        o->taken_ms = rec->ms;
        ++r->wins;
    }
    return n;
}

/**
 * @brief What ends the run while the comparison's ask waits: the node is
 *        SAFE there, so leaving ARMED tells nothing.
 * @param r  The run.  @param in What it watches; a view that is up.
 * @return the end, SNR_END_NONE for none
 */
static snr_end_t ask_watch(snr_t *r, const snr_in_t *in)
{
    const srv_view_t *v = in->v;
    if (!in->ask) {
        r->asked = false;
        return SNR_END_NONE;
    }
    if (!r->asked) {
        r->asked   = true;
        r->safe0   = v->safe_asks;
        r->errs0   = v->node_errs;
        r->powered = false;
    }
    const bool on = (v->f.flags & RCNODE_SF_RAIL) != 0u
                    && (v->f.port_on & (1u << (r->port - 1u))) != 0u;
    r->powered = r->powered || on;
    if (v->node_errs != r->errs0
        || (v->f.flags & RCNODE_SF_IOMCU_LOST) != 0u) {
        return SNR_END_NODE;
    }
    if (v->safe_asks != r->safe0) {
        return SNR_END_SAFE;
    }
    return r->powered && !on ? SNR_END_RAIL : SNR_END_NONE;
}

snr_end_t snr_watch(snr_t *r, const snr_in_t *in, uint32_t now_ms)
{
    if (r == NULL || !r->on) {
        return SNR_END_NONE;
    }
    const srv_view_t *v = (in != NULL) ? in->v : NULL;
    const uint8_t ch = (v != NULL) ? snr_stall_answer(v, &r->stall_rule,
                                                      &r->stall_seq_ok,
                                                      &r->stall_seq)
                                   : 0u;
    if (v == NULL || !srvn_up(v)) {
        finish(r, SNR_END_LINK);
    } else if (ch != 0u) {
        finish(r, SNR_END_STALL);
    } else if (srvn_stopped_there(v)) {
        finish(r, SNR_END_NSTOP);   /* the panel's own latches after it */
    } else if (v->stopped) {
        finish(r, SNR_END_STOP);
    } else if (in->sessions != r->sess0) {
        finish(r, SNR_END_SESSION);
    } else if (v->trips != r->trips0) {
        finish(r, SNR_END_TRIP);
    } else if (!srvn_win(v)
               || (r->have_win
                   && elapsed(now_ms, r->last_ms) >= (int32_t)SNR_STALE_MS)
               || (!r->have_win
                   && elapsed(now_ms, r->start_ms) >= (int32_t)SNR_STALE_MS)) {
        finish(r, SNR_END_STREAM);
    } else if (in->expect_armed && v->f.arm != RCNODE_SRV_ARMED) {
        finish(r, SNR_END_LEFT);
    } else {
        const snr_end_t end = ask_watch(r, in);
        if (end != SNR_END_NONE) {
            finish(r, end);
        }
    }
    return r->on ? SNR_END_NONE : (snr_end_t)r->end;
}

servo_test_abort_t snr_abort_of(snr_end_t end)
{
    switch (end) {
    case SNR_END_USER:    return SERVO_TEST_AB_OPERATOR;
    case SNR_END_STOP:    return SERVO_TEST_AB_STOP;
    case SNR_END_LINK:
    case SNR_END_STREAM:  return SERVO_TEST_AB_SNODE_LOST;
    case SNR_END_LATE:    return SERVO_TEST_AB_SNODE_LATE;
    case SNR_END_LEFT:    return SERVO_TEST_AB_SNODE_LEFT;
    case SNR_END_STALL:   return SERVO_TEST_AB_SNODE_STALL;
    case SNR_END_STALL_P: return SERVO_TEST_AB_STALL;
    case SNR_END_SESSION: return SERVO_TEST_AB_SNODE_SESSION;
    case SNR_END_TRIP:    return SERVO_TEST_AB_TRIPPED;
    case SNR_END_SAFE:    return SERVO_TEST_AB_SNODE_SAFE;
    case SNR_END_NODE:    return SERVO_TEST_AB_SNODE_ERROR;
    case SNR_END_RAIL:    return SERVO_TEST_AB_SUPPLY_OFF;
    case SNR_END_NSTOP:   return SERVO_TEST_AB_SNODE_STOP;
    default:              return SERVO_TEST_AB_NONE;
    }
}
