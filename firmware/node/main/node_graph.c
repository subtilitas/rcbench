/**
 * @file node_graph.c
 * @brief The display node's graph model without hardware (node_graph.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_graph.h"

#include <stdio.h>
#include <string.h>

/** @brief The current axis' ladder, A (decision D2). */
static const int32_t k_ladder_a[NG_LADDER_N] = { 50, 100, 200, 300, 500 };

/** @brief A 40-bit accumulator count. */
#define ACC_MASK 0xFFFFFFFFFFull

void ng_init(ng_t *g)
{
    if (g == NULL) {
        return;
    }
    memset(g, 0, sizeof *g);
    g->i_hi = NG_NONE;
}

void ng_reset(ng_t *g)
{
    if (g == NULL) {
        return;
    }
    g->since_reset = 0u;
    g->i_hi = NG_NONE;
    g->above = 0u;
    g->pre_us = 0u;
    g->run = false;
    g->run_us = 0u;
    g->run_rest_mv = 0;
    g->p_peak = 0;
    g->q_steps = 0;
    g->e_steps = 0u;
}

/**
 * @brief µA to mA, rounded half away from zero.
 * @param ua The current, µA.
 * @return mA.
 */
static int32_t ua_to_ma(int32_t ua)
{
    return ua >= 0 ? (int32_t)(((int64_t)ua + 500) / 1000)
                   : -(int32_t)((-(int64_t)ua + 500) / 1000);
}

/**
 * @brief A window's power, W, rounded and clamped to an int16.
 * @param v_steps The mean voltage, 2mV steps.
 * @param i_ma    The mean current, mA.
 * @return W.
 */
static int16_t power_w(uint16_t v_steps, int32_t i_ma)
{
    /* 2mV x mA = 2µW: W = v x i / 500000. */
    const int64_t uw2 = (int64_t)v_steps * i_ma;
    int64_t w = uw2 >= 0 ? (uw2 + 250000) / 500000 : -((-uw2 + 250000) / 500000);
    if (w > INT16_MAX) {
        w = INT16_MAX;
    } else if (w < -INT16_MAX) {
        w = -INT16_MAX;
    }
    return (int16_t)w;
}

/**
 * @brief The debounce breaks: the windows in a row and what the
 *        accumulators counted during them start again.
 * @param g The model; not in a run.
 */
static void debounce_end(ng_t *g)
{
    g->above = 0u;
    g->pre_us = 0u;
    g->q_steps = 0;
    g->e_steps = 0u;
}

/**
 * @brief Put one entry into the ring.
 * @param g The model.  @param e The entry.
 */
static void ring_put(ng_t *g, const ng_win_t *e)
{
    g->ring[g->head] = *e;
    g->head = (uint16_t)((g->head + 1u) % NG_RING);
    if (g->count < NG_RING) {
        ++g->count;
    }
    if (g->since_reset < NG_RING) {
        ++g->since_reset;
    }
}

/**
 * @brief The run's part of a window: the debounce, the clock, the rest
 *        voltage and the peak power.
 * @param g  The model.
 * @param e  The window as the ring holds it.
 * @param dt µs since the window before; NG_WIN_US for the first.
 */
static void run_step(ng_t *g, const ng_win_t *e, uint64_t dt)
{
    if (g->run) {
        g->run_us += dt;
        if (e->i_mean != NG_NONE && e->p > g->p_peak) {
            g->p_peak = e->p;
        }
        return;
    }
    if (e->i_mean != NG_NONE && e->i_mean > NG_RUN_MA) {
        ++g->above;
        g->pre_us += dt;
        if (g->above >= NG_RUN_WINS) {
            /* The clock counts from the first window's start: the
             * NG_RUN_WINS windows are 100ms into the run.  The first
             * window's own length is the distance it was counted at. */
            g->run = true;
            g->run_us = g->pre_us;
            g->run_rest_mv = g->rest_mv;
            g->p_peak = 0;
            for (uint16_t k = 0u; k < NG_RUN_WINS && k < g->count; ++k) {
                const ng_win_t *r = &g->ring[(g->head + NG_RING - 1u - k) % NG_RING];
                if (r->i_mean != NG_NONE && r->p > g->p_peak) {
                    g->p_peak = r->p;
                }
            }
        }
        return;
    }
    debounce_end(g);
    if (e->v != 0u) {
        g->rest_mv = (int32_t)e->v * (int32_t)(RCNODE_V_STEP_UV / 1000u);
    }
}

