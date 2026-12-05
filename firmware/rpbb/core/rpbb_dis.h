/**
 * @file rpbb_dis.h
 * @brief Output discharge of one rpbb converter with any external
 *        capacitance: the VLIM ramp and the direct DISCHk discharge.
 *
 * Board facts (schematic "Leg disable, heartbeat and discharge", pcb
 * answer 2026-12-05): the output over-voltage clamp follows VLIMk and
 * starts at about 1.0049 x the trip level + 0.59 to 0.90V; DISCHk pulls
 * the clamp fully on at its 8.8A current limit.  254uF on board at 15V
 * discharge in 0.43ms; up to about 300uF in total the direct discharge
 * is within the clamp MOSFET's pulse limits.  More capacitance needs the
 * clamp MOSFET's average loss at or below 1.8W: I_clamp <= 1.8W / VOUT
 * (0.12A at 15V, 1.8A at 1V).  CLAMPk is high above 0.48A clamp current.
 *
 * The firmware does not know the external capacitance, so every
 * discharge (MODE.DISCHG = 1, converter stopped) runs as a ramp:
 *
 * | State  | VLIM | DISCHk | Leaves to |
 * |--------|------|--------|-----------|
 * | IDLE   | normal tracking | low | RAMP when asked and VOUT_PRE > 1.0V, else DIRECT |
 * | RAMP   | from VOUT_PRE down at the ramp rate, floor 0V | low | DIRECT at VOUT_PRE <= 1.0V |
 * | DIRECT | 0V | high | IDLE when no longer asked |
 *
 * Ramp rate: 100V/s at the start (0.10A of clamp current per mF).  The
 * DAC moves VLIM in steps (one per update, about every 1ms to 3.6ms), so
 * the clamp drains each step's charge C x step in a pulse at up to its
 * 8.8A limit, and CLAMPk is high for most of that pulse (10us filter).
 * Core 1 counts the ticks with CLAMPk high; each step takes the high
 * time since the last one:
 *
 * - any high time: the level holds for that step, so the clamp only
 *   drains what the ramp has already passed;
 * - the average clamp current is at most 8.8A x the high fraction; when
 *   that times VOUT_PRE is above 1.8W, the rate drops to
 *   rate x 1.8W / that loss, at least halving it (pcb: slow the ramp
 *   while CLAMPk stays high), down to 1V/s;
 * - CLAMPk high for 1ms in total halves the rate as well.
 *
 * The rate never rises again in one discharge.  Any end of the request
 * (a start, EN low, a clamp event) returns to IDLE at once.
 *
 * Limitation: a clamp current under 0.48A, or a pulse under the 10us
 * filter (a step charge under 88uC: under 0.88mF at 0.1V a step), is not
 * seen.  The loss is then up to 0.48A x VOUT.
 *
 * Plain C11, no SDK header.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_DIS_H
#define RPBB_DIS_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief End voltage of the ramp: DISCHk below it, mV. */
#define RPBB_DIS_END_MV 1000
/** @brief Starting ramp rate, mV/s (100V/s). */
#define RPBB_DIS_RATE_MV_S 100000
/** @brief Lowest ramp rate, mV/s (1V/s). */
#define RPBB_DIS_RATE_MIN_MV_S 1000
/** @brief CLAMPk high this long slows the ramp, us. */
#define RPBB_DIS_CLAMP_US 1000u
/** @brief Clamp current limit, mA. */
#define RPBB_DIS_CLAMP_MAX_MA 8800
/** @brief Highest average clamp MOSFET loss, mW. */
#define RPBB_DIS_POWER_MW 1800

/** @brief Discharge state. */
typedef enum {
    RPBB_DIS_IDLE = 0, /**< no discharge */
    RPBB_DIS_RAMP,     /**< VLIM ramps down */
    RPBB_DIS_DIRECT,   /**< DISCHk high */
} rpbb_dis_state_t;

/** @brief Discharge of one converter. */
typedef struct {
    rpbb_dis_state_t st;  /**< state */
    int64_t level_uv;     /**< VLIM level of the ramp, uV of VOUT_PRE */
    int32_t rate_mv_s;    /**< ramp rate, mV/s */
    uint32_t last_us;     /**< time of the last step */
    uint32_t high_us;     /**< CLAMPk high time since the last halving */
} rpbb_dis_t;

/** @brief Result of one step. */
typedef struct {
    int32_t vlim_mv; /**< VLIM level to write, mV; -1 = normal tracking */
    bool direct;     /**< DISCHk may go high */
} rpbb_dis_out_t;

/**
 * @brief Start in IDLE.
 * @param d discharge
 */
void rpbb_dis_init(rpbb_dis_t *d);

/**
 * @brief Run one step (about every 1ms).
 * @param d       discharge
 * @param ask     discharge asked: MODE.DISCHG, converter stopped, no
 *                clamp event, EN high
 * @param vpre_mv VOUT_PRE, mV
 * @param high_us CLAMPk high time since the last step, us
 * @param now_us  time, us (wraps at 2^32)
 * @return the VLIM level and the DISCHk permission
 */
rpbb_dis_out_t rpbb_dis_step(rpbb_dis_t *d, bool ask, int32_t vpre_mv,
                             uint32_t high_us, uint32_t now_us);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_DIS_H */
