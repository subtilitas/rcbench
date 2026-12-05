/**
 * @file rpbb_dis.c
 * @brief Output discharge: VLIM ramp and direct DISCHk (rpbb_dis.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_dis.h"

#include <string.h>

void rpbb_dis_init(rpbb_dis_t *d)
{
    memset(d, 0, sizeof *d);
    d->st = RPBB_DIS_IDLE;
}

/**
 * @brief Slow the ramp to @p num / @p den of its rate, at least halving
 *        it, down to the lowest rate.
 * @param d   discharge
 * @param num numerator
 * @param den denominator
 */
static void slow(rpbb_dis_t *d, int64_t num, int64_t den)
{
    int64_t r = d->rate_mv_s / 2;
    if (den > 0 && (int64_t)d->rate_mv_s * num / den < r) {
        r = (int64_t)d->rate_mv_s * num / den;
    }
    d->rate_mv_s = r < RPBB_DIS_RATE_MIN_MV_S ? RPBB_DIS_RATE_MIN_MV_S
                                              : (int32_t)r;
}

/**
 * @brief One step of the ramp.
 * @param d       discharge
 * @param vpre_mv VOUT_PRE, mV
 * @param high_us CLAMPk high time since the last step, us
 * @param dt      time since the last step, us
 */
static void ramp(rpbb_dis_t *d, int32_t vpre_mv, uint32_t high_us,
                 uint32_t dt)
{
    if (high_us > dt) {
        high_us = dt;
    }
    if (high_us > 0u && dt > 0u && vpre_mv > 0) {
        /* loss at most 8.8A x high / dt x VOUT, in uW */
        const int64_t p_uw = (int64_t)RPBB_DIS_CLAMP_MAX_MA * high_us /
                             dt * vpre_mv;
        if (p_uw > (int64_t)RPBB_DIS_POWER_MW * 1000) {
            slow(d, (int64_t)RPBB_DIS_POWER_MW * 1000, p_uw);
            d->high_us = 0;
        }
    }
    d->high_us += high_us;
    if (d->high_us >= RPBB_DIS_CLAMP_US) {
        slow(d, 1, 2);
        d->high_us = 0;
    }
    if (high_us == 0u) {
        /* mV/s x us / 1000 = uV; the level holds while CLAMPk was high */
        d->level_uv -= (int64_t)d->rate_mv_s * dt / 1000;
        if (d->level_uv < 0) {
            d->level_uv = 0;
        }
    }
}

rpbb_dis_out_t rpbb_dis_step(rpbb_dis_t *d, bool ask, int32_t vpre_mv,
                             uint32_t high_us, uint32_t now_us)
{
    rpbb_dis_out_t out = {-1, false};
    if (!ask) {
        d->st = RPBB_DIS_IDLE;
        return out;
    }
    if (d->st == RPBB_DIS_IDLE) {
        d->level_uv = (int64_t)(vpre_mv > 0 ? vpre_mv : 0) * 1000;
        d->rate_mv_s = RPBB_DIS_RATE_MV_S;
        d->high_us = 0;
        d->last_us = now_us;
        d->st = vpre_mv <= RPBB_DIS_END_MV ? RPBB_DIS_DIRECT : RPBB_DIS_RAMP;
    }
    if (d->st == RPBB_DIS_RAMP) {
        ramp(d, vpre_mv, high_us, now_us - d->last_us);
        if (vpre_mv <= RPBB_DIS_END_MV) {
            d->st = RPBB_DIS_DIRECT;
        }
    }
    d->last_us = now_us;
    if (d->st == RPBB_DIS_DIRECT) {
        out.vlim_mv = 0;
        out.direct = true;
        return out;
    }
    out.vlim_mv = (int32_t)(d->level_uv / 1000);
    return out;
}