void ng_window(ng_t *g, const rcnode_pwr_win_t *w)
{
    if (g == NULL || w == NULL) {
        return;
    }
    ng_win_t e = { NG_NONE, NG_NONE, 0u, 0 };
    if (w->n != 0u) {
        e.v = w->v_mean;
        if (w->i_max != RCNODE_I_NONE) {
            e.i_mean = ua_to_ma(w->i_mean);
            e.i_max = ua_to_ma(w->i_max);
            e.p = power_w(e.v, e.i_mean);
        }
    }
    uint64_t dt = NG_WIN_US;
    if (g->have_t) {
        const int32_t d = rcnode_t_diff(w->hdr.t_node, g->t_last);
        dt = d > 0 ? (uint64_t)d : 0u;
    }
    g->t_last = w->hdr.t_node;
    g->have_t = true;
    /* Windows end on 20ms steps: a longer distance means windows the
     * sampler skipped.  Each is a gap, and breaks the debounce. */
    const uint64_t skipped = dt >= NG_WIN_US ? (dt + NG_WIN_US / 2u) / NG_WIN_US - 1u : 0u;
    if (skipped > 0u) {
        const ng_win_t gap = { NG_NONE, NG_NONE, 0u, 0 };
        for (uint64_t k = 0u; k < skipped && k < NG_RING; ++k) {
            ring_put(g, &gap);
        }
        if (!g->run) {
            debounce_end(g);
            dt = NG_WIN_US;
        }
    }
    ring_put(g, &e);
    if (e.i_max != NG_NONE && (g->i_hi == NG_NONE || e.i_max > g->i_hi)) {
        g->i_hi = e.i_max;
    }
    run_step(g, &e, dt);
}

void ng_acc(ng_t *g, const rcnode_pwr_acc_t *a)
{
    const uint8_t both = RCNODE_AF_CHARGE_OK | RCNODE_AF_ENERGY_OK;
    if (g == NULL || a == NULL || (a->flags & both) != both) {
        return;
    }
    /* From the debounce's first window on: a run that the debounce then
     * confirms counts from the packet before it. */
    if ((g->run || g->above > 0u) && g->have_acc) {
        if (rcnode_acc_restarted(&g->acc, a)) {
            g->q_steps += rcnode_sext40(a->charge);
            g->e_steps += a->energy & ACC_MASK;
        } else {
            g->q_steps += rcnode_charge_delta(g->acc.charge, a->charge);
            g->e_steps += rcnode_energy_delta(g->acc.energy, a->energy);
        }
    }
    g->acc = *a;
    g->have_acc = true;
}

/**
 * @brief The ring entry @p age windows before the newest.
 * @param g   The model.
 * @param age 0 for the newest.
 * @return The entry; NULL when the ring does not hold it.
 */
static const ng_win_t *at_age(const ng_t *g, int age)
{
    if (age < 0 || age >= (int)g->count) {
        return NULL;
    }
    return &g->ring[(g->head + NG_RING - 1u - (unsigned)age) % NG_RING];
}

/**
 * @brief The first window of column @p c of @p n, counted from the oldest
 *        window on the graph.
 * @param c The column.
 * @param n The columns.
 * @return 0 to NG_SPAN.
 */
static int col_start(int c, int n)
{
    return c * NG_SPAN / n;
}

int ng_columns(const ng_t *g, int n, ng_col_t *out)
{
    if (g == NULL || out == NULL || n < 1 || n > NG_COLS_MAX) {
        return 0;
    }
    for (int c = 0; c < n; ++c) {
        const int s = col_start(c, n);
        int end = col_start(c + 1, n);
        if (end <= s) {
            end = s + 1;
        }
        ng_col_t col = { NG_NONE, NG_NONE, NG_NONE };
        for (int k = s; k < end && k < NG_SPAN; ++k) {
            const ng_win_t *e = at_age(g, NG_SPAN - 1 - k);
            if (e == NULL) {
                continue;
            }
            if (e->v != 0u) {
                const int32_t mv = (int32_t)e->v * (int32_t)(RCNODE_V_STEP_UV / 1000u);
                if (col.v == NG_NONE || mv < col.v) {
                    col.v = mv;
                }
            }
            if (e->i_mean != NG_NONE) {
                if (col.a == NG_NONE || e->i_mean > col.a) {
                    col.a = e->i_mean;
                }
                if (col.w == NG_NONE || e->p > col.w) {
                    col.w = e->p;
                }
            }
        }
        out[c] = col;
    }
    return n;
}

