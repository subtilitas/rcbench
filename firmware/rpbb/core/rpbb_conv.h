/**
 * @file rpbb_conv.h
 * @brief One rpbb converter's control step: setpoint generator, mode
 *        selection, current and voltage loops and modulator, run once per
 *        control tick (9.973us).
 *
 * A tick, in order (the plant simulator's rig, test/host/rpbb_plant.c,
 * runs the same step):
 *
 * 1. output current estimate: IL x (1 - DB) of the last duties, averaged
 *    over about 4 ticks (40us);
 * 2. setpoint generator (rpbb_setpoint.h): target and current clamp;
 * 3. mode from VOUT_PRE and VIN (rpbb_mod_update_mode());
 * 4. loops (rpbb_loop.h): inductor voltage demand;
 * 5. duties (rpbb_mod_map()), pulse skip, the compare words of the next
 *    4 PWM periods.
 *
 * A stopped converter fills 0 words and keeps its loops reset.
 *
 * Plain C11, no SDK header.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_CONV_H
#define RPBB_CONV_H

#include <stdbool.h>
#include <stdint.h>

#include "rpbb_loop.h"
#include "rpbb_mod.h"
#include "rpbb_setpoint.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Measurements of one tick for one converter. */
typedef struct {
    float vin;       /**< VIN, V */
    float vpre;      /**< VOUT_PRE, V */
    float il;        /**< inductor current, A */
    float vout_post; /**< precision VOUT after the filter, V */
    bool post_valid; /**< vout_post holds a fresh reading; false: the
                          precision path is lost and the trim returns to 0 */
} rpbb_conv_meas_t;

/** @brief Control state of one converter. */
typedef struct {
    rpbb_mod_t mod;    /**< modulator */
    rpbb_loop_t loop;  /**< loops */
    rpbb_sp_t sp;      /**< setpoint generator; sp.cfg is the caller's */
    bool fpwm;         /**< FPWM bit */
    bool running;      /**< started */
    float k_out;       /**< 1 - DB of the last duties */
    float iout_est;    /**< output current estimate, A */
    rpbb_sp_out_t spo; /**< last setpoint result */
    float vl;          /**< last inductor voltage demand, V */
} rpbb_conv_t;

/**
 * @brief Initialise: stopped, defaults for every module.
 * @param c converter
 */
void rpbb_conv_init(rpbb_conv_t *c);

/**
 * @brief Start: soft start from @p vpre, loops reset, modulator started
 *        (precharge first).
 * @param c    converter
 * @param vpre measured VOUT_PRE, V
 */
void rpbb_conv_start(rpbb_conv_t *c, float vpre);

/**
 * @brief Stop: modulator off, setpoint generator inactive, loops reset.
 * @param c converter
 */
void rpbb_conv_stop(rpbb_conv_t *c);

/**
 * @brief Run one tick.
 * @param c     converter
 * @param m     measurements
 * @param words compare words of the next 4 PWM periods; all 0 when stopped
 */
void rpbb_conv_step(rpbb_conv_t *c, const rpbb_conv_meas_t *m,
                    uint32_t words[RPBB_PERIODS_PER_TICK]);

/**
 * @brief Whether the legs are held off this tick: stopped, or skipping.
 * @param c converter
 * @return true when both legs stay off
 */
bool rpbb_conv_legs_off(const rpbb_conv_t *c);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_CONV_H */
