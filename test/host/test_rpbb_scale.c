/**
 * @file test_rpbb_scale.c
 * @brief Measurement scaling of the rpbb board
 *        (firmware/rpbb/core/rpbb_scale.c).
 *
 * Under test, with the schematic's values: ADC pin voltage at 0, mid and
 * full scale (3.000V reference, 4096 codes); VIN through 100kOhm / 12kOhm
 * (28.0V full scale); VOUT_PRE through 100kOhm / 18kOhm (19.7V); the
 * CC6905 at 44mV/A around a calibrated zero, both signs; the NTC divider
 * at 25C, 110C (the overtemperature threshold), short and open; every
 * ADS131M08 channel at half scale (VIN x 21, IIN 0.05V/A, VOUT x 16,
 * IOUT 0.15V/A, IL 44mV/A); only fresh channels updated.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "rpbb_scale.h"

TEST_CASE(adc_pin_voltage)
{
    CHECK_EQ(rpbb_adc_pin_uv(0), 0);
    CHECK_EQ(rpbb_adc_pin_uv(2048), 1500000);
    CHECK_EQ(rpbb_adc_pin_uv(4095), 2999268); /* 3.000V - 1 code */
    CHECK_EQ(rpbb_adc_pin_uv(1), 732);        /* 732.4uV */
}

TEST_CASE(dividers_of_vin_and_vout_pre)
{
    /* 1.5V at the pin: VIN 1.5 x 112 / 12 = 14.000V */
    CHECK_EQ(rpbb_vin_mv(2048), 14000);
    CHECK_EQ(rpbb_vin_mv(4095), 27993);       /* full scale 28.0V */
    CHECK_EQ(rpbb_vin_mv(0), 0);
    /* 22.5V (input OVP) is code 3291.4: 22.5V lies between two codes */
    CHECK(rpbb_vin_mv(3291) < 22500 && rpbb_vin_mv(3292) > 22500);
    /* 1.5V at the pin: VOUT_PRE 1.5 x 118 / 18 = 9.833V */
    CHECK_EQ(rpbb_vpre_mv(2048), 9833);
    CHECK_EQ(rpbb_vpre_mv(4095), 19662);      /* full scale 19.7V */
    /* 15V reads within one code (4.8mV) */
    CHECK(rpbb_vpre_mv(3124) <= 15000 && rpbb_vpre_mv(3125) >= 15000);
}

TEST_CASE(hall_current_44mv_per_amp)
{
    /* 1.5V against 1.65V: -150mV / 44mV/A = -3.409A */
    CHECK_EQ(rpbb_il_ma(2048, RPBB_IL_ZERO_UV), -3409);
    /* 2.97V, the top of the linear range: +30.0A */
    CHECK_EQ(rpbb_il_ma(4055, RPBB_IL_ZERO_UV), 29999);
    /* 0.33V, the bottom: -30.0A */
    CHECK_EQ(rpbb_il_ma(451, RPBB_IL_ZERO_UV), -29993);
    /* the zero is a calibration value: 1.6406V measured at 0A */
    CHECK_EQ(rpbb_il_ma(2240, rpbb_adc_pin_uv(2240)), 0);
    CHECK_EQ(rpbb_il_ma(2241, rpbb_adc_pin_uv(2240)), 17); /* 16.6mA a code */
    rpbb_scale_cfg_t cfg;
    rpbb_scale_default_cfg(&cfg);
    CHECK_EQ(cfg.il_zero_uv[0], 1650000);
    CHECK_EQ(cfg.il_zero_uv[1], 1650000);
}

TEST_CASE(ntc_divider)
{
    /* R = 10k at code 2048: 25.0C */
    CHECK_EQ(rpbb_ntc_dc(2048), 250);
    /* 110C: R = 10k x exp(3950 x (1/383.15 - 1/298.15)) = 529.4Ohm,
     * code 4096 x 529.4 / 10529.4 = 205.9 */
    CHECK(rpbb_ntc_dc(206) <= 1100 && rpbb_ntc_dc(205) > 1100);
    CHECK_NEAR(rpbb_ntc_dc(206), 1100, 6);
    /* colder is a higher code */
    CHECK(rpbb_ntc_dc(3000) < rpbb_ntc_dc(2048));
    CHECK_EQ(rpbb_ntc_dc(0), RPBB_NTC_MAX_DC);    /* short: hot, trips */
    CHECK_EQ(rpbb_ntc_dc(4095), RPBB_NTC_MIN_DC); /* open */
    CHECK_EQ(rpbb_ntc_dc(4094), RPBB_NTC_MIN_DC); /* -87C clamps */
    CHECK_EQ(rpbb_ntc_dc(1), RPBB_NTC_MAX_DC);    /* 2.4Ohm clamps */
}