bool ng_peak(const ng_t *g, int n, int32_t *ma, int *col)
{
    if (g == NULL || ma == NULL || n < 1 || n > NG_COLS_MAX) {
        return false;
    }
    int lim = g->since_reset < NG_SPAN ? (int)g->since_reset : NG_SPAN;
    int best_age = -1;
    int32_t best = NG_NONE;
    for (int age = 0; age < lim; ++age) {
        const ng_win_t *e = at_age(g, age);
        if (e != NULL && e->i_max != NG_NONE && (best == NG_NONE || e->i_max > best)) {
            best = e->i_max;
            best_age = age;
        }
    }
    if (best_age < 0) {
        return false;
    }
    *ma = best;
    if (col != NULL) {
        const int k = NG_SPAN - 1 - best_age;  /* from the oldest */
        int c = (int)(((int64_t)k * n) / NG_SPAN);
        /* col_start() floors: step back while the column starts after k. */
        while (c > 0 && col_start(c, n) > k) {
            --c;
        }
        while (c < n - 1 && col_start(c + 1, n) <= k) {
            ++c;
        }
        *col = c;
    }
    return true;
}

int32_t ng_a_top(int32_t hi_ma)
{
    for (int k = 0; k < NG_LADDER_N; ++k) {
        if (hi_ma == NG_NONE || hi_ma <= k_ladder_a[k] * 1000) {
            return k_ladder_a[k] * 1000;
        }
    }
    return k_ladder_a[NG_LADDER_N - 1] * 1000;
}

void ng_axes(const ng_t *g, ng_axes_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof *out);
    out->a_top = ng_a_top(g != NULL ? g->i_hi : NG_NONE);
    out->a_bot = -(out->a_top * NG_BOTTOM_PCT / 100);
    int32_t rest = 0;
    if (g != NULL) {
        rest = g->run ? g->run_rest_mv : g->rest_mv;
    }
    if (rest > 0) {
        out->v_top = (rest + 999) / 1000 * 1000;
        out->v_bot = out->v_top - out->v_top * NG_V_SPAN_PCT / 100;
    }
    out->w_top = (int32_t)((int64_t)out->a_top * out->v_top / 1000000);
}

uint32_t ng_clock_ds(const ng_t *g)
{
    if (g == NULL || !g->run) {
        return 0u;
    }
    const uint64_t ds = g->run_us / 100000u;
    return ds > UINT32_MAX ? UINT32_MAX : (uint32_t)ds;
}

size_t ng_fmt_clock(uint32_t ds, char *buf, size_t n)
{
    if (buf == NULL || n < 8u) {
        return 0u;
    }
    const uint32_t max = 99u * 600u + 599u;
    if (ds > max) {
        ds = max;
    }
    const int len = snprintf(buf, n, "%02u:%02u.%u", (unsigned)(ds / 600u),
                             (unsigned)(ds / 10u % 60u), (unsigned)(ds % 10u));
    return len > 0 && (size_t)len < n ? (size_t)len : 0u;
}

int ng_cells(const ng_t *g)
{
    if (g == NULL || !g->run || g->run_rest_mv <= 0) {
        return 0;
    }
    const int c = (g->run_rest_mv + NG_CELL_MV - 1) / NG_CELL_MV;
    return c > 99 ? 99 : c;
}

int32_t ng_peak_w(const ng_t *g)
{
    return g != NULL && g->run ? g->p_peak : 0;
}

bool ng_totals(const ng_t *g, const ina228_cal_t *cal, int64_t *mwh,
               int64_t *mah)
{
    int64_t e = 0;
    int64_t q = 0;
    const bool ok = g != NULL && cal != NULL && g->run && g->have_acc;
    if (ok) {
        e = (int64_t)(ina228_energy_mj(cal, g->e_steps & ACC_MASK) / 3600u);
        q = ina228_charge_uc(cal, (uint64_t)g->q_steps & ACC_MASK) / 3600000;
    }
    if (mwh != NULL) {
        *mwh = e;
    }
    if (mah != NULL) {
        *mah = q;
    }
    return ok;
}
