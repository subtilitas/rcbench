/**
 * @file rpbb_dis.h
 * @brief Output discharge of one rpbb converter with any external
 *        capacitance: the VLIM ramp and the direct DISCHk discharge.
 *
 * Board facts (schematic "Leg disable, heartbeat and discharge", pcb
 * answers 2026-12-05): the output over-voltage clamp follows VLIMk and
 * starts at about 1.0049 x the trip level + 0.59 to 0.90V; DISCHk pulls
 * the clamp fully on at its 8.8A current limit; 254uF on board at 15V
 * discharge in 0.43ms.  CLAMPk is high while the clamp carries more than
 * 0.08A (0.036A to 0.124A with the comparator offset, never at 0A; 10us
 * filter), at most 1.86W in the clamp MOSFET at 15V.  The AOD4184A takes
 * 4.5W for 10s.  The discharge current flows backwards through the
 * output shunt R4 / R5; the TP181A1 reads it as 0, so it is not measured.
 *
 * The clamp is linear (pcb, 2026-12-05): its average loss is
 * C x VOUT x dV/dt whatever the shape of its current.  The DAC moves
 * VLIM in steps of 0.1V; the clamp drains each step's charge in a pulse
 * of at most 8.8A, so the step interval sets the loss.  After each step
 * the CLAMPk high time t_h is summed, and the next step waits until
 * t_h x VOUT_PRE x 8.8A / 1.8W has passed (73 x t_h at 15V), at least
 * 1ms (100V/s), and until CLAMPk is low.  A pulse at 8.8A for t_h moves
 * at most 8.8A x t_h of charge, so the loss over the interval stays at or
 * below 1.8W.  The output capacitance does not change during a discharge,
 * so t_h is the longest clamp time seen in it; the first clamp pulse of a
 * discharge can drain less than a whole step (the clamp starts above the
 * level), so its wait counts twice.
 *
 * Every discharge (MODE.DISCHG = 1, MODE.OE = 0, converter stopped) runs
 * as a ramp:
 *
 * | State  | VLIM | DISCHk | DCON | Leaves to |
 * |--------|------|--------|------|-----------|
 * | IDLE   | normal tracking | low | as asked | RAMP when asked and VOUT_PRE > 1.0V, else DIRECT |
 * | RAMP   | from VOUT_PRE down in 0.1V steps, floor 0V | low | as asked | DIRECT at VOUT_PRE <= 1.0V |
 * | DIRECT | 0V | high | as asked | |
 * | OPEN   | held | low | open | |
 *
 * CLAMPk high for more than 10s without a break (RAMP or DIRECT: an
 * external source holds the output up) opens the output disconnect with
 * the legs off (OPEN) until the request ends.  Any end of the request (a
 * start, EN low, MODE.DISCHG 0) returns to IDLE.  While a discharge runs
 * (RAMP, DIRECT, OPEN), CLAMPk belongs to it; outside it a CLAMPk event
 * is the output over-voltage event of rpbb_outsw.h.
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
/** @brief VLIM step of the ramp, mV. */
#define RPBB_DIS_STEP_MV 100
/** @brief Shortest interval between two steps, us (0.1V / 1ms = 100V/s). */
#define RPBB_DIS_STEP_MIN_US 1000u
/** @brief Clamp current limit, mA. */
#define RPBB_DIS_CLAMP_MAX_MA 8800u
/** @brief Highest average clamp MOSFET loss, mW. */
#define RPBB_DIS_POWER_MW 1800u
/** @brief CLAMPk high this long without a break opens the output, us. */
#define RPBB_DIS_OPEN_US 10000000u

/** @brief Discharge state. */
typedef enum {
    RPBB_DIS_IDLE = 0, /**< no discharge */
    RPBB_DIS_RAMP,     /**< VLIM ramps down */
    RPBB_DIS_DIRECT,   /**< DISCHk high */
    RPBB_DIS_OPEN,     /**< CLAMPk high too long: output disconnected */
} rpbb_dis_state_t;

/** @brief Discharge of one converter. */
typedef struct {
    rpbb_dis_state_t st; /**< state */
    int64_t level_uv;    /**< VLIM level of the ramp, uV of VOUT_PRE */
    uint32_t last_us;    /**< time of the last call */
    uint32_t high_us;    /**< CLAMPk high without a break, us */
    uint32_t step_us;    /**< time of the last VLIM step */
    uint32_t th_us;      /**< CLAMPk high time since the last step, us */
    uint32_t th_max_us;  /**< longest of these in this discharge, us */
} rpbb_dis_t;

/** @brief Result of one step. */
typedef struct {
    int32_t vlim_mv; /**< VLIM level to write, mV; -1 = normal tracking */
    bool direct;     /**< DISCHk may go high */
    bool owns_clamp; /**< a discharge runs: CLAMPk is not an OV event */
    bool open;       /**< open the output disconnect, legs off */
} rpbb_dis_out_t;

/**
 * @brief Start in IDLE.
 * @param d discharge
 */
void rpbb_dis_init(rpbb_dis_t *d);

/**
 * @brief Run one step (on each core 1 report, about every 0.64ms).
 * @param d       discharge
 * @param ask     discharge asked: MODE.DISCHG, converter stopped, no
 *                clamp event outside a discharge, EN high
 * @param vpre_mv VOUT_PRE, mV
 * @param high_us CLAMPk high time since the last step, us
 * @param now_us  time, us (wraps at 2^32)
 * @return the VLIM level, the DISCHk permission and the open request
 */
rpbb_dis_out_t rpbb_dis_step(rpbb_dis_t *d, bool ask, int32_t vpre_mv,
                             uint32_t high_us, uint32_t now_us);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_DIS_H */
