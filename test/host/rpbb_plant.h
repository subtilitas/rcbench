/**
 * @file rpbb_plant.h
 * @brief Host plant simulator of one rpbb converter and a closed-loop rig
 *        around the control core (rpbb_mod, rpbb_loop, rpbb_setpoint).
 *
 * The plant is the averaged 4-switch buck-boost stage followed by the
 * output LC filter, with the part values of the rpbb schematic ("Values
 * for firmware", "Output LC filter"):
 *
 *     power inductor   L 4.7uH, R_L 20mohm (8.0mohm DCR + switches)
 *     VOUT_PRE bank    27uF ceramic (3 x 10uF at bias) in parallel with
 *                      100uF bulk behind 30mohm
 *     output filter    1.0uH, 7.4mohm (resonance 21.7kHz)
 *     VOUT bank        49uF ceramic (6 x 10uF at 90%) in parallel with
 *                      200uF polymer behind 0.115ohm (0.1ohm + 15mohm ESR)
 *     load             resistance and constant current at VOUT
 *
 *     L dIL/dt = Db VIN - (1 - DB) VOUT_PRE - R_L IL
 *
 * integrated over each PWM period (2.493us) in 32 steps, with Db and DB
 * from that period's CC word: Db = A / 187, DB = 1 - B / 187.
 *
 * The rig samples once per control tick as the RP2354B ADC reads the
 * board (12 bits, ADC_AVDD 3.000V): VIN over 28.0V (100k / 12k), VOUT_PRE
 * over 19.7V (100k / 18k), IL from the CC6905 Hall sensor (1.65V +
 * 44mV/A, 16.6mA a step, -37.5 to 30.7A, first-order response 1.5us).
 * The hardware current trip is modelled as the board has it: the
 * comparator (not latched) turns both legs off while the Hall reading
 * of IL is above the trip level (16A, the firmware cap); the inductor
 * current then flows through the two body diodes (0.7V each) into
 * VOUT_PRE (a reverse IL flows from GND into VIN); the boost leg's two
 * diodes hold VOUT_PRE at -1.4V or above.  VOUT
 * after the filter is the precision reading (ADS131M08), taken
 * without quantisation.  The rig runs the firmware's control step
 * (rpbb_conv.h: setpoint generator, mode selection, the loops and the
 * modulator), and applies the 4 words of a tick in the following tick: sample to duty is 1 to 2 ticks (10 to
 * 20us), more than the 13us the firmware plan budgets.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_PLANT_H
#define RPBB_PLANT_H

#include <stdbool.h>
#include <stdint.h>

#include "rpbb_conv.h"
#include "rpbb_loop.h"
#include "rpbb_mod.h"
#include "rpbb_setpoint.h"

/** @brief Plant parameters and state. */
typedef struct {
    float vin;      /**< input voltage, V */
    float r_load;   /**< load resistance at VOUT, ohm; 0 = none */
    float i_load;   /**< constant load current at VOUT, A (only while VOUT > 0V) */
    double il;      /**< power inductor current, A */
    double vpre;    /**< VOUT_PRE (ceramic node), V */
    double vbulk;   /**< VOUT_PRE bulk capacitor, V */
    double i_f;     /**< filter inductor current, A */
    double vout;    /**< VOUT (ceramic node), V */
    double vdamp;   /**< VOUT polymer capacitor, V */
    double il_hall; /**< Hall sensor reading of IL (1.5us lag), A */
    double trip_a;  /**< current trip level, A */
    bool tripped;   /**< the trip has turned the legs off at least once */
    double t;       /**< time, s */
} rpbb_plant_t;

/** @brief Closed-loop rig of one converter. */
typedef struct {
    rpbb_plant_t p;      /**< plant */
    rpbb_conv_t c;       /**< the firmware's control step (rpbb_conv.h) */
    uint32_t pending[RPBB_PERIODS_PER_TICK]; /**< words of the next tick */
    bool pending_skip;   /**< the next tick's legs held off (pulse skip) */
    uint32_t ticks;      /**< ticks since rpbb_rig_init() */
} rpbb_rig_t;

/**
 * @brief The ADC codes the board reads from a plant: VIN, VOUT_PRE and
 *        the Hall reading of IL, quantised as the rig reads them.
 * @param p    plant
 * @param vin  VIN_SENSE code out
 * @param vpre VOUTk_SENSE code out
 * @param il   ISNSk code out (zero output 1.650V)
 */
void rpbb_plant_codes(const rpbb_plant_t *p, uint16_t *vin, uint16_t *vpre,
                      uint16_t *il);

/**
 * @brief Integrate one PWM period with both legs off (buffers in high
 *        impedance): only the filter and the load move the output.
 * @param p plant
 */
void rpbb_plant_idle(rpbb_plant_t *p);

/**
 * @brief Initialise a plant at rest: all currents and voltages 0, trip
 *        level 16A.
 * @param p      plant
 * @param vin    input voltage, V
 * @param r_load load resistance, ohm; 0 = none
 */
void rpbb_plant_init(rpbb_plant_t *p, float vin, float r_load);

/**
 * @brief Integrate one PWM period with the duties of a CC word.
 * @param p    plant
 * @param word channel A in bits 15:0, channel B in bits 31:16
 */
void rpbb_plant_period(rpbb_plant_t *p, uint32_t word);

/**
 * @brief Initialise a rig: plant as rpbb_plant_init(), core modules with
 *        their defaults, FPWM 0, stopped.
 * @param r      rig
 * @param vin    input voltage, V
 * @param r_load load resistance, ohm; 0 = none
 */
void rpbb_rig_init(rpbb_rig_t *r, float vin, float r_load);

/**
 * @brief Start the converter at set value @p vset (soft start from the
 *        measured VOUT_PRE).
 * @param r    rig
 * @param vset output voltage set value, V
 */
void rpbb_rig_start(rpbb_rig_t *r, float vset);

/**
 * @brief Run one control tick: sample, control, 4 PWM periods.
 * @param r rig
 */
void rpbb_rig_tick(rpbb_rig_t *r);

/**
 * @brief Run whole ticks for @p seconds.
 * @param r       rig
 * @param seconds time, s
 */
void rpbb_rig_run(rpbb_rig_t *r, double seconds);

#endif /* RPBB_PLANT_H */
