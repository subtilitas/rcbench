/**
 * @file
 * @brief The servo node's log (srv_log.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "srv_log.h"
#include "srv_log_test.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void srv_log_init(srv_log_t *m)
{
    if (m != NULL) {
        memset(m, 0, sizeof(*m));
    }
}

/**
 * @brief A new log starts.
 * @param m The log.  @param by What started it.
 */
static void begin(srv_log_t *m, srv_log_by_t by)
{
    /* Ids count from 1 and wrap past 0, which means no log. */
    const uint32_t id = (m->id % UINT32_MAX) + 1u;
    const bool held = m->held, was = m->was_armed;
    const uint32_t told = m->told;
    srv_log_init(m);
    m->id = id;
    m->on = true;
    m->by = by;
    m->held = held;
    m->was_armed = was;
    m->told = told;
}

/**
 * @brief The running log ends; its counts and the logger's word stay.
 * @param m The log.
 */
static void end(srv_log_t *m)
{
    m->on = false;
}

void srv_log_step(srv_log_t *m, const srv_log_in_t *in)
{
    if (m == NULL || in == NULL) {
        return;
    }
    const bool armed = in->up && in->armed;
    if (!armed) {
        m->held = false;   /* the next ARMED time takes an auto log again */
    }
    if (m->on && !in->up) {
        end(m);
    }
    if (m->on && m->by == SRV_LOG_BY_ARM && (!armed || !in->auto_on)) {
        end(m);   /* AUTO LOGS back on in this ARMED time starts one again */
    }
    if (!m->on && armed && in->auto_on && !m->held) {
        begin(m, SRV_LOG_BY_ARM);
    }
    m->was_armed = armed;
}

srv_log_why_t srv_log_start(srv_log_t *m, const srv_log_in_t *in)
{
    if (m == NULL || in == NULL) {
        return SRV_LOG_NO_NODE;
    }
    if (m->on) {
        return SRV_LOG_RUNNING;
    }
    if (!in->up) {
        return SRV_LOG_NO_NODE;
    }
    if (!in->user_on) {
        return SRV_LOG_USER_OFF;
    }
    begin(m, SRV_LOG_BY_USER);
    return SRV_LOG_OK;
}

void srv_log_stop(srv_log_t *m)
{
    if (m == NULL || !m->on) {
        return;
    }
    if (m->by == SRV_LOG_BY_ARM || m->was_armed) {
        m->held = true;   /* this ARMED time takes no auto log after it */
    }
    end(m);
}

bool srv_log_take(srv_log_t *m, const srv_win_rec_t *r, const srv_log_io_t *io)
{
    if (m == NULL || r == NULL || io == NULL || io->post == NULL || !m->on) {
        return false;
    }
    if (m->have_num) {
        const uint16_t step = (uint16_t)(r->win.num - m->last_num);
        if (step == 0u) {
            return false;   /* the same window again */
        }
        if (step <= SRV_WIN_JUMP_MAX) {
            m->gaps += (uint32_t)(step - 1u);
        }
    }
    srv_log_tell(m, io);    /* the level before the log's first row */
    if (!m->have_t0) {
        m->have_t0 = true;
        m->t0_ms = r->ms;
    }
    m->have_num = true;
    m->last_num = r->win.num;
    const srv_log_req_t q = {
        .id = m->id,
        .user = m->by == SRV_LOG_BY_USER ? 1u : 0u,
        .t_ms = r->ms - m->t0_ms,
        .win = r->win,
    };
    m->t_ms = q.t_ms;
    if (!io->post(io->ctx, &q)) {
        ++m->dropped;
        return false;
    }
    ++m->rows;
    return true;
}

void srv_log_card(srv_log_t *m, const srv_log_card_t *c)
{
    if (m == NULL || c == NULL || c->id == 0u || c->id != m->id) {
        return;
    }
    m->card = *c;
    if (m->on && c->st >= (uint8_t)SRV_LOG_CARD_NO_CARD) {
        srv_log_stop(m);   /* no file, or a short one: this log ends */
    }
}