TEST_CASE(ads_channels_at_half_scale)
{
    const int32_t half = 0x400000; /* 0.600V */
    CHECK_EQ(rpbb_ads_value(RPBB_ADS_VIN, half), 12600);
    CHECK_EQ(rpbb_ads_value(RPBB_ADS_IIN, half), 12000);
    CHECK_EQ(rpbb_ads_value(RPBB_ADS_VOUT1, half), 9600);
    CHECK_EQ(rpbb_ads_value(RPBB_ADS_VOUT2, half), 9600);
    CHECK_EQ(rpbb_ads_value(RPBB_ADS_IOUT1, half), 4000);
    CHECK_EQ(rpbb_ads_value(RPBB_ADS_IOUT2, half), 4000);
    CHECK_EQ(rpbb_ads_value(RPBB_ADS_IL1, half), 13636);
    CHECK_EQ(rpbb_ads_value(RPBB_ADS_IL2, -half), -13636);
    CHECK_EQ(rpbb_ads_value(8, half), 0);
    /* full scale */
    CHECK_EQ(rpbb_ads_value(RPBB_ADS_VIN, 0x7FFFFF), 25200);
    CHECK_EQ(rpbb_ads_value(RPBB_ADS_VOUT1, 0x7FFFFF), 19200);
    CHECK_EQ(rpbb_ads_value(RPBB_ADS_IOUT1, 0x7FFFFF), 8000);
    CHECK_EQ(rpbb_ads_value(RPBB_ADS_IIN, 0x7FFFFF), 24000);
    CHECK_EQ(rpbb_ads_value(RPBB_ADS_IL1, -0x800000), -27273);

    rpbb_ads_frame_t f;
    memset(&f, 0, sizeof f);
    for (unsigned c = 0; c < 8; ++c) {
        f.ch[c] = half;
    }
    f.response = 0x05FF;
    rpbb_prec_t p;
    rpbb_scale_prec(&f, &p);
    CHECK_EQ(p.vin_mv, 12600);
    CHECK_EQ(p.iin_ma, 12000);
    CHECK_EQ(p.vout_mv[0], 9600);
    CHECK_EQ(p.vout_mv[1], 9600);
    CHECK_EQ(p.iout_ma[0], 4000);
    CHECK_EQ(p.iout_ma[1], 4000);
    CHECK_EQ(p.il_ma[0], 13636);
    CHECK_EQ(p.il_ma[1], 13636);
    CHECK_EQ(p.status, 0x05FF);
}

TEST_CASE(only_fresh_channels_update)
{
    rpbb_scale_cfg_t cfg;
    rpbb_scale_default_cfg(&cfg);
    rpbb_adc_codes_t codes;
    memset(&codes, 0, sizeof codes);
    for (unsigned c = 0; c < RPBB_AIN_COUNT; ++c) {
        codes.code[c] = 2048;
    }
    rpbb_fast_t out;
    memset(&out, 0x55, sizeof out);
    const rpbb_fast_t before = out;
    codes.fresh = 0;
    rpbb_scale_fast(&cfg, &codes, &out);
    CHECK(memcmp(&out, &before, sizeof out) == 0);
    codes.fresh = (uint8_t)((1u << RPBB_AIN_VIN) | (1u << RPBB_AIN_ISNS2) |
                            (1u << RPBB_AIN_NTC1));
    rpbb_scale_fast(&cfg, &codes, &out);
    CHECK_EQ(out.vin_mv, 14000);
    CHECK_EQ(out.il_ma[1], -3409);
    CHECK_EQ(out.temp_dc[0], 250);
    CHECK_EQ(out.vpre_mv[0], before.vpre_mv[0]);
    CHECK_EQ(out.il_ma[0], before.il_ma[0]);
    codes.fresh = (uint8_t)((1u << RPBB_AIN_COUNT) - 1u); /* all eight */
    rpbb_scale_fast(&cfg, &codes, &out);
    CHECK_EQ(out.vpre_mv[0], 9833);
    CHECK_EQ(out.vpre_mv[1], 9833);
    CHECK_EQ(out.il_ma[0], -3409);
    CHECK_EQ(out.temp_dc[1], 250);
}

int main(void)
{
    RUN(adc_pin_voltage);
    RUN(dividers_of_vin_and_vout_pre);
    RUN(hall_current_44mv_per_amp);
    RUN(ntc_divider);
    RUN(ads_channels_at_half_scale);
    RUN(only_fresh_channels_update);
    return test_summary("rpbb_scale");
}
