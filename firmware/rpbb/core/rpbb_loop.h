/**
 * @file rpbb_loop.h
 * @brief Control loops of one rpbb converter: average-current inner loop
 *        and voltage outer loop.
 *
 * The inner loop runs every control tick (9.973us, 100kHz): a PI
 * (proportional-integral) controller from the inductor current error to
 * the inductor voltage demand vL, which rpbb_mod_map() turns into duties
 * with feedforward from VIN and VOUT.  The outer loop runs every second
 * tick (50kHz): a PI controller from the output voltage error to the
 * output current demand, divided by 1 - DB into the inductor current
 * demand, since the output current is IL x (1 - DB).  The outer loop's
 * gain is then the same in buck, buck-boost and boost.
 *
 * Clamps:
 * - output current demand, upper: the clamp of the setpoint generator
 *   (rating, or IOUT_LIMIT after the OCP delay);
 * - output current demand, lower: 0A with FPWM = 0, so the average
 *   inductor current, and with it the average input current, stays at or
 *   above 0A and no energy returns to VIN; with FPWM = 1 an inductor
 *   current of -1.0A, i.e. -1.0A x (1 - DB) at the output;
 * - inductor current demand, upper: 8.0A, the average inductor current
 *   limit of the TPS55285 (the rpbb inductor's saturation current is
 *   unknown); the demand counts as at its upper clamp there too;
 * - vL: the range the modulator can apply in its present mode,
 *   rpbb_loop_vl_range().
 *
 * The fast loops read VOUT_PRE, the stage side of the output LC filter
 * (1.0uH, resonance 21.7kHz).  A slow trim (integral only, 20Hz) moves
 * the VOUT_PRE target by up to +-0.5V so the precision reading after the
 * filter (ADS131M08) meets the target: it takes up the filter's DC drop
 * (47mV at 6.35A) and the 1% divider of the RP2354B reading.  The trim
 * holds while the current demand sits at a clamp, and while no precision
 * reading is valid.
 *
 * Pulse skipping: with FPWM 0 a demand at its 0A clamp sets @c skip
 * (skip_pfm).
 * The caller then holds both legs off (rpbb_mod_skip()); the inner loop
 * returns 0V and keeps its integrator at 0 until the outer loop asks for
 * current again.  Without it the quantised current feedback lets a small
 * positive average current through, and an unloaded output climbs above
 * its target (19.8V from a 15V target in 100ms on the plant simulator).
 *
 * Current skipping: when no duty of the present mode applies the sign
 * of inductor voltage IL needs (the least vL above 0V at VOUT near 0V, as
 * in a short circuit; the highest vL below 0V), the loop sets @c skip
 * (skip_ilim) for that tick; the legs stay off and IL runs toward 0A
 * through the body diodes.  The decision adds IL's change over 2 ticks
 * (sample to the end of the duty it sets) and needs IL on the far side
 * of 0A, so at 0A a burst always runs and the output recovers whatever
 * the demand.  On the plant simulator a 10mohm short with a 1A limit
 * held 5.4A from 12V and 9.5A from 22V without it.

 * Ramp feedforward: the outer loop adds C x dVtarget/dt (376uF) to its
 * PI output, the current a ramping target needs to charge the output
 * capacitance, so the integrator does not carry it past the end of a
 * ramp (a 5V to 15V ramp at 10mV/us overshot to 15.75V without it).
 *
 * Anti-windup: each integrator is held inside its output clamp, so the
 * output leaves the clamp on the first tick the error reverses.
 *
 * The initial gains are for L 4.7uH and 376uF: the VOUT_PRE bank (27uF
 * ceramic at bias + 100uF bulk) and, below the filter resonance, the
 * VOUT bank (49uF ceramic + 200uF polymer), values of the rpbb
 * schematic.  The gains are parameters.  Inner crossover 5kHz, zero 1kHz; outer crossover
 * 1.5kHz, zero 300Hz.  On the plant simulator (test_rpbb_plant) 1.5kHz /
 * 300Hz halves the 0.3A to 3A load-step dip of 1kHz / 200Hz (0.55V
 * against 0.77V at 5V) and settles it within 1% in 1.3ms against more
 * than 5ms.
 *
 * Plain C11, no SDK header.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_LOOP_H
#define RPBB_LOOP_H

#include <stdbool.h>
#include <stdint.h>

#include "rpbb_mod.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A PI controller; the integral gain is per call. */
typedef struct {
    float kp;    /**< proportional gain */
    float ki;    /**< integral gain per call */
    float integ; /**< integrator, in output units */
} rpbb_pi_t;

