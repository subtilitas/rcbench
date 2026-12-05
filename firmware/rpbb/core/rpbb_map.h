/**
 * @file rpbb_map.h
 * @brief The TPS55285 register image of one rpbb converter as physical
 *        targets: output voltage, slew rate, cable compensation, current
 *        limit, OCP delay and the MODE bits the converter acts on.
 *
 * | Register field | Target | Scaling (protocols/tps55285) |
 * |---|---|---|
 * | VREF, INTFB (FB = 0) | output voltage | VREF / ratio: 5.0, 10.0, 15.0, 20.0V at 780h |
 * | VREF (FB = 1) | output voltage | VREF x (1 + 102kOhm / 11.3kOhm), the TPS55285EVM divider (decision D5) |
 * | SR | slew rate | 1.25, 2.5, 5, 10mV/us |
 * | CDC (CDC_OPTION = 1) | rise per ampere | code x 20mV/A; 0 with CDC_OPTION 0 |
 * | Current_Limit_Setting, Current_Limit_EN | output current limit | 500mA to 6.35A |
 * | OCP_DELAY | delay of the limit | 128us to 12.288ms, in whole ticks rounded up |
 * | OE, FPWM, DISCHG | run, reverse current allowed, discharge when stopped (rpbb_dis.h) | |
 *
 * CDC_OPTION (CDC bit 3) is 0 = cable compensation off (reset value),
 * 1 = on, and CDC[2:0] gives 0.1V steps of rise at 5A (SLVSI72A Table
 * 7-7).
 *
 * The output voltage is capped at the 15.0V rating, so the fault policy,
 * the trip levels and the setpoint generator see the same target.
 * FB_OVP, HICCUP, SPREADSPECTRUM, FSW and DISCHG_2 are stored in the
 * register image and read back; the converter does not act on them: the
 * 115% output OVP stays on, a short circuit latches (decision D4), the
 * frequency is 401.07kHz (decision D6) without dither, and a falling
 * target is not discharged.
 *
 * Plain C11, no SDK header.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_MAP_H
#define RPBB_MAP_H

#include <stdbool.h>
#include <stdint.h>

#include "rpbb_setpoint.h"
#include "tps55285.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief External feedback divider top resistor of decision D5, ohm. */
#define RPBB_FB_UP_OHM 102000u
/** @brief External feedback divider bottom resistor of decision D5, ohm. */
#define RPBB_FB_BT_OHM 11300u
/** @brief Highest output voltage target, mV (rpbb rating). */
#define RPBB_VOUT_RATING_MV 15000

/** @brief The physical targets of one register image. */
typedef struct {
    int32_t vset_mv;  /**< output voltage, mV, at most 15000 */
    rpbb_sp_cfg_t sp; /**< setpoint generator inputs; sp.vset in V */
    bool oe;          /**< MODE.OE: the host asks the converter to run */
    bool fpwm;        /**< MODE.FPWM: reverse inductor current allowed */
    bool dischg;      /**< MODE.DISCHG: discharge the output while stopped */
} rpbb_map_t;

/**
 * @brief Output voltage of a register configuration.
 * @param c configuration (tps55285_target_cfg())
 * @return mV, at most 15000
 */
int32_t rpbb_map_vset_mv(const tps55285_cfg_t *c);

/**
 * @brief The highest output voltage target the setpoint generator can
 *        reach with these targets: the set value plus the cable
 *        compensation at the 6.35A rating, at most 15.0V.  The trip
 *        level VLIM has to cover it.
 * @param vset_mv     output voltage, mV
 * @param cdc_v_per_a cable compensation, V/A
 * @return mV
 */
int32_t rpbb_map_cover_mv(int32_t vset_mv, float cdc_v_per_a);

/**
 * @brief Map a register configuration to physical targets.
 * @param c configuration (tps55285_target_cfg())
 * @param m targets out
 */
void rpbb_map_cfg(const tps55285_cfg_t *c, rpbb_map_t *m);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_MAP_H */
