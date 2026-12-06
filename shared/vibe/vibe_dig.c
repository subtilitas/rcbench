/**
 * @file
 * @brief The digital accelerometer's path without an index (vibe_dig.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "vibe_dig.h"

#include <string.h>

/** @brief Samples handed to the demodulator in one push, at most. */
#define CHUNK 64u

void vibe_dig_cfg_default(vibe_dig_cfg_t *cfg)
{
    memset(cfg, 0, sizeof(*cfg));
    cfg->fs_hz = 3200u;
    cfg->window = 800u;
    cfg->ug_per_count_q16 = 3900u << 16;
    cfg->offset = 4096;
    /* At 3,200Hz the lowest bit is always 0 (Rev. G, "Data Formatting of
     * Upper Data Rates"): the top the part reaches is +4,094, 8,190
     * shifted; the bottom -4,096, 0 shifted. */
    cfg->adc_max = 8190u;
    /* 2g at 256 counts a g: 512 counts each side, rounded out. */
    cfg->dc_min = 4096u - 513u;
    cfg->dc_max = 4096u + 513u;
    cfg->rev_min = 5u;
    cfg->lo_mhz = 10000u;
    cfg->hi_mhz = 640000u;
}

/**
 * @brief The demodulator's report turned to the host's clock and, without
 *        a known frequency, emptied of magnitudes.  Runs inside
 *        vibe_demod_push().
 *
 * @param r    The demodulator's report.
 * @param ctx  The path.
 */
static void on_demod(const vibe_report_t *r, void *ctx)
{
    vibe_dig_t *g = ctx;
    if (g->fn == NULL) {
        return;
    }
    vibe_report_t o = *r;
    const uint64_t fs_mhz = (uint64_t)g->cfg.fs_hz * 1000u;
    if (g->rpm_x10_s == 0u) {
        o.flags = (uint16_t)((o.flags & ~(VIBE_F_VALID | VIBE_F_QUALITY
                                          | VIBE_F_INDEX_STEADY | VIBE_F_RPM_RANGE))
                             | VIBE_F_NO_INDEX);
        if (g->peak.ambig && g->rpm_hint == 0u) {
            o.flags |= VIBE_F_AMBIG;
        }
        memset(o.mag_ug, 0, sizeof(o.mag_ug));
        memset(o.phase_cdeg, 0, sizeof(o.phase_cdeg));
        o.rpm_x10 = 0u;
        o.revs = 0u;
        o.quality_pct = 0u;
        o.quality_revs = 0u;
        o.spread_pm = 0u;
    } else {
        o.rpm_x10 = (uint32_t)(((uint64_t)r->rpm_x10 * vibe_clock_rate_mhz(&g->clk)
                                + fs_mhz / 2u) / fs_mhz);
    }
    g->fn(&o, vibe_clock_time(&g->clk, g->base + r->end_sample), g->ctx);
}

/**
 * @brief Starts the demodulator at the next sample, at the rpm in use.
 *
 * @param g  The state.
 */
static void demod_start(vibe_dig_t *g)
{
    vibe_cfg_t c;
    vibe_cfg_default(&c);
    c.fs_hz = g->cfg.fs_hz;
    c.window = g->cfg.window;
    c.ug_per_count_q16 = g->cfg.ug_per_count_q16;
    c.adc_max = g->cfg.adc_max;
    c.dc_min = g->cfg.dc_min;
    c.dc_max = g->cfg.dc_max;
    c.rev_min = g->cfg.rev_min;
    c.blades = g->blades;
    vibe_demod_init(&g->d, &c, on_demod, g);
    vibe_demod_set_rpm(&g->d, g->rpm_x10_s ? g->rpm_x10_s : VIBE_DIG_IDLE_RPM_X10);
    g->base = g->samples;
}

/**
 * @brief Clears the ring and the frequency found and starts the
 *        demodulator again.
 *
 * @param g  The state.
 */
static void restart_keep_clock(vibe_dig_t *g)
{
    /* The samples the frequency was found in are gone: it is found again,
     * or taken from the panel's rpm, at the next search. */
    g->rpm_x10_s = 0u;
    memset(&g->peak, 0, sizeof(g->peak));
    g->ring_at = 0u;
    g->ring_n = 0u;
    g->to_find = VIBE_DIG_FIND_EVERY;
    demod_start(g);
}

void vibe_dig_init(vibe_dig_t *g, const vibe_dig_cfg_t *cfg, vibe_dig_fn fn, void *ctx)
{
    memset(g, 0, sizeof(*g));
    g->cfg = *cfg;
    g->fn = fn;
    g->ctx = ctx;
    vibe_peak_init(&g->pk);
    vibe_clock_init(&g->clk, cfg->fs_hz * 1000u);
    restart_keep_clock(g);
}