void srv_log_tell(srv_log_t *m, const srv_log_io_t *io)
{
    if (m == NULL || io == NULL || io->level == NULL) {
        return;
    }
    const uint32_t lv = srv_log_level(m);
    if (lv != m->told) {
        m->told = lv;
        io->level(io->ctx, lv);
    }
}

uint32_t srv_log_level(const srv_log_t *m)
{
    return (m != NULL && m->on) ? m->id : 0u;
}

/** @brief An appender over a line buffer; a cut latches. */
typedef struct {
    char  *buf;  /**< the line */
    size_t n;    /**< its size */
    size_t at;   /**< its length */
    bool   cut;  /**< it did not fit */
} line_t;

/**
 * @brief Append to a line.
 * @param l The line.  @param fmt printf's.
 */
static void add(line_t *l, const char *fmt, ...)
{
    if (l->cut) {
        return;
    }
    va_list ap;
    va_start(ap, fmt);
    const int w = vsnprintf(l->buf + l->at, l->n - l->at, fmt, ap);
    va_end(ap);
    if (w < 0 || (size_t)w >= l->n - l->at) {
        l->cut = true;
        return;
    }
    l->at += (size_t)w;
}

/**
 * @brief A line's length, 0 when it was cut.
 * @param l The line.  @return Its length.
 */
static size_t done(line_t *l)
{
    if (l->cut) {
        if (l->n > 0u) {
            l->buf[0] = '\0';
        }
        return 0u;
    }
    return l->at;
}

size_t srv_log_header(char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return 0u;
    }
    line_t l = { buf, n, 0u, false };
    add(&l, "time (ms);window;state");
    for (unsigned k = 1u; k <= RCNODE_SRV_CH; ++k) {
        add(&l, ";s%u source;s%u out (us);s%u in (us);s%u current (mA)"
                ";s%u max (mA);s%u voltage (mV)", k, k, k, k, k, k);
    }
    add(&l, "\n");
    return done(&l);
}

const char *srv_log_state(uint8_t state)
{
    switch (state) {
    case RCNODE_SRV_SAFE:      return "SAFE";
    case RCNODE_SRV_ARM_WAIT:
    case RCNODE_SRV_ARM_WRITE: return "ARMING";
    case RCNODE_SRV_ARMED:     return "ARMED";
    case RCNODE_SRV_ARM_ASK:   return "CONFIRM";
    default:                   return "";
    }
}

size_t srv_log_row(const rcnode_srv_win_t *w, uint32_t t_ms, char *buf, size_t n)
{
    if (w == NULL || buf == NULL || n == 0u) {
        return 0u;
    }
    static const char *const k_src[] = { "OFF", "PASS", "BENCH", "" };
    const bool pass = (w->flags & RCNODE_SWF_PASS) != 0u;
    line_t l = { buf, n, 0u, false };
    add(&l, "%lu;%u;%s", (unsigned long)t_ms, (unsigned)w->num,
        srv_log_state(w->state));
    for (unsigned k = 0u; k < RCNODE_SRV_CH; ++k) {
        const rcnode_srv_ch_t *c = &w->ch[k];
        const bool hi = (w->have_i & (1u << k)) != 0u;
        add(&l, ";%s", pass ? k_src[rcnode_srv_src(w->src, k) & 3u] : "");
        if (c->out_us != 0u) {
            add(&l, ";%u", (unsigned)c->out_us);
        } else {
            add(&l, ";");
        }
        if (c->in_us != 0u) {
            add(&l, ";%u", (unsigned)c->in_us);
        } else {
            add(&l, ";");
        }
        if (hi) {
            add(&l, ";%d;%d", (int)c->mean_ma, (int)c->max_ma);
        } else {
            add(&l, ";;");
        }
        if ((w->have_v & (1u << k)) != 0u) {
            add(&l, ";%u", (unsigned)c->mean_mv);
        } else {
            add(&l, ";");
        }
    }
    add(&l, "\n");
    return done(&l);
}
