/**
 * @file rpbb_limits.c
 * @brief Limit DAC levels and their order (rpbb_limits.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_limits.h"

#include "rpbb_fault.h"

/**
 * @brief The firmware overvoltage threshold of a target, as rpbb_fault.c
 *        holds it: 115% of the target, never under 1.0V.
 * @param target_mv target, mV; below 0 counts as 0
 * @return threshold, mV (rounded down)
 */
static int64_t ovp_mv(int64_t target_mv)
{
    const int64_t t = target_mv > 0 ? target_mv : 0;
    const int64_t thr = t * RPBB_OVP_PCT / 100;
    return thr < RPBB_OVP_FLOOR_MV ? RPBB_OVP_FLOOR_MV : thr;
}

/**
 * @brief Code of a DAC output voltage, rounded, 0 to 4095.
 * @param uv output, uV
 * @return code
 */
static uint16_t code_of_uv(int64_t uv)
{
    if (uv <= 0) {
        return 0;
    }
    const int64_t code = (uv * 4096 + RPBB_DAC_VREF_UV / 2u) / RPBB_DAC_VREF_UV;
    return code > 4095 ? (uint16_t)4095 : (uint16_t)code;
}

uint16_t rpbb_ilim_code(int32_t ilim_ma, int32_t zero_uv)
{
    int32_t ma = ilim_ma;
    if (ma > RPBB_ILIM_MAX_MA) {
        ma = RPBB_ILIM_MAX_MA;
    }
    if (ma < 0) {
        ma = 0;
    }
    /* 44mV/A = 44uV/mA */
    return code_of_uv((int64_t)zero_uv + (int64_t)ma * 44);
}

uint16_t rpbb_vlim_code(int32_t vlim_mv)
{
    /* VOUT_PRE x 18 / 118 at the comparator, in uV */
    return code_of_uv(((int64_t)vlim_mv * 18000 + 59) / 118);
}

int32_t rpbb_vlim_mv(int32_t target_mv)
{
    const int64_t t = target_mv > 0 ? target_mv : 0;
    int64_t margin = t * RPBB_VLIM_MARGIN_PCT / 100;
    if (margin < RPBB_VLIM_MARGIN_MV) {
        margin = RPBB_VLIM_MARGIN_MV;
    }
    const int64_t v = ovp_mv(t) + margin;
    return v > RPBB_VLIM_MAX_MV ? RPBB_VLIM_MAX_MV : (int32_t)v;
}

void rpbb_vlim_track_init(rpbb_vlim_track_t *t)
{
    t->vlim_mv = 0;
    t->valid = false;
}

int32_t rpbb_vlim_track(rpbb_vlim_track_t *t, int32_t final_mv,
                        int32_t now_mv, int32_t vpre_mv)
{
    const int32_t hi = final_mv > now_mv ? final_mv : now_mv;
    const int32_t want = rpbb_vlim_mv(hi);
    if (!t->valid || want >= t->vlim_mv) {
        t->vlim_mv = want;
        t->valid = true;
    } else if ((int64_t)vpre_mv <= ovp_mv(hi)) {
        /* falling: only once VOUT_PRE is at or below the firmware
         * threshold of the lower target */
        t->vlim_mv = want;
    }
    return t->vlim_mv;
}

void rpbb_limit_codes(uint16_t codes[4], const int32_t ilim_ma[2],
                      const int32_t zero_uv[2], const int32_t vlim_mv[2])
{
    codes[RPBB_DAC_ILIM1] = rpbb_ilim_code(ilim_ma[0], zero_uv[0]);
    codes[RPBB_DAC_VLIM1] = rpbb_vlim_code(vlim_mv[0]);
    codes[RPBB_DAC_ILIM2] = rpbb_ilim_code(ilim_ma[1], zero_uv[1]);
    codes[RPBB_DAC_VLIM2] = rpbb_vlim_code(vlim_mv[1]);
}