/** @brief Loop parameters; rpbb_loop_default_cfg() gives initial values. */
typedef struct {
    float kp_i;          /**< inner loop, V/A */
    float ki_i;          /**< inner loop, V/A per tick */
    float kp_v;          /**< outer loop, A/V */
    float ki_v;          /**< outer loop, A/V per outer step */
    float i_rev;         /**< lower current clamp with FPWM = 1, A (negative) */
    float k_floor;       /**< smallest 1 - DB the demand is divided by */
    float il_max;        /**< highest inductor current demand, A */
    float l_h;           /**< power inductance for the skip look-ahead, H */
    float c_ff;          /**< output capacitance for the ramp feedforward, F */
    float ki_trim;       /**< VOUT trim, V/V per outer step */
    float trim_max;      /**< VOUT trim range, +-V */
    uint8_t v_div;       /**< ticks per outer-loop step */
} rpbb_loop_cfg_t;

/** @brief Loop state of one converter. */
typedef struct {
    rpbb_loop_cfg_t cfg; /**< parameters */
    rpbb_pi_t pi_i;      /**< inner (current) PI */
    rpbb_pi_t pi_v;      /**< outer (voltage) PI */
    float iout_ref;      /**< output current demand of the outer loop, A */
    float il_ref;        /**< inductor current demand: iout_ref / (1 - DB), A */
    float trim;          /**< VOUT_PRE target trim, V */
    uint8_t phase;       /**< tick index within v_div */
    bool at_max;         /**< demand at its upper clamp after the last outer step */
    bool at_min;         /**< demand at its lower clamp after the last outer step */
    bool skip;           /**< legs held off this tick: skip_pfm or skip_ilim */
    bool skip_pfm;       /**< PFM pulse skip: demand at 0A with FPWM 0 */
    bool skip_ilim;      /**< current skip: IL above demand, least vL above 0V */
} rpbb_loop_t;

/** @brief Inputs of one tick. */
typedef struct {
    float vtarget;  /**< output voltage target, V */
    float vout;     /**< measured VOUT_PRE (before the filter), V */
    float vout_post; /**< precision VOUT after the filter, V */
    bool post_valid; /**< vout_post holds a fresh reading */
    float il;       /**< measured inductor current, A */
    float iout_max; /**< output current clamp, A */
    float k_out;    /**< 1 - DB of the present duties */
    float vl_lo;    /**< lowest vL the modulator applies, V */
    float vl_hi;    /**< highest vL the modulator applies, V */
    bool fpwm;      /**< FPWM bit: reverse current allowed */
    float dvdt;     /**< slope of the target, V/s (rpbb_sp_out_t.dvdt) */
} rpbb_loop_in_t;

/**
 * @brief One PI step with the integrator and the output inside lo .. hi.
 * @param pi  controller
 * @param err error
 * @param lo  lower clamp
 * @param hi  upper clamp
 * @return the output, lo .. hi
 */
float rpbb_pi_step(rpbb_pi_t *pi, float err, float lo, float hi);

/**
 * @brief Fill @p cfg with the initial parameters (L 4.7uH, C 376uF).
 *
 * kp_i = 2 pi 5kHz x 4.7uH = 0.148V/A, ki_i = kp_i x 2 pi 1kHz x 9.973us;
 * kp_v = 2 pi 1.5kHz x 376uF = 3.54A/V, ki_v = kp_v x 2 pi 300Hz x
 * 19.95us; i_rev -1.0A; k_floor 0.05; il_max 8.0A; l_h 4.7uH; c_ff 376uF; ki_trim
 * 2 pi 20Hz x 19.95us; trim_max 0.5V; v_div 2.
 *
 * @param cfg parameters to fill
 */
void rpbb_loop_default_cfg(rpbb_loop_cfg_t *cfg);

/**
 * @brief Initialise with @p cfg (NULL: defaults) and reset.
 * @param l   loop
 * @param cfg parameters, copied
 */
void rpbb_loop_init(rpbb_loop_t *l, const rpbb_loop_cfg_t *cfg);

/**
 * @brief Clear both integrators, the demand and the flags; the next tick
 *        runs the outer loop.
 * @param l loop
 */
void rpbb_loop_reset(rpbb_loop_t *l);

/**
 * @brief Run one tick: the outer loop on every v_div-th tick, the inner
 *        loop on every tick.
 * @param l  loop
 * @param in measurements, target and clamps
 * @return the inductor voltage demand vL, V
 */
float rpbb_loop_step(rpbb_loop_t *l, const rpbb_loop_in_t *in);

/**
 * @brief The inductor voltages the modulator can apply in its present
 *        mode, with the active legs inside the minimum pulse.
 * @param m    modulator
 * @param vin  measured input voltage, V
 * @param vout measured output voltage, V
 * @param lo   lowest vL, V
 * @param hi   highest vL, V
 */
void rpbb_loop_vl_range(const rpbb_mod_t *m, float vin, float vout, float *lo,
                        float *hi);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_LOOP_H */
