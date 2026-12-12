/**
 * @file
 * @brief SERVO NODE's traces (srvn_graph.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "srvn_graph.h"

#include <string.h>

#include "srv_win.h"

/** @brief A bucket's length in 50ms ticks, by span. */
static const uint32_t k_ticks[SRVN_SPANS] = { 1u, 6u };

void srvn_graph_reset(srvn_graph_t *g)
{
    if (g != NULL) {
        memset(g, 0, sizeof(*g));
    }
}

/**
 * @brief One packet into one span: a new bucket when its time leaves the
 *        open one, then the bucket's means again.
 * @param b      The span.
 * @param id     The packet's bucket number.
 * @param joined The packet followed its predecessor by a step of 1.
 * @param w      The packet.
 */
static void put(srvn_span_buf_t *b, uint32_t id, bool joined,
                const rcnode_srv_win_t *w)
{
    const int slot = (int)(id % SRVN_GRAPH_N);
    if (!b->have || id != b->open) {
        memset(b->sum, 0, sizeof(b->sum));
        memset(b->cnt, 0, sizeof(b->cnt));
        b->open = id;
        b->have = true;
        b->id[slot] = id + 1u;
        b->join[slot] = joined;
    } else if (!joined) {
        b->join[slot] = false;   /* a gap inside the bucket breaks it */
    }
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        const rcnode_srv_ch_t *c = &w->ch[k];
        const bool val[SRVN_QS] = {
            (w->have_i & (1u << k)) != 0u, c->in_us != 0u, c->out_us != 0u,
            (w->have_v & (1u << k)) != 0u,
        };
        const int32_t x[SRVN_QS] = { c->mean_ma, c->in_us, c->out_us, c->mean_mv };
        for (int q = 0; q < (int)SRVN_QS; ++q) {
            if (val[q]) {
                b->sum[k][q] += x[q];
                ++b->cnt[k][q];
            }
            const int32_t m = b->cnt[k][q] != 0u ? b->sum[k][q] / b->cnt[k][q]
                                                 : SRVN_GRAPH_NONE;
            b->v[slot][k][q] = (int16_t)(m > INT16_MAX ? INT16_MAX : m);
        }
    }
}

bool srvn_graph_take(srvn_graph_t *g, const rcnode_srv_win_t *w, unsigned steps)
{
    if (g == NULL || w == NULL) {
        return false;
    }
    const uint32_t per = steps == 2u ? 2u : 1u;
    bool joined = false;
    if (g->have) {
        const uint16_t step = (uint16_t)(w->num - g->last_num);
        if (step == 0u) {
            return false;
        }
        joined = step == 1u;
        g->tick += (step <= SRV_WIN_JUMP_MAX ? step : 1u) * per;
    }
    g->have = true;
    g->last_num = w->num;
    for (int s = 0; s < (int)SRVN_SPANS; ++s) {
        put(&g->span[s], g->tick / k_ticks[s], joined, w);
    }
    return true;
}

int16_t srvn_graph_at(const srvn_graph_t *g, srvn_span_t s, unsigned k,
                      srvn_q_t q, int i, bool *join)
{
    if (join != NULL) {
        *join = false;
    }
    if (g == NULL || (unsigned)s >= SRVN_SPANS || k >= RCNODE_SRV_CH
        || (unsigned)q >= SRVN_QS || i < 0 || i >= SRVN_GRAPH_N) {
        return SRVN_GRAPH_NONE;
    }
    const srvn_span_buf_t *b = &g->span[s];
    const uint32_t back = (uint32_t)(SRVN_GRAPH_N - 1 - i);
    if (!b->have || back > b->open) {
        return SRVN_GRAPH_NONE;
    }
    const uint32_t id = b->open - back;
    const int slot = (int)(id % SRVN_GRAPH_N);
    if (b->id[slot] != id + 1u) {
        return SRVN_GRAPH_NONE;
    }
    if (join != NULL) {
        *join = b->join[slot];
    }
    return b->v[slot][k][q];
}

int srvn_graph_count(const srvn_graph_t *g, srvn_span_t s)
{
    if (g == NULL || (unsigned)s >= SRVN_SPANS || !g->span[s].have) {
        return 0;
    }
    const srvn_span_buf_t *b = &g->span[s];
    int n = 0;
    for (uint32_t back = 0u; back < SRVN_GRAPH_N && back <= b->open; ++back) {
        const uint32_t id = b->open - back;
        n += b->id[id % SRVN_GRAPH_N] == id + 1u ? 1 : 0;
    }
    return n;
}

bool srvn_graph_range(const srvn_graph_t *g, srvn_span_t s, uint16_t mask,
                      srvn_q_t q, int *lo, int *hi)
{
    bool any = false;
    int a = 0, b = 0;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if ((mask & (1u << k)) == 0u) {
            continue;
        }
        for (int i = 0; i < SRVN_GRAPH_N; ++i) {
            const int16_t v = srvn_graph_at(g, s, k, q, i, NULL);
            if (v == SRVN_GRAPH_NONE) {
                continue;
            }
            a = (!any || v < a) ? v : a;
            b = (!any || v > b) ? v : b;
            any = true;
        }
    }
    if (any && lo != NULL && hi != NULL) {
        *lo = a;
        *hi = b;
    }
    return any;
}

bool srvn_graph_held(const srvn_graph_t *g, srvn_span_t s, int i)
{
    if (g == NULL || (unsigned)s >= SRVN_SPANS || i < 0 || i >= SRVN_GRAPH_N
        || !g->span[s].have) {
        return false;
    }
    const srvn_span_buf_t *b = &g->span[s];
    const uint32_t back = (uint32_t)(SRVN_GRAPH_N - 1 - i);
    return back <= b->open
           && b->id[(b->open - back) % SRVN_GRAPH_N] == b->open - back + 1u;
}

int srvn_graph_top_ma(int max_ma)
{
    static const int k_tops[] = { 1000, 2000, 3000, 5000, 10000 };
    for (size_t i = 0; i < sizeof(k_tops) / sizeof(k_tops[0]); ++i) {
        if (max_ma <= k_tops[i]) {
            return k_tops[i];
        }
    }
    return 10000;
}