void vibe_dig_restart(vibe_dig_t *g)
{
    const uint32_t gaps = g->clk.gaps;
    vibe_clock_init(&g->clk, g->cfg.fs_hz * 1000u);
    g->clk.gaps = gaps;
    restart_keep_clock(g);
}

void vibe_dig_set_rpm(vibe_dig_t *g, uint32_t rpm)
{
    g->rpm_hint = rpm;
}

void vibe_dig_set_blades(vibe_dig_t *g, uint8_t blades)
{
    g->blades = blades > VIBE_BLADES_MAX ? VIBE_BLADES_MAX : blades;
    vibe_demod_set_blades(&g->d, g->blades);
}

vibe_clock_res_t vibe_dig_mark(vibe_dig_t *g, uint32_t n, uint64_t t_us)
{
    const vibe_clock_res_t res = vibe_clock_mark(&g->clk, n, t_us);
    if (res == VIBE_CLOCK_GAP) {
        restart_keep_clock(g);
    }
    return res;
}

uint32_t vibe_dig_odr_mhz(const vibe_dig_t *g)
{
    return vibe_clock_rate_mhz(&g->clk);
}

/**
 * @brief The frequency now: the peak, else the panel's rpm, else none; the
 *        demodulator follows a move.
 *
 * @param g  The state.
 */
static void choose(vibe_dig_t *g)
{
    const uint32_t fs_mhz = g->cfg.fs_hz * 1000u;
    const uint32_t odr = vibe_clock_rate_mhz(&g->clk);
    uint32_t want = 0u;
    memset(&g->peak, 0, sizeof(g->peak));
    if (g->ring_n == VIBE_PEAK_N) {
        uint32_t lo = g->cfg.lo_mhz;
        uint32_t hi = g->cfg.hi_mhz;
        if (g->rpm_hint != 0u) {
            vibe_peak_band(g->rpm_hint, VIBE_DIG_HINT_PCT, fs_mhz, odr, &lo, &hi);
        }
        for (uint32_t k = 0; k < VIBE_PEAK_N; ++k) {
            g->lin[k] = g->ring[(g->ring_at + k) % VIBE_PEAK_N];
        }
        /* Without the panel's rpm an ambiguous peak gives no frequency
         * (VIBE_F_AMBIG); with it, the band is the panel's and the peak
         * in it stands. */
        if (vibe_peak_find(&g->pk, g->lin, fs_mhz, lo, hi, g->blades, &g->peak)
                && !(g->peak.ambig && g->rpm_hint == 0u)) {
            want = (uint32_t)(((uint64_t)g->peak.f_mhz * 3u + 2u) / 5u);
        }
    }
    if (want == 0u && g->rpm_hint != 0u) {
        want = (uint32_t)(((uint64_t)g->rpm_hint * 10u * fs_mhz + odr / 2u) / odr);
    }
    if (want == 0u) {
        if (g->rpm_x10_s != 0u) {
            g->rpm_x10_s = 0u;
            vibe_demod_set_rpm(&g->d, VIBE_DIG_IDLE_RPM_X10);
        }
        return;
    }
    const uint32_t now = g->rpm_x10_s;
    const uint32_t diff = want > now ? want - now : now - want;
    if (now == 0u || diff > now / VIBE_DIG_MOVE_DIV) {
        g->rpm_x10_s = want;
        vibe_demod_set_rpm(&g->d, want);
    }
}

void vibe_dig_push(vibe_dig_t *g, const int16_t *x, size_t n)
{
    int16_t buf[CHUNK];
    while (n > 0u) {
        size_t m = n < CHUNK ? n : CHUNK;
        if (m > g->to_find) {
            m = g->to_find;
        }
        for (size_t k = 0; k < m; ++k) {
            g->ring[g->ring_at] = x[k];
            g->ring_at = (g->ring_at + 1u) % VIBE_PEAK_N;
            int32_t v = (int32_t)x[k] + g->cfg.offset;
            v = v < 0 ? 0 : (v > (int32_t)g->cfg.adc_max ? (int32_t)g->cfg.adc_max : v);
            buf[k] = (int16_t)v;
        }
        g->ring_n = g->ring_n + (uint32_t)m > VIBE_PEAK_N ? VIBE_PEAK_N
                                                         : g->ring_n + (uint32_t)m;
        g->samples += (uint32_t)m;
        g->to_find -= (uint32_t)m;
        vibe_demod_push(&g->d, buf, m);
        if (g->to_find == 0u) {
            g->to_find = VIBE_DIG_FIND_EVERY;
            choose(g);
        }
        x += m;
        n -= m;
    }
}
