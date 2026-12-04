/**
 * @file rpbb_scale.h
 * @brief Scaling of the rpbb board's measurements: RP2354B ADC codes and
 *        ADS131M08 codes to millivolts, milliamperes and 0.1C.
 *
 * RP2354B ADC: 12 bits, ADC_AVDD = VREF3 = 3.000V (REF5030), so one code
 * is 3.000V / 4096 = 0.732mV at the pin.
 *
 * | Channel | Circuit | Value |
 * |---|---|---|
 * | VIN_SENSE | 100kOhm / 12kOhm | VIN = pin x 112 / 12; full scale 28.0V |
 * | VOUTk_SENSE | 100kOhm / 18kOhm on VOUTk_PRE | VOUT_PRE = pin x 118 / 18; full scale 19.7V |
 * | ISNSk | CC6905 Hall sensor, 44mV/A around its zero output | IL = (pin - zero) / 44mV/A |
 * | NTCk | 10kOhm NTC (B 3950K) to GND, 10kOhm to VREF3 | R = 10kOhm x code / (4096 - code) |
 *
 * The CC6905 zero output is 1.64 to 1.66V at 25C; the RP2354B reads
 * ISNSk against GND, so the zero is a calibration value, measured at 0A
 * (default 1.650V).  The NTC divider runs from the ADC reference, so its
 * reading is ratiometric.  A shorted NTC (code 0) reads 200.0C and trips
 * the overtemperature fault; an open NTC reads -40.0C.
 *
 * ADS131M08: 1.2V / 2^23 per code at gain 1, channels:
 *
 * | Ch | Quantity | Circuit | Value |
 * |---|---|---|---|
 * | 0 | VIN_J | 20.0kOhm / 1.00kOhm, 0.1% | VIN = in x 21; full scale 25.2V |
 * | 1 | IIN | 1mOhm x 50V/V (TP181A1) | 0.05V/A; full scale 24.0A |
 * | 2, 4 | VOUTk_J | 15.0kOhm / 1.00kOhm, 0.1% | VOUT = in x 16; full scale 19.2V |
 * | 3, 5 | IOUTk | 3mOhm x 50V/V | 0.15V/A; full scale 8.0A |
 * | 6, 7 | ILk | CC6905 output against its VREF pin | 44mV/A; full scale +-27.3A |
 *
 * The TP181A1 output swings no lower than 50mV, so IIN below 1.0A and
 * IOUT below 0.33A read 0.  The 338kOhm ADS131M08 input impedance at
 * 4.000MHz modulator clock is a gain error of 0.6 to 0.9%, not removed
 * here.
 *
 * Plain C11, no SDK header.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_SCALE_H
#define RPBB_SCALE_H

#include <stdbool.h>
#include <stdint.h>

#include "rpbb_ads.h"
#include "rpbb_hwseq.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief ADC reference, mV. */
#define RPBB_ADC_VREF_MV 3000
/** @brief Codes of the 12-bit ADC. */
#define RPBB_ADC_CODES 4096
/** @brief Default CC6905 zero output, uV. */
#define RPBB_IL_ZERO_UV 1650000
/** @brief NTC reading of a shorted sensor, 0.1C. */
#define RPBB_NTC_MAX_DC 2000
/** @brief NTC reading of an open sensor, 0.1C. */
#define RPBB_NTC_MIN_DC (-400)

/** @brief ADS131M08 channel of each quantity. */
typedef enum {
    RPBB_ADS_VIN = 0,   /**< VIN_J */
    RPBB_ADS_IIN = 1,   /**< input current */
    RPBB_ADS_VOUT1 = 2, /**< VOUT1_J, after the filter and the shunt */
    RPBB_ADS_IOUT1 = 3, /**< output current 1 */
    RPBB_ADS_VOUT2 = 4, /**< VOUT2_J */
    RPBB_ADS_IOUT2 = 5, /**< output current 2 */
    RPBB_ADS_IL1 = 6,   /**< inductor current 1 */
    RPBB_ADS_IL2 = 7,   /**< inductor current 2 */
} rpbb_ads_ch_t;

/** @brief Calibration of the scaling. */
typedef struct {
    int32_t il_zero_uv[2]; /**< CC6905 zero output per converter, uV */
} rpbb_scale_cfg_t;

/** @brief On-chip ADC readings, physical. */
typedef struct {
    int32_t vin_mv;     /**< VIN */
    int32_t vpre_mv[2]; /**< VOUT1_PRE, VOUT2_PRE */
    int32_t il_ma[2];   /**< inductor currents */
    int32_t temp_dc[2]; /**< NTC1, NTC2, 0.1C */
} rpbb_fast_t;

/** @brief ADS131M08 readings, physical. */
typedef struct {
    int32_t vin_mv;     /**< VIN_J */
    int32_t iin_ma;     /**< input current */
    int32_t vout_mv[2]; /**< VOUT1_J, VOUT2_J */
    int32_t iout_ma[2]; /**< output currents */
    int32_t il_ma[2];   /**< inductor currents */
    uint16_t status;    /**< response word of the frame (STATUS) */
} rpbb_prec_t;

/**
 * @brief Default calibration: zero output 1.650V on both sensors.
 * @param cfg calibration to fill
 */
void rpbb_scale_default_cfg(rpbb_scale_cfg_t *cfg);

/**
 * @brief Pin voltage of an ADC code, rounded.
 * @param code 0 to 4095
 * @return code x 3.000V / 4096, uV
 */
int32_t rpbb_adc_pin_uv(uint16_t code);

/**
 * @brief VIN of a VIN_SENSE code.
 * @param code 0 to 4095
 * @return mV, rounded
 */
int32_t rpbb_vin_mv(uint16_t code);

/**
 * @brief VOUT_PRE of a VOUTk_SENSE code.
 * @param code 0 to 4095
 * @return mV, rounded
 */
int32_t rpbb_vpre_mv(uint16_t code);

/**
 * @brief Inductor current of an ISNSk code.
 * @param code    0 to 4095
 * @param zero_uv sensor zero output, uV
 * @return mA, rounded half away from zero; positive when the sensor
 *         output is above its zero (the control core takes that as
 *         current toward the output)
 */
int32_t rpbb_il_ma(uint16_t code, int32_t zero_uv);

/**
 * @brief Stage temperature of an NTCk code.
 * @param code 0 to 4095
 * @return 0.1C, -400 to 2000
 */
int32_t rpbb_ntc_dc(uint16_t code);

/**
 * @brief Physical value of an ADS131M08 channel code.
 * @param ch   channel, rpbb_ads_ch_t
 * @param code 24-bit code, sign-extended
 * @return mV for voltages, mA for currents; 0 for a channel above 7
 */
int32_t rpbb_ads_value(unsigned ch, int32_t code);

/**
 * @brief Update @p out from the channels @p codes holds fresh.
 * @param cfg   calibration
 * @param codes latest codes; only the channels in @c fresh are read
 * @param out   readings
 */
void rpbb_scale_fast(const rpbb_scale_cfg_t *cfg, const rpbb_adc_codes_t *codes,
                     rpbb_fast_t *out);

/**
 * @brief Fill @p out from one ADS131M08 frame.
 * @param f   frame
 * @param out readings
 */
void rpbb_scale_prec(const rpbb_ads_frame_t *f, rpbb_prec_t *out);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_SCALE_H */
