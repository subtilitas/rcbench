/**
 * @file rpbb_limits.h
 * @brief Trip levels of the rpbb board's limit DAC (MCP4728): the
 *        inductor current trip ILIMk and the output voltage trip VLIMk of
 *        each converter, their codes, and the order in which VLIM follows
 *        a changing target.
 *
 * Board facts (schematic, "Values for firmware"):
 * - MCP4728 at 60h, VDD = reference = VREF3 = 3.000V, gain 1: one code is
 *   0.732mV.  Channels A ILIM1, B VLIM1, C ILIM2, D VLIM2.
 * - TLV3202 comparators: TRIP_Ik high while ISNSk > ILIMk; TRIP_Vk high
 *   while VOUTk_SENSE > VLIMk.  Not latched.
 * - ILIMk = V0 + 0.044V/A x I, V0 the CC6905 zero output (1.64 to 1.66V,
 *   measured at 0A: rpbb_scale_cfg_t).  The trip is capped at 16.0A: with
 *   7.6A of rise in the 1.3us trip delay the inductor peak stays at 23.6A,
 *   inside the 25A saturation current.
 * - VLIMk = VOUT_PRE x 18 / 118, the divider the RP2354B ADC reads too.
 *   The over-voltage clamp follows VLIMk: it starts at 1.0049 x the trip
 *   level plus 0.59 to 0.90V.
 *
 * VLIM: the hardware trip always latches both converters (rpbb_fault.h),
 * so it sits above the firmware's overvoltage threshold, 115% of the
 * target but never under 1.0V (rpbb_fault.h, RPBB_OVP_FLOOR_MV):
 * VLIM = that threshold + max(5% of the target, 0.50V), at most 18.00V
 * (120% of the 15.0V rating); 1.50V for every target up to 869mV.  The 0.50V covers the DAC (offset
 * 20mV, gain error 1.25% of 3.000V = 37.5mV, INL 13 codes = 9.5mV) and
 * the comparator (offset 5mV): 72mV at the divider, 0.47V at VOUT_PRE.
 * The RP2354B ADC's own offset and gain error are not given in its data
 * sheet and are not in the margin.
 *
 * Order (rpbb_vlim_track()): VLIM follows the higher of the final and the
 * present target.  It rises at once, so on a rising target it is up
 * before the ramp starts; it falls only once VOUT_PRE is at or below the
 * firmware's threshold of the lower target, so a falling output
 * never meets a trip level the ramp has not reached.
 *
 * Plain C11, no SDK header.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_LIMITS_H
#define RPBB_LIMITS_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief DAC reference, uV. */
#define RPBB_DAC_VREF_UV 3000000u
/** @brief Highest inductor current trip, mA. */
#define RPBB_ILIM_MAX_MA 16000
/** @brief VLIM above the 115% threshold: at least this, mV. */
#define RPBB_VLIM_MARGIN_MV 500
/** @brief VLIM above the 115% threshold: at least this, % of target. */
#define RPBB_VLIM_MARGIN_PCT 5
/** @brief Highest VLIM, mV. */
#define RPBB_VLIM_MAX_MV 18000

/** @brief DAC channel of each level. */
typedef enum {
    RPBB_DAC_ILIM1 = 0, /**< channel A */
    RPBB_DAC_VLIM1 = 1, /**< channel B */
    RPBB_DAC_ILIM2 = 2, /**< channel C */
    RPBB_DAC_VLIM2 = 3, /**< channel D */
} rpbb_dac_ch_t;

/** @brief VLIM of one converter as it follows the target. */
typedef struct {
    int32_t vlim_mv; /**< level in force, mV of VOUT_PRE */
    bool valid;      /**< a level was set */
} rpbb_vlim_track_t;

/**
 * @brief ILIM code for a current trip.
 * @param ilim_ma trip current, mA; above 16000 counts as 16000, below 0
 *                as 0
 * @param zero_uv CC6905 zero output, uV
 * @return the DAC code
 */
uint16_t rpbb_ilim_code(int32_t ilim_ma, int32_t zero_uv);

/**
 * @brief VLIM code for a VOUT_PRE trip level.
 * @param vlim_mv trip level, mV
 * @return the DAC code, 0 to 4095
 */
uint16_t rpbb_vlim_code(int32_t vlim_mv);

/**
 * @brief VLIM for a target.
 * @param target_mv output voltage target, mV; below 0 counts as 0
 * @return max(115%, 1.0V) + max(5%, 0.50V), at most 18.00V, mV
 */
int32_t rpbb_vlim_mv(int32_t target_mv);

/**
 * @brief Start a tracker with no level.
 * @param t tracker
 */
void rpbb_vlim_track_init(rpbb_vlim_track_t *t);

/**
 * @brief The VLIM level for this step.
 * @param t        tracker
 * @param final_mv final target of the ramp, mV
 * @param now_mv   present (ramped) target, mV
 * @param vpre_mv  measured VOUT_PRE, mV
 * @return the level in force after the step, mV
 */
int32_t rpbb_vlim_track(rpbb_vlim_track_t *t, int32_t final_mv,
                        int32_t now_mv, int32_t vpre_mv);

/**
 * @brief The four DAC codes, channels A to D.
 * @param codes   4 codes out
 * @param ilim_ma current trip per converter, mA
 * @param zero_uv CC6905 zero output per converter, uV
 * @param vlim_mv voltage trip level per converter, mV
 */
void rpbb_limit_codes(uint16_t codes[4], const int32_t ilim_ma[2],
                      const int32_t zero_uv[2], const int32_t vlim_mv[2]);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_LIMITS_H */
