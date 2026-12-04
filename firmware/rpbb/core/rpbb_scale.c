/**
 * @file rpbb_scale.c
 * @brief Measurement scaling of the rpbb board (rpbb_scale.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_scale.h"

#include <math.h>

/** @brief NTC resistance at 25C and its series resistor, ohm. */
#define NTC_R0 10000.0f
/** @brief NTC B constant, K. */
#define NTC_B 3950.0f
/** @brief 25C in kelvin. */
#define T0_K 298.15f

/**
 * @brief n / d rounded half away from zero; d > 0.
 * @param n numerator
 * @param d denominator
 * @return the quotient
 */
static int32_t div_round(int64_t n, int64_t d)
{
    return (int32_t)(n >= 0 ? (n + d / 2) / d : (n - d / 2) / d);
}

void rpbb_scale_default_cfg(rpbb_scale_cfg_t *cfg)
{
    cfg->il_zero_uv[0] = RPBB_IL_ZERO_UV;
    cfg->il_zero_uv[1] = RPBB_IL_ZERO_UV;
}

int32_t rpbb_adc_pin_uv(uint16_t code)
{
    return div_round((int64_t)code * RPBB_ADC_VREF_MV * 1000, RPBB_ADC_CODES);
}

int32_t rpbb_vin_mv(uint16_t code)
{
    /* pin x (100k + 12k) / 12k */
    return div_round((int64_t)code * RPBB_ADC_VREF_MV * 112,
                     (int64_t)RPBB_ADC_CODES * 12);
}

int32_t rpbb_vpre_mv(uint16_t code)
{
    /* pin x (100k + 18k) / 18k */
    return div_round((int64_t)code * RPBB_ADC_VREF_MV * 118,
                     (int64_t)RPBB_ADC_CODES * 18);
}

int32_t rpbb_il_ma(uint16_t code, int32_t zero_uv)
{
    /* 44mV/A = 44uV/mA */
    return div_round((int64_t)rpbb_adc_pin_uv(code) - zero_uv, 44);
}

int32_t rpbb_ntc_dc(uint16_t code)
{
    if (code == 0u) {
        return RPBB_NTC_MAX_DC;
    }
    if (code >= RPBB_ADC_CODES - 1) {
        return RPBB_NTC_MIN_DC;
    }
    const float r = NTC_R0 * (float)code / (float)(RPBB_ADC_CODES - code);
    const float inv_t = 1.0f / T0_K + logf(r / NTC_R0) / NTC_B;
    const float dc = (1.0f / inv_t - 273.15f) * 10.0f;
    if (dc >= (float)RPBB_NTC_MAX_DC) {
        return RPBB_NTC_MAX_DC;
    }
    if (dc <= (float)RPBB_NTC_MIN_DC) {
        return RPBB_NTC_MIN_DC;
    }
    return (int32_t)lroundf(dc);
}

int32_t rpbb_ads_value(unsigned ch, int32_t code)
{
    const int64_t uv = rpbb_ads_uv(code);
    switch (ch) {
    case RPBB_ADS_VIN:
        return div_round(uv * 21, 1000);
    case RPBB_ADS_IIN:
        return div_round(uv, 50); /* 0.05V/A = 50uV/mA */
    case RPBB_ADS_VOUT1:
    case RPBB_ADS_VOUT2:
        return div_round(uv * 16, 1000);
    case RPBB_ADS_IOUT1:
    case RPBB_ADS_IOUT2:
        return div_round(uv, 150); /* 0.15V/A */
    case RPBB_ADS_IL1:
    case RPBB_ADS_IL2:
        return div_round(uv, 44); /* 44mV/A */
    default:
        return 0;
    }
}

void rpbb_scale_fast(const rpbb_scale_cfg_t *cfg, const rpbb_adc_codes_t *codes,
                     rpbb_fast_t *out)
{
    const uint8_t f = codes->fresh;
    if (f & (1u << RPBB_AIN_VIN)) {
        out->vin_mv = rpbb_vin_mv(codes->code[RPBB_AIN_VIN]);
    }
    if (f & (1u << RPBB_AIN_VOUT1)) {
        out->vpre_mv[0] = rpbb_vpre_mv(codes->code[RPBB_AIN_VOUT1]);
    }
    if (f & (1u << RPBB_AIN_VOUT2)) {
        out->vpre_mv[1] = rpbb_vpre_mv(codes->code[RPBB_AIN_VOUT2]);
    }
    if (f & (1u << RPBB_AIN_ISNS1)) {
        out->il_ma[0] = rpbb_il_ma(codes->code[RPBB_AIN_ISNS1],
                                   cfg->il_zero_uv[0]);
    }
    if (f & (1u << RPBB_AIN_ISNS2)) {
        out->il_ma[1] = rpbb_il_ma(codes->code[RPBB_AIN_ISNS2],
                                   cfg->il_zero_uv[1]);
    }
    if (f & (1u << RPBB_AIN_NTC1)) {
        out->temp_dc[0] = rpbb_ntc_dc(codes->code[RPBB_AIN_NTC1]);
    }
    if (f & (1u << RPBB_AIN_NTC2)) {
        out->temp_dc[1] = rpbb_ntc_dc(codes->code[RPBB_AIN_NTC2]);
    }
}

void rpbb_scale_prec(const rpbb_ads_frame_t *f, rpbb_prec_t *out)
{
    out->vin_mv = rpbb_ads_value(RPBB_ADS_VIN, f->ch[RPBB_ADS_VIN]);
    out->iin_ma = rpbb_ads_value(RPBB_ADS_IIN, f->ch[RPBB_ADS_IIN]);
    out->vout_mv[0] = rpbb_ads_value(RPBB_ADS_VOUT1, f->ch[RPBB_ADS_VOUT1]);
    out->vout_mv[1] = rpbb_ads_value(RPBB_ADS_VOUT2, f->ch[RPBB_ADS_VOUT2]);
    out->iout_ma[0] = rpbb_ads_value(RPBB_ADS_IOUT1, f->ch[RPBB_ADS_IOUT1]);
    out->iout_ma[1] = rpbb_ads_value(RPBB_ADS_IOUT2, f->ch[RPBB_ADS_IOUT2]);
    out->il_ma[0] = rpbb_ads_value(RPBB_ADS_IL1, f->ch[RPBB_ADS_IL1]);
    out->il_ma[1] = rpbb_ads_value(RPBB_ADS_IL2, f->ch[RPBB_ADS_IL2]);
    out->status = f->response;
}
