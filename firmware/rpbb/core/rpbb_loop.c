/**
 * @file rpbb_loop.c
 * @brief Average-current inner loop and voltage outer loop of one rpbb
 *        converter.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_loop.h"

#include <string.h>

/** @brief 2 pi. */
#define TWO_PI 6.2831853f
/** @brief Ticks from a sample to the end of the duty it sets. */
#define SKIP_LOOKAHEAD 2
/** @brief One control tick, s: 1496 / 150MHz. */
#define TICK_S (1496.0f / 150.0e6f)

/**
 * @brief Clamp @p x to lo .. hi.
 * @param x the value
 * @param lo the least
 * @param hi the greatest; not below @p lo
 * @return the value, or the end it is past
 */
static float clampf(float x, float lo, float hi)
{
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

float rpbb_pi_step(rpbb_pi_t *pi, float err, float lo, float hi)
{
    /* The integrator's range is the clamp widened to hold 0: a clamp that
     * excludes 0 (the modulator's least vL above 0V at VOUT near 0V) must
     * not set the integrator to its edge. */
    const float ilo = lo < 0.0f ? lo : 0.0f;
    const float ihi = hi > 0.0f ? hi : 0.0f;
    pi->integ = clampf(pi->integ + pi->ki * err, ilo, ihi);
    return clampf(pi->kp * err + pi->integ, lo, hi);
}

void rpbb_loop_default_cfg(rpbb_loop_cfg_t *cfg)
{
    const float l_h = 4.7e-6f;
    /* VOUT_PRE bank 127uF plus the filter's 249uF below 21.7kHz */
    const float c_f = 376.0e-6f;
    cfg->v_div = 2;
    cfg->kp_i = TWO_PI * 5000.0f * l_h;
    cfg->ki_i = cfg->kp_i * TWO_PI * 1000.0f * TICK_S;
    cfg->kp_v = TWO_PI * 1500.0f * c_f;
    cfg->ki_v = cfg->kp_v * TWO_PI * 300.0f * TICK_S * (float)cfg->v_div;
    cfg->i_rev = -1.0f;
    cfg->k_floor = 0.05f;
    cfg->il_max = 8.0f;
    cfg->l_h = l_h;
    cfg->c_ff = c_f;
    cfg->ki_trim = TWO_PI * 20.0f * TICK_S * (float)cfg->v_div;
    cfg->trim_max = 0.5f;
}

void rpbb_loop_init(rpbb_loop_t *l, const rpbb_loop_cfg_t *cfg)
{
    memset(l, 0, sizeof *l);
    if (cfg != NULL) {
        l->cfg = *cfg;
    } else {
        rpbb_loop_default_cfg(&l->cfg);
    }
    if (l->cfg.v_div == 0u) {
        l->cfg.v_div = 1;
    }
    rpbb_loop_reset(l);
}

void rpbb_loop_reset(rpbb_loop_t *l)
{
    l->pi_i.kp = l->cfg.kp_i;
    l->pi_i.ki = l->cfg.ki_i;
    l->pi_i.integ = 0.0f;
    l->pi_v.kp = l->cfg.kp_v;
    l->pi_v.ki = l->cfg.ki_v;
    l->pi_v.integ = 0.0f;
    l->iout_ref = 0.0f;
    l->il_ref = 0.0f;
    l->trim = 0.0f;
    l->phase = 0;
    l->at_max = false;
    l->at_min = false;
    l->skip = false;
    l->skip_pfm = false;
    l->skip_ilim = false;
}

float rpbb_loop_step(rpbb_loop_t *l, const rpbb_loop_in_t *in)
{
    if (l->phase == 0u) {
        const float k = in->k_out > l->cfg.k_floor ? in->k_out : l->cfg.k_floor;
        /* the reverse clamp is an inductor current: i_rev x (1 - DB) out */
        const float lo = in->fpwm ? l->cfg.i_rev * k : 0.0f;
        const float hi = in->iout_max > lo ? in->iout_max : lo;
        /* the capacitor current a ramping target needs, outside the PI */
        float ff = l->cfg.c_ff * in->dvdt;
        ff = clampf(ff, lo, hi);
        l->iout_ref = ff + rpbb_pi_step(&l->pi_v,
                                        in->vtarget + l->trim - in->vout,
                                        lo - ff, hi - ff);
        l->at_max = l->iout_ref >= hi;
        l->at_min = l->iout_ref <= lo;
        l->skip_pfm = !in->fpwm && l->iout_ref <= 0.0f;
        l->il_ref = l->iout_ref / k;
        if (l->il_ref > l->cfg.il_max) {
            l->il_ref = l->cfg.il_max;
            l->at_max = true;
        }
        if (in->post_valid && !l->at_max && !l->at_min) {
            l->trim = clampf(l->trim + l->cfg.ki_trim *
                                           (in->vtarget - in->vout_post),
                             -l->cfg.trim_max, l->cfg.trim_max);
        }
    }
    l->phase++;
    if (l->phase >= l->cfg.v_div) {
        l->phase = 0;
    }
    /* No duty of the present mode applies the sign of vL that IL needs
     * (the least vL above 0V at VOUT near 0V; the highest below 0V right
     * after a mode change): the legs skip, and IL runs toward 0A through
     * the body diodes.  The look-ahead adds IL's change over the 2 ticks
     * from a sample to the end of the duty it sets.  The skip needs IL on
     * the far side of 0A, so at 0A one burst always runs: the output can
     * recover however small the demand is. */
    const float lookahead = l->cfg.l_h > 0.0f
                                ? TICK_S * (float)SKIP_LOOKAHEAD / l->cfg.l_h
                                : 0.0f;
    const bool too_high = in->vl_lo > 0.0f && in->il > 0.0f &&
                          in->il + in->vl_lo * lookahead > l->il_ref;
    const bool too_low = in->vl_hi < 0.0f && in->il < 0.0f &&
                         in->il + in->vl_hi * lookahead < l->il_ref;
    l->skip_ilim = too_high || too_low;
    l->skip = l->skip_pfm || l->skip_ilim;
    if (l->skip) {
        l->pi_i.integ = 0.0f;
        return 0.0f;
    }
    return rpbb_pi_step(&l->pi_i, l->il_ref - in->il, in->vl_lo, in->vl_hi);
}

void rpbb_loop_vl_range(const rpbb_mod_t *m, float vin, float vout, float *lo,
                        float *hi)
{
    const float dmin = (float)m->cfg.min_pulse_counts / (float)RPBB_PWM_COUNTS;
    const float dmax = 1.0f - dmin;
    const float r = rpbb_mod_refresh_duty(&m->cfg);
    switch (m->mode) {
    case RPBB_MODE_BOOST:
        /* vL = (1 - Db_r) VIN - (B / 187) VOUT, B / 187 in dmin .. dmax */
        *lo = (1.0f - r) * vin - dmax * vout;
        *hi = (1.0f - r) * vin - dmin * vout;
        break;
    case RPBB_MODE_BUCKBOOST:
        *lo = dmin * vin - (1.0f - m->cfg.bb_boost_duty) * vout;
        *hi = dmax * vin - (1.0f - m->cfg.bb_boost_duty) * vout;
        break;
    case RPBB_MODE_BUCK:
    default:
        *lo = dmin * vin - (1.0f - r) * vout;
        *hi = dmax * vin - (1.0f - r) * vout;
        break;
    }
}
