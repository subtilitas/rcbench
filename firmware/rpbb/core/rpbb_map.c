/**
 * @file rpbb_map.c
 * @brief Register image to physical targets (rpbb_map.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_map.h"

int32_t rpbb_map_vset_mv(const tps55285_cfg_t *c)
{
    const uint32_t uv = c->fb ? tps55285_vout_ext_uv(c->vref, RPBB_FB_UP_OHM,
                                               RPBB_FB_BT_OHM)
                        : tps55285_vout_uv(c->vref, c->intfb);
    const uint32_t mv = uv / 1000u + (uv % 1000u >= 500u ? 1u : 0u);
    return mv > (uint32_t)RPBB_VOUT_RATING_MV ? RPBB_VOUT_RATING_MV
                                              : (int32_t)mv;
}

int32_t rpbb_map_cover_mv(int32_t vset_mv, float cdc_v_per_a)
{
    const float cdc_mv = cdc_v_per_a * RPBB_IOUT_RATING_A * 1000.0f;
    const int32_t mv = vset_mv + (int32_t)(cdc_mv + 0.5f);
    return mv > RPBB_VOUT_RATING_MV ? RPBB_VOUT_RATING_MV : mv;
}

void rpbb_map_cfg(const tps55285_cfg_t *c, rpbb_map_t *m)
{
    m->vset_mv = rpbb_map_vset_mv(c);
    m->sp.vset = (float)m->vset_mv / 1000.0f;
    /* uV/us is V/s */
    m->sp.sr_v_per_s = (float)tps55285_sr_uv_per_us(c->sr);
    m->sp.cdc_v_per_a = c->cdc_option ? (float)c->cdc * 0.020f : 0.0f;
    m->sp.ilim_a = (float)tps55285_ilim_ma(c->current_limit) / 1000.0f;
    m->sp.ilim_en = c->current_limit_en;
    m->sp.ocp_delay_ticks = rpbb_ticks_ceil(tps55285_ocp_delay_us(c->ocp_delay));
    m->oe = c->oe;
    m->fpwm = c->fpwm;
    m->dischg = c->dischg;
}
