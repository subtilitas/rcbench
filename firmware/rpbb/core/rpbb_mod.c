/**
 * @file rpbb_mod.c
 * @brief Modulator of one rpbb converter: mode selection with hysteresis,
 *        duty mapping, bootstrap refresh and sigma-delta dither.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_mod.h"

#include <string.h>

/** @brief Smallest VIN or VOUT the duty mapping divides by, V. */
#define MAP_V_FLOOR 0.1f

void rpbb_mod_default_cfg(rpbb_mod_cfg_t *cfg)
{
    cfg->buck_to_bb_pm = 900;
    cfg->bb_to_buck_pm = 860;
    cfg->bb_to_boost_pm = 1140;
    cfg->boost_to_bb_pm = 1100;
    cfg->bb_boost_duty = 0.20f;
    cfg->refresh_counts = 15;
    cfg->refresh_interval = 8;
    cfg->min_pulse_counts = 3;
    cfg->precharge_periods = 10;
}

void rpbb_mod_init(rpbb_mod_t *m, const rpbb_mod_cfg_t *cfg)
{
    memset(m, 0, sizeof *m);
    if (cfg != NULL) {
        m->cfg = *cfg;
    } else {
        rpbb_mod_default_cfg(&m->cfg);
    }
    m->mode = RPBB_MODE_BUCK;
}

rpbb_mode_t rpbb_mod_select(rpbb_mode_t cur, const rpbb_mod_cfg_t *cfg,
                            uint32_t vout_mv, uint32_t vin_mv)
{
    if (vin_mv == 0u) {
        return cur;
    }
    /* M * 1000 against a per-mille threshold, both sides in uint64. */
    const uint64_t m1000 = (uint64_t)vout_mv * 1000u;
    const uint64_t vin = vin_mv;
    switch (cur) {
    case RPBB_MODE_BUCK:
        if (m1000 > vin * cfg->bb_to_boost_pm) {
            return RPBB_MODE_BOOST;
        }
        if (m1000 > vin * cfg->buck_to_bb_pm) {
            return RPBB_MODE_BUCKBOOST;
        }
        return RPBB_MODE_BUCK;
    case RPBB_MODE_BUCKBOOST:
        if (m1000 > vin * cfg->bb_to_boost_pm) {
            return RPBB_MODE_BOOST;
        }
        if (m1000 < vin * cfg->bb_to_buck_pm) {
            return RPBB_MODE_BUCK;
        }
        return RPBB_MODE_BUCKBOOST;
    case RPBB_MODE_BOOST:
    default:
        if (m1000 < vin * cfg->bb_to_buck_pm) {
            return RPBB_MODE_BUCK;
        }
        if (m1000 < vin * cfg->boost_to_bb_pm) {
            return RPBB_MODE_BUCKBOOST;
        }
        return RPBB_MODE_BOOST;
    }
}

rpbb_mode_t rpbb_mod_update_mode(rpbb_mod_t *m, uint32_t vtarget_mv,
                                 uint32_t vout_mv, uint32_t vin_mv)
{
    const uint32_t v = vout_mv < vtarget_mv ? vout_mv : vtarget_mv;
    m->mode = rpbb_mod_select(m->mode, &m->cfg, v, vin_mv);
    return m->mode;
}

float rpbb_mod_refresh_duty(const rpbb_mod_cfg_t *cfg)
{
    if (cfg->refresh_interval == 0u) {
        return 0.0f;
    }
    return (float)cfg->refresh_counts / (float)RPBB_PWM_COUNTS /
           (float)cfg->refresh_interval;
}

/** @brief Clamp @p x to 0 .. 1. */
static float clamp01(float x)
{
    if (x < 0.0f) {
        return 0.0f;
    }
    if (x > 1.0f) {
        return 1.0f;
    }
    return x;
}

rpbb_duty_t rpbb_mod_map(const rpbb_mod_t *m, float vl, float vin, float vout)
{
    const float vi = vin < MAP_V_FLOOR ? MAP_V_FLOOR : vin;
    const float vo = vout < MAP_V_FLOOR ? MAP_V_FLOOR : vout;
    const float r = rpbb_mod_refresh_duty(&m->cfg);
    rpbb_duty_t d;
    switch (m->mode) {
    case RPBB_MODE_BUCKBOOST:
        d.dB = clamp01(m->cfg.bb_boost_duty);
        d.db = (vo * (1.0f - d.dB) + vl) / vi;
        break;
    case RPBB_MODE_BOOST:
        d.db = 1.0f - r;
        d.dB = 1.0f - (vi * d.db - vl) / vo;
        break;
    case RPBB_MODE_BUCK:
    default:
        d.dB = r;
        d.db = (vo * (1.0f - r) + vl) / vi;
        break;
    }
    d.db = clamp01(d.db);
    d.dB = clamp01(d.dB);
    return d;
}

