/**
 * @file node_vmodel.c
 * @brief The power node's values without a screen (node_vmodel.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_vmodel.h"

#include <stdio.h>
#include <string.h>

const char *nv_unit(int q)
{
    static const char *const k_unit[NV_Q_N] = { "V", "A", "W" };
    return q >= 0 && q < NV_Q_N ? k_unit[q] : "";
}

void nv_stats_init(nv_stats_t *s)
{
    if (s != NULL) {
        memset(s, 0, sizeof *s);
    }
}

/**
 * @brief @p num / @p den rounded half away from zero.
 * @param num The numerator.
 * @param den The denominator, above 0.
 * @return The quotient.
 */
static int64_t div_round(int64_t num, int64_t den)
{
    return num >= 0 ? (num + den / 2) / den : -((-num + den / 2) / den);
}

/**
 * @brief A 64-bit value clamped to 32 bits.
 * @param v The value.
 * @return It, clamped.
 */
static int32_t clamp32(int64_t v)
{
    if (v > INT32_MAX) {
        return INT32_MAX;
    }
    return v < INT32_MIN ? INT32_MIN : (int32_t)v;
}

void nv_stats_add(nv_stats_t *s, int32_t v_mv, int32_t i_ua)
{
    if (s == NULL) {
        return;
    }
    const int32_t q[NV_Q_N] = {
        v_mv,
        clamp32(div_round(i_ua, 1000)),
        /* mV × µA is nW. */
        clamp32(div_round((int64_t)v_mv * i_ua, 1000000)),
    };
    for (int k = 0; k < NV_Q_N; ++k) {
        nv_ext_t *e = &s->ext[k];
        if (!e->have) {
            e->have = true;
            e->lo = q[k];
            e->hi = q[k];
        } else if (q[k] < e->lo) {
            e->lo = q[k];
        } else if (q[k] > e->hi) {
            e->hi = q[k];
        }
        s->sum[k] += q[k];
    }
    ++s->n;
}

void nv_stats_window(nv_stats_t *s, const rcnode_pwr_win_t *w)
{
    if (s == NULL || w == NULL || w->n == 0u || w->i_max == RCNODE_I_NONE) {
        return;
    }
    const int32_t v_mv = (int32_t)((uint32_t)w->v_mean * (RCNODE_V_STEP_UV / 1000u));
    nv_stats_add(s, v_mv, w->i_mean);
}

void nv_stats_reset(nv_stats_t *s, int q)
{
    if (s == NULL) {
        return;
    }
    for (int k = 0; k < NV_Q_N; ++k) {
        if (q == NV_Q_N || q == k) {
            s->ext[k].have = false;
            s->ext[k].lo = 0;
            s->ext[k].hi = 0;
        }
    }
}

void nv_stats_frame(nv_stats_t *s, nv_frame_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof *out);
    if (s == NULL) {
        return;
    }
    out->ok = s->n > 0u;
    for (int k = 0; k < NV_Q_N; ++k) {
        if (out->ok) {
            out->val[k] = clamp32(div_round(s->sum[k], (int64_t)s->n));
        }
        out->ext[k] = s->ext[k];
        s->sum[k] = 0;
    }
    s->n = 0u;
}

size_t nv_fmt(int q, int32_t v, char *buf, size_t n)
{
    if (buf == NULL || n < 8u) {
        return 0u;
    }
    const int64_t a = v < 0 ? -(int64_t)v : (int64_t)v;
    const char *sign = v < 0 ? "-" : "";
    int len;
    if (q == NV_Q_V) {
        int64_t cv = v < 0 ? 0 : (a + 5) / 10;        /* 10mV steps */
        if (cv > 9999) {
            cv = 9999;
        }
        len = snprintf(buf, n, "%d.%02d", (int)(cv / 100), (int)(cv % 100));
    } else if (q == NV_Q_A) {
        int64_t da = (a + 50) / 100;                  /* 100mA steps */
        if (da > 9999) {
            da = 9999;
        }
        len = snprintf(buf, n, "%s%d.%d", da == 0 ? "" : sign,
                       (int)(da / 10), (int)(da % 10));
    } else if (q == NV_Q_W) {
        const int64_t dw = (a + 50) / 100;            /* 100mW steps */
        if (dw < 1000) {
            len = snprintf(buf, n, "%s%d.%d", dw == 0 ? "" : sign,
                           (int)(dw / 10), (int)(dw % 10));
        } else {
            int64_t w = (a + 500) / 1000;
            if (w > 99999) {
                w = 99999;
            }
            len = snprintf(buf, n, "%s%d", sign, (int)w);
        }
    } else {
        return 0u;
    }
    return len > 0 && (size_t)len < n ? (size_t)len : 0u;
}

size_t nv_fmt_unit(int q, int32_t v, char *buf, size_t n)
{
    const size_t len = nv_fmt(q, v, buf, n);
    if (len == 0u || len + 2u > n) {
        return 0u;
    }
    buf[len] = nv_unit(q)[0];
    buf[len + 1u] = '\0';
    return len + 1u;
}
