/**
 * @file rpbb_setpoint.c
 * @brief Soft start, slew, CDC and the OCP-delayed current limit of one
 *        rpbb converter.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_setpoint.h"

#include <string.h>

/** @brief clk_sys cycles per tick at 150MHz. */
#define TICK_CLKS 1496u
/** @brief clk_sys cycles per us at 150MHz. */
#define CLKS_PER_US 150u

uint32_t rpbb_ticks_ceil(uint32_t us)
{
    const uint64_t clks = (uint64_t)us * CLKS_PER_US;
    return (uint32_t)((clks + TICK_CLKS - 1u) / TICK_CLKS);
}

uint32_t rpbb_ticks_round(uint32_t us)
{
    const uint64_t clks = (uint64_t)us * CLKS_PER_US;
    return (uint32_t)((clks + TICK_CLKS / 2u) / TICK_CLKS);
}

void rpbb_sp_default_cfg(rpbb_sp_cfg_t *cfg)
{
    cfg->vset = 5.0f;
    cfg->sr_v_per_s = 2500.0f;
    cfg->cdc_v_per_a = 0.0f;
    cfg->ilim_a = 5.0f;
    cfg->ilim_en = true;
    cfg->ocp_delay_ticks = rpbb_ticks_ceil(128u);
}

void rpbb_sp_init(rpbb_sp_t *sp)
{
    memset(sp, 0, sizeof *sp);
    rpbb_sp_default_cfg(&sp->cfg);
}

void rpbb_sp_start(rpbb_sp_t *sp, float vout_meas)
{
    sp->active = true;
    sp->ramp = vout_meas > 0.0f ? vout_meas : 0.0f;
    if (sp->ramp > RPBB_VOUT_RATING_V) {
        sp->ramp = RPBB_VOUT_RATING_V;
    }
    sp->ss_left = rpbb_ticks_round(RPBB_SOFT_START_US);
    sp->over_ticks = 0;
    sp->limiting = false;
    sp->hold_ticks = 0;
}

void rpbb_sp_stop(rpbb_sp_t *sp)
{
    sp->active = false;
    sp->ss_left = 0;
    sp->over_ticks = 0;
    sp->limiting = false;
    sp->hold_ticks = 0;
}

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

/**
 * @brief Move the ramp one tick toward the set value.
 * @param sp   generator
 * @param vset set value inside the rating, V
 */
static void ramp_step(rpbb_sp_t *sp, float vset)
{
    if (sp->ss_left > 0u) {
        if (sp->ss_left == 1u) {
            sp->ramp = vset;
        } else {
            sp->ramp += (vset - sp->ramp) / (float)sp->ss_left;
        }
        sp->ss_left--;
        return;
    }
    const float step = sp->cfg.sr_v_per_s * RPBB_TICK_S;
    if (sp->ramp < vset) {
        sp->ramp = sp->ramp + step < vset ? sp->ramp + step : vset;
    } else if (sp->ramp > vset) {
        sp->ramp = sp->ramp - step > vset ? sp->ramp - step : vset;
    }
}

/**
 * @brief Track the OCP delay and return the output current clamp.
 * @param sp          generator
 * @param iout        estimated output current, A
 * @param loop_at_max voltage loop at its upper clamp on the last tick
 * @return the clamp, A
 */
static float current_clamp(rpbb_sp_t *sp, float iout, bool loop_at_max)
{
    float lim = RPBB_IOUT_RATING_A;
    if (sp->cfg.ilim_en) {
        lim = clampf(sp->cfg.ilim_a, 0.0f, RPBB_IOUT_RATING_A);
    }
    if (sp->limiting) {
        if (sp->hold_ticks > 0u) {
            sp->hold_ticks--;
        } else if (!loop_at_max) {
            sp->limiting = false;
            sp->over_ticks = 0;
        }
    } else if (iout > lim) {
        if (sp->over_ticks < UINT32_MAX) {
            sp->over_ticks++;
        }
        if (sp->over_ticks >= sp->cfg.ocp_delay_ticks) {
            sp->limiting = true;
            sp->hold_ticks = RPBB_OCP_HOLD_TICKS;
        }
    } else {
        sp->over_ticks = 0;
    }
    return sp->limiting ? lim : RPBB_IOUT_RATING_A;
}

float rpbb_sp_derate(float vin, float vtarget)
{
    if (vtarget <= vin || vtarget <= 0.0f) {
        return RPBB_IOUT_RATING_A;
    }
    const float lim = RPBB_BOOST_IL_MAX_A * (vin > 0.0f ? vin : 0.0f) / vtarget;
    return lim < RPBB_IOUT_RATING_A ? lim : RPBB_IOUT_RATING_A;
}

rpbb_sp_out_t rpbb_sp_step(rpbb_sp_t *sp, float iout, float vin,
                           bool loop_at_max)
{
    rpbb_sp_out_t out = { 0.0f, 0.0f, false, false, 0.0f };
    if (!sp->active) {
        return out;
    }
    const float vset = clampf(sp->cfg.vset, 0.0f, RPBB_VOUT_RATING_V);
    const float before = sp->ramp;
    ramp_step(sp, vset);
    out.dvdt = (sp->ramp - before) / RPBB_TICK_S;
    const float cdc = sp->cfg.cdc_v_per_a * (iout > 0.0f ? iout : 0.0f);
    out.vtarget = clampf(sp->ramp + cdc, 0.0f, RPBB_VOUT_RATING_V);
    out.iout_max = current_clamp(sp, iout, loop_at_max);
    const float derate = rpbb_sp_derate(vin, out.vtarget);
    if (out.iout_max > derate) {
        out.iout_max = derate;
    }
    out.soft_start = sp->ss_left > 0u;
    out.limiting = sp->limiting;
    return out;
}
