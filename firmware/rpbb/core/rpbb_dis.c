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
 * @brief Count CLAMPk high without a break: a step that was high for at
 *        least 90% of its time counts whole, a step without any high
 *        time ends the run.
 * @param d       discharge
 * @param high_us CLAMPk high time of the step, us
 * @param dt      step time, us
 */
static void count_high(rpbb_dis_t *d, uint32_t high_us, uint32_t dt)
{
    if (high_us == 0u) {
        d->high_us = 0;
    } else if ((uint64_t)high_us * 10u >= (uint64_t)dt * 9u) {
        d->high_us += dt;
    }
    if (d->high_us > RPBB_DIS_OPEN_US) {
        d->st = RPBB_DIS_OPEN;
    }
}

/**
 * @brief Whether the next VLIM step may come.
 * @param d       discharge
 * @param vpre_mv VOUT_PRE, mV
 * @param now_us  time, us
 * @return true once the wait for the last step's clamp time has passed
 */
static bool step_due(const rpbb_dis_t *d, int32_t vpre_mv, uint32_t now_us)
{
    const uint64_t v = vpre_mv > 0 ? (uint64_t)vpre_mv : 0u;
    /* t_h x V x 8.8A / 1.8W, V in mV: x mA / (mW x 1000) */
    const uint64_t th = d->th_us > d->th_max_us ? d->th_us : d->th_max_us;
    uint64_t wait = th * v * RPBB_DIS_CLAMP_MAX_MA /
                    ((uint64_t)RPBB_DIS_POWER_MW * 1000u);
    if (d->th_max_us == 0u) {
        wait *= 2u; /* the first pulse may be part of a step */
    }
    if (wait < RPBB_DIS_STEP_MIN_US) {
        wait = RPBB_DIS_STEP_MIN_US;
    }
    return (uint64_t)(uint32_t)(now_us - d->step_us) >= wait;
}

rpbb_dis_out_t rpbb_dis_step(rpbb_dis_t *d, bool ask, int32_t vpre_mv,
                             uint32_t high_us, uint32_t now_us)
{
    rpbb_dis_out_t out = {-1, false, false, false};
    if (!ask) {
        d->st = RPBB_DIS_IDLE;
        return out;
    }
    if (d->st == RPBB_DIS_IDLE) {
        d->level_uv = (int64_t)(vpre_mv > 0 ? vpre_mv : 0) * 1000;
        d->high_us = 0;
        d->last_us = now_us;
        d->step_us = now_us;
        d->th_us = 0;
        d->th_max_us = 0;
        d->st = vpre_mv <= RPBB_DIS_END_MV ? RPBB_DIS_DIRECT : RPBB_DIS_RAMP;
    }
    const uint32_t dt = now_us - d->last_us;
    d->last_us = now_us;
    if (d->st == RPBB_DIS_RAMP || d->st == RPBB_DIS_DIRECT) {
        count_high(d, high_us, dt);
    }
    if (d->st == RPBB_DIS_RAMP) {
        d->th_us += high_us;
        /* the next step: CLAMPk low and the wait for the last one passed */
        if (high_us == 0u && step_due(d, vpre_mv, now_us)) {
            d->level_uv -= (int64_t)RPBB_DIS_STEP_MV * 1000;
            if (d->level_uv < 0) {
                d->level_uv = 0;
            }
            d->step_us = now_us;
            if (d->th_us > d->th_max_us) {
                d->th_max_us = d->th_us;
            }
            d->th_us = 0;
        }
        if (vpre_mv <= RPBB_DIS_END_MV) {
            d->st = RPBB_DIS_DIRECT;
        }
    }
    switch (d->st) {
    case RPBB_DIS_DIRECT:
        out.vlim_mv = 0;
        out.direct = true;
        out.owns_clamp = true;
        break;
    case RPBB_DIS_OPEN:
        out.vlim_mv = (int32_t)(d->level_uv / 1000);
        out.open = true;
        out.owns_clamp = true;
        break;
    default:
        out.vlim_mv = (int32_t)(d->level_uv / 1000);
        out.owns_clamp = true;
        break;
    }
    return out;
}
