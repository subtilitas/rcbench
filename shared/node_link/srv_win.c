/**
 * @file
 * @brief The servo node's channel stream on the panel (srv_win.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "srv_win.h"
#include "srv_win_test.h"

#include <string.h>

#include "bleuart.h"
#include "rcnode_sub.h"
#include "rcnode_tun.h"

_Static_assert(SRV_WIN_SLICE == BLEU_EVT_DATA, "a slice is one event");
_Static_assert(RCNODE_PKT_MAX <= SRV_WIN_SLICE, "a short packet is one slice");
_Static_assert(RCNODE_PKT_LONG <= 255u, "a packet's length fits a byte");

void srv_asm_init(srv_asm_t *a)
{
    if (a != NULL) {
        memset(a, 0, sizeof(*a));
    }
}

void srv_asm_drop(srv_asm_t *a)
{
    if (a != NULL) {
        a->have = 0u;
        a->want = 0u;
    }
}

size_t srv_asm_len(const uint8_t *data, size_t len)
{
    if (data == NULL || len == 0u) {
        return 0u;
    }
    /* RCNODE_T_SRV_TANS names its length by its answers, byte 7;
     * RCNODE_T_SRV_PAGE by its registers, byte 10. */
    if (data[0] == RCNODE_T_SRV_TANS) {
        return len > 7u ? rcnode_tans_len(data[7]) : 0u;
    }
    if (data[0] == RCNODE_T_SRV_PAGE) {
        return len > 10u ? rcnode_page_len(data[10]) : 0u;
    }
    return rcnode_len(data[0]);
}

bool srv_asm_feed(srv_asm_t *a, const uint8_t *data, size_t len,
                  uint16_t off, uint16_t note, const uint8_t **out, size_t *n)
{
    if (a == NULL || data == NULL || out == NULL || n == NULL || len == 0u) {
        return false;
    }
    if (a->have != 0u) {
        const size_t left = (size_t)a->want - a->have;
        const size_t next = left < SRV_WIN_SLICE ? left : SRV_WIN_SLICE;
        if (note == a->note && off == a->have && len == next) {
            memcpy(a->buf + a->have, data, len);
            a->have = (uint8_t)(a->have + len);
            if (a->have < a->want) {
                return false;
            }
            *out = a->buf;
            *n = a->want;
            a->have = 0u;
            ++a->joined;
            return true;
        }
        /* A slice missing: the part goes. */
        ++a->broken;
        a->have = 0u;
    }
    if (off != 0u) {
        return false;   /* the rest of a notification whose start is gone */
    }
    const size_t want = srv_asm_len(data, len);
    if (want > SRV_WIN_SLICE && want <= sizeof(a->buf) && len == SRV_WIN_SLICE) {
        memcpy(a->buf, data, len);
        a->have = (uint8_t)len;
        a->want = (uint8_t)want;
        a->note = note;
        return false;
    }
    /* One slice: a short packet, or bytes the decoder judges. */
    *out = data;
    *n = len;
    return true;
}

void srv_win_init(srv_win_t *m)
{
    if (m != NULL) {
        memset(m, 0, sizeof(*m));
    }
}

void srv_win_expect(srv_win_t *m, uint32_t now_ms)
{
    if (m == NULL) {
        return;
    }
    srv_win_init(m);
    m->expect = true;
    m->since_ms = now_ms;
    m->sec_ms = now_ms;
}

void srv_win_stop(srv_win_t *m)
{
    srv_win_init(m);
}

/**
 * @brief The count a num step adds.
 * @param m    The model.
 * @param step num less the last num, modulo 65536.
 */
static void count_step(srv_win_t *m, uint16_t step)
{
    if (step == 0u) {
        ++m->dups;
    } else if (step <= SRV_WIN_JUMP_MAX) {
        m->gaps += (uint32_t)(step - 1u);
    } else {
        ++m->restarts;
    }
}

/**
 * @brief Take an RCNODE_T_SRV_WIN.
 * @param m      The model.
 * @param w      The packet.
 * @param now_ms Its arrival, ms.
 */
static void take_win(srv_win_t *m, const rcnode_srv_win_t *w, uint32_t now_ms)
{
    if (m->have_win) {
        count_step(m, (uint16_t)(w->num - m->win.num));
    }
    if (w->ka_ms != 0u && (!m->rtt_ok || w->ka_ms != m->echo)) {
        const uint16_t rtt = (uint16_t)((uint16_t)now_ms - w->ka_ms);
        m->rtt_ok = true;
        m->echo = w->ka_ms;
        m->rtt_ms = rtt;
        m->air_ms = rtt > w->ka_age_ms ? (uint16_t)(rtt - w->ka_age_ms) : 0u;
        if (rtt > m->rtt_max_ms) {
            m->rtt_max_ms = rtt;
        }
    }
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if ((w->have_i & (1u << k)) != 0u && w->ch[k].max_ma > m->peak_ma[k]) {
            m->peak_ma[k] = w->ch[k].max_ma;
        }
    }
    if (m->wins == 0u && !m->expect) {
        m->sec_ms = now_ms;
    }
    m->win = *w;
    m->win_ms = now_ms;
    m->ring[m->wins % SRV_WIN_RING].win = *w;
    m->ring[m->wins % SRV_WIN_RING].ms = now_ms;
    m->have_win = true;
    ++m->wins;
    if ((uint32_t)(now_ms - m->sec_ms) >= 1000u) {
        m->per_s = m->sec_n;
        m->sec_n = 0u;
        m->sec_ms = now_ms;
    }
    ++m->sec_n;
}

bool srv_win_take(srv_win_t *m, const rcnode_pkt_t *p, uint32_t now_ms)
{
    if (m == NULL || p == NULL) {
        return false;
    }
    if (p->hdr.type == RCNODE_T_SRV_WIN) {
        take_win(m, &p->u.srv_win, now_ms);
        return true;
    }
    if (p->hdr.type == RCNODE_T_SRV_PASS) {
        m->pst = p->u.srv_pass;
        m->pst_ms = now_ms;
        m->have_pst = true;
        return true;
    }
    return false;
}

uint32_t srv_win_age(const srv_win_t *m, uint32_t now_ms)
{
    if (m == NULL || (!m->have_win && !m->expect)) {
        return UINT32_MAX;
    }
    /* srv_win_expect() clears the packets: a packet is always the later. */
    return now_ms - (m->have_win ? m->win_ms : m->since_ms);
}

bool srv_win_fresh(const srv_win_t *m, uint32_t now_ms)
{
    return m != NULL && m->have_win
           && (uint32_t)(now_ms - m->win_ms) < SRV_WIN_STALE_MS;
}

const srv_win_rec_t *srv_win_next(const srv_win_t *m, srv_win_cursor_t *c)
{
    if (m == NULL || c == NULL) {
        return NULL;
    }
    if (c->since_ms != m->since_ms || c->seen > m->wins) {
        c->since_ms = m->since_ms;   /* another stream: from its start */
        c->seen = 0u;
    }
    if (m->wins - c->seen > SRV_WIN_RING) {
        c->missed += m->wins - c->seen - SRV_WIN_RING;
        c->seen = m->wins - SRV_WIN_RING;
    }
    if (c->seen == m->wins) {
        return NULL;
    }
    return &m->ring[c->seen++ % SRV_WIN_RING];
}

void srv_win_reset_peaks(srv_win_t *m)
{
    if (m != NULL) {
        memset(m->peak_ma, 0, sizeof(m->peak_ma));
    }
}
