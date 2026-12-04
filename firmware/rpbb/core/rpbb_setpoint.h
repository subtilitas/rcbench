/**
 * @file rpbb_setpoint.h
 * @brief Setpoint generator of one rpbb converter: soft start, slew,
 *        cable droop compensation (CDC), current limit with OCP delay.
 *
 * Runs once per control tick (1496 clk_sys cycles, 9.973us at 150MHz).
 * Behaviour as TI SLVSI72A describes the TPS55285:
 *
 * - Soft start: after a start the target ramps linearly from the measured
 *   output voltage to the set value in 3.9ms (391 ticks, 3.900ms).  A set
 *   value that changes during the ramp is met at the same end time.
 * - Slew: after soft start the target moves toward the set value at the
 *   VOUT_SR rate: 1.25, 2.5, 5 or 10mV/us, i.e. 12.5 to 99.7mV a tick.
 * - CDC: the target rises by CDC x 20mV/A x IOUT (IOUT under 0A counts
 *   as 0A).
 * - Current limit: the voltage loop's output-current clamp is the rating
 *   (6.35A) until IOUT has stayed above the IOUT_LIMIT value for the
 *   OCP_DELAY time, counted in whole ticks rounded up (128us: 13 ticks,
 *   129.7us).  It then is the IOUT_LIMIT value until the voltage loop
 *   leaves its upper clamp.  The loop's flag counts from the third tick
 *   of the limit on: the outer loop runs every second tick, so the flag
 *   of the first two ticks may describe a step under the 6.35A clamp.
 * - Ratings: target at most 15.0V; output current at most 6.35A short
 *   time.  The 5A continuous rating is not timed here.
 * - Derating: the TPS55285 gives 3A at 15V only from VIN 8V up.  That is
 *   an average inductor current of 3A x 15V / 8V = 5.625A; with the
 *   target above VIN the output current clamp is at most
 *   5.625A x VIN / VOUT_target (1.875A at 5V to 15V, 3.0A at 8V to 15V).
 *
 * Plain C11, no SDK header.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_SETPOINT_H
#define RPBB_SETPOINT_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief One control tick in seconds: 1496 / 150MHz = 9.973us. */
#define RPBB_TICK_S (1496.0f / 150.0e6f)
/** @brief Soft-start time, us (SLVSI72A typical 3.9ms). */
#define RPBB_SOFT_START_US 3900u
/** @brief Highest output voltage target, V (rpbb rating). */
#define RPBB_VOUT_RATING_V 15.0f
/** @brief Highest output current, A: the short-time rating, IOUT_LIMIT code 127. */
#define RPBB_IOUT_RATING_A 6.35f

/** @brief Ticks after the limit starts that ignore the loop's flag. */
#define RPBB_OCP_HOLD_TICKS 2u

/** @brief Average inductor current the boost derating allows, A. */
#define RPBB_BOOST_IL_MAX_A 5.625f

/** @brief Inputs of the setpoint generator, normally from the register image. */
typedef struct {
    float vset;            /**< requested output voltage, V */
    float sr_v_per_s;      /**< slew rate, V/s (1.25mV/us = 1250V/s) */
    float cdc_v_per_a;     /**< CDC gain, V/A (code x 0.02V/A) */
    float ilim_a;          /**< IOUT_LIMIT value, A */
    bool ilim_en;          /**< Current_Limit_EN */
    uint32_t ocp_delay_ticks; /**< OCP_DELAY in ticks, rpbb_ticks_ceil() */
} rpbb_sp_cfg_t;

/** @brief Setpoint generator state of one converter. */
typedef struct {
    rpbb_sp_cfg_t cfg; /**< inputs; the caller writes them at any time */
    bool active;       /**< started and not stopped */
    float ramp;        /**< ramped target without CDC, V */
    uint32_t ss_left;  /**< soft-start ticks still to run */
    uint32_t over_ticks; /**< ticks with IOUT above the limit, saturating */
    bool limiting;     /**< the clamp is the IOUT_LIMIT value */
    uint32_t hold_ticks; /**< ticks of the limit still held regardless */
} rpbb_sp_t;

/** @brief One tick's result. */
typedef struct {
    float vtarget;     /**< output voltage target with CDC, V */
    float iout_max;    /**< output current clamp of the voltage loop, A */
    bool soft_start;   /**< the soft-start ramp is running */
    bool limiting;     /**< the IOUT_LIMIT clamp is in force (STATUS.OCP) */
    float dvdt;        /**< slope of the ramped target this tick, V/s */
} rpbb_sp_out_t;

/**
 * @brief Ticks of a time, rounded up: ceil(us x 150 / 1496).
 * @param us time, us
 * @return ticks
 */
uint32_t rpbb_ticks_ceil(uint32_t us);

/**
 * @brief Ticks of a time, rounded to the nearest tick.
 * @param us time, us
 * @return ticks
 */
uint32_t rpbb_ticks_round(uint32_t us);

/**
 * @brief Fill @p cfg with the TPS55285 reset values: 5.0V, 2.5mV/us, CDC 0,
 *        limit 5.0A enabled, OCP_DELAY 128us.
 * @param cfg inputs to fill
 */
void rpbb_sp_default_cfg(rpbb_sp_cfg_t *cfg);

/**
 * @brief Initialise: inactive, reset-value inputs.
 * @param sp generator
 */
void rpbb_sp_init(rpbb_sp_t *sp);

/**
 * @brief Start the soft-start ramp at the measured output voltage.
 *
 * A pre-biased output is not pulled down: the ramp begins where the
 * output is.
 *
 * @param sp         generator
 * @param vout_meas  measured output voltage, V (under 0V counts as 0V)
 */
void rpbb_sp_start(rpbb_sp_t *sp, float vout_meas);

/**
 * @brief Stop: inactive, limit state cleared.
 * @param sp generator
 */
void rpbb_sp_stop(rpbb_sp_t *sp);

/**
 * @brief Output current the boost derating allows.
 * @param vin     measured input voltage, V
 * @param vtarget output voltage target, V
 * @return 6.35A with the target at or below VIN, else
 *         min(6.35A, 5.625A x VIN / vtarget)
 */
float rpbb_sp_derate(float vin, float vtarget);

/**
 * @brief Advance one tick.
 * @param sp           generator
 * @param iout         estimated output current, A
 * @param vin          measured input voltage, V
 * @param loop_at_max  the voltage loop's demand sat at its upper clamp on
 *                     the last tick
 * @return target and clamp for this tick; target 0V when inactive
 */
rpbb_sp_out_t rpbb_sp_step(rpbb_sp_t *sp, float iout, float vin,
                           bool loop_at_max);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_SETPOINT_H */