float rpbb_mod_applied_vl(rpbb_duty_t d, float vin, float vout)
{
    return d.db * vin - (1.0f - d.dB) * vout;
}

/**
 * @brief High time of an active leg in Q10 counts, inside the minimum pulse.
 * @param m    modulator (minimum pulse)
 * @param high high-time fraction, 0 to 1
 * @return the compare value, Q10
 */
static uint32_t active_q(const rpbb_mod_t *m, float high)
{
    const float lo = (float)m->cfg.min_pulse_counts;
    const float hi = (float)RPBB_PWM_COUNTS - lo;
    float c = clamp01(high) * (float)RPBB_PWM_COUNTS;
    if (c < lo) {
        c = lo;
    }
    if (c > hi) {
        c = hi;
    }
    return (uint32_t)(c * (float)RPBB_FRAC_ONE + 0.5f);
}

void rpbb_mod_set(rpbb_mod_t *m, rpbb_duty_t d)
{
    const uint32_t full = RPBB_PWM_COUNTS << RPBB_FRAC_BITS;
    switch (m->mode) {
    case RPBB_MODE_BUCKBOOST:
        m->a_q = active_q(m, d.db);
        m->b_q = active_q(m, 1.0f - d.dB);
        break;
    case RPBB_MODE_BOOST:
        m->a_q = full;
        m->b_q = active_q(m, 1.0f - d.dB);
        break;
    case RPBB_MODE_BUCK:
    default:
        m->a_q = active_q(m, d.db);
        m->b_q = full;
        break;
    }
}

void rpbb_mod_start(rpbb_mod_t *m)
{
    m->on = true;
    m->precharge_left = m->cfg.precharge_periods;
    m->refresh_phase = 0;
    m->a_res = 0;
    m->b_res = 0;
}

void rpbb_mod_stop(rpbb_mod_t *m)
{
    m->on = false;
    m->precharge_left = 0;
    m->skipping = false;
    m->skipped = 0;
}

void rpbb_mod_skip(rpbb_mod_t *m, bool skip)
{
    if (skip == m->skipping) {
        return;
    }
    if (!skip && m->skipped >= RPBB_MOD_SKIP_PRECHARGE_PERIODS) {
        m->precharge_left = m->cfg.precharge_periods;
    }
    m->skipping = skip;
    m->skipped = 0;
}

/**
 * @brief One sigma-delta step: the whole counts of this period.
 * @param q   compare value, Q10
 * @param res residue carried between periods, Q10, below one count
 * @return whole counts
 */
static uint16_t dither(uint32_t q, uint32_t *res)
{
    const uint32_t v = q + *res;
    const uint32_t whole = v >> RPBB_FRAC_BITS;
    *res = v - (whole << RPBB_FRAC_BITS);
    return (uint16_t)whole;
}

void rpbb_mod_fill(rpbb_mod_t *m, uint32_t *words, size_t n)
{
    const uint16_t pulse =
        (uint16_t)(RPBB_PWM_COUNTS - m->cfg.refresh_counts);
    for (size_t i = 0; i < n; ++i) {
        if (m->on && m->skipping) {
            if (m->skipped < UINT32_MAX) {
                m->skipped++;
            }
            words[i] = 0u;
            continue;
        }
        if (!m->on || m->precharge_left > 0u) {
            if (m->precharge_left > 0u) {
                m->precharge_left--;
            }
            words[i] = 0u;
            continue;
        }
        uint16_t a = dither(m->a_q, &m->a_res);
        uint16_t b = dither(m->b_q, &m->b_res);
        if (m->cfg.refresh_interval > 0u && m->refresh_phase == 0u) {
            if (m->mode == RPBB_MODE_BUCK) {
                b = pulse;
            } else if (m->mode == RPBB_MODE_BOOST) {
                a = pulse;
            }
        }
        if (m->cfg.refresh_interval > 0u) {
            m->refresh_phase++;
            if (m->refresh_phase >= m->cfg.refresh_interval) {
                m->refresh_phase = 0;
            }
        }
        words[i] = rpbb_mod_word(a, b);
    }
}

uint32_t rpbb_mod_word(uint16_t a, uint16_t b)
{
    return (uint32_t)a | ((uint32_t)b << 16);
}

uint8_t rpbb_mod_status_bits(rpbb_mode_t mode)
{
    switch (mode) {
    case RPBB_MODE_BOOST:
        return 0u;
    case RPBB_MODE_BUCKBOOST:
        return 2u;
    case RPBB_MODE_BUCK:
    default:
        return 1u;
    }
}
