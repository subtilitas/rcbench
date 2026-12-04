/**
 * @file rpbb_mod.h
 * @brief Modulator of one rpbb 4-switch buck-boost converter: mode
 *        selection, duty mapping, bootstrap refresh, sigma-delta dither.
 *
 * One converter has a buck leg (PWM channel A) and a boost leg (PWM
 * channel B) on one PWM slice in phase-correct mode.  At clk_sys 150MHz
 * and TOP 186 one period is 374 clocks, 2.493us, 401.07kHz.  A compare
 * value of 0 to 187 counts gives 0 to 100% high time on a channel; one
 * count is 2 clocks, 13.3ns, 0.535% duty.
 *
 * Channel A high = buck high-side FET on, so the buck duty Db (buck high
 * side on) is A / 187.  Channel B high = boost high-side FET on, so the
 * boost duty DB (boost low side on) is 1 - B / 187.  The averaged
 * inductor voltage is vL = Db * VIN - (1 - DB) * VOUT.
 *
 * Mode selection compares M = VOUT / VIN, VOUT measured, with
 * hysteresis:
 * buck to buck-boost above 0.90, back below 0.86; buck-boost to boost
 * above 1.14, back below 1.10 (initial values).
 *
 * Buck-boost mode holds DB at 0.20.  With the buck leg's highest duty of
 * 184 / 187 that reaches M = 0.984 / 0.80 = 1.23, so the whole band from
 * 0.86 to 1.14 is inside it with duty left for the current loop.  DB 0.10
 * reaches only M = 1.10 and leaves 1.10 to 1.14 out of reach.
 *
 * The active legs hold at least 3 counts (40ns) high and low: the SiC634
 * needs a PWM high pulse of at least 30ns (tPWM_ON_MIN, Vishay 76784
 * p.4), 2 counts would be 26.7ns.  Its minimum low pulse is not
 * specified; the same 3 counts apply.
 *
 * In buck mode the boost leg holds its high side on; one period in 8
 * carries a 15-count (200ns) low pulse on that leg so its bootstrap
 * capacitor (100nF, internal Schottky diode) recharges.  The SiC634 data
 * sheet gives no refresh rule; pulse and interval are initial values.  In boost mode the buck leg does the same.  The
 * average effect, DB_r = 15 / 187 / 8 = 1.0%, is part of the duty
 * mapping, which keeps vL continuous across every mode change.
 *
 * The active legs' compare values carry 10 fractional bits; a first-order
 * sigma-delta (error feedback) turns them into whole counts per period, so
 * the mean over many periods matches the fraction within 1/1024 count.
 *
 * The module is plain C11 with no SDK (software development kit) header:
 * the host suite builds it.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_MOD_H
#define RPBB_MOD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief System clock in Hz (decision D8). */
#define RPBB_CLK_SYS_HZ 150000000u
/** @brief PWM counter TOP in phase-correct mode. */
#define RPBB_PWM_TOP 186u
/** @brief Compare value of 100% high time: TOP + 1. */
#define RPBB_PWM_COUNTS 187u
/** @brief One PWM period in clk_sys cycles: 2 * (TOP + 1). */
#define RPBB_PERIOD_CLKS 374u
/** @brief PWM periods per control tick (control interrupt every 4 periods). */
#define RPBB_PERIODS_PER_TICK 4u
/** @brief One control tick in clk_sys cycles: 1496, 9.973us. */
#define RPBB_TICK_CLKS (RPBB_PERIOD_CLKS * RPBB_PERIODS_PER_TICK)
/** @brief Fractional bits of a compare value before dither. */
#define RPBB_FRAC_BITS 10u
/** @brief One whole compare count in the fixed-point form. */
#define RPBB_FRAC_ONE (1u << RPBB_FRAC_BITS)

/** @brief Converter mode; numbering is internal, see rpbb_mod_status_bits(). */
typedef enum {
    RPBB_MODE_BUCK = 0,      /**< boost leg held high side on */
    RPBB_MODE_BUCKBOOST = 1, /**< both legs switch, DB fixed */
    RPBB_MODE_BOOST = 2,     /**< buck leg held high side on */
} rpbb_mode_t;

/** @brief Modulator parameters; rpbb_mod_default_cfg() gives initial values. */
typedef struct {
    uint16_t buck_to_bb_pm;    /**< buck to buck-boost when M > this / 1000 */
    uint16_t bb_to_buck_pm;    /**< buck-boost to buck when M < this / 1000 */
    uint16_t bb_to_boost_pm;   /**< buck-boost to boost when M > this / 1000 */
    uint16_t boost_to_bb_pm;   /**< boost to buck-boost when M < this / 1000 */
    float bb_boost_duty;       /**< DB in buck-boost mode, 0 to 1 */
    uint16_t refresh_counts;   /**< low pulse of the passive leg, counts */
    uint8_t refresh_interval;  /**< one refresh pulse every this many periods */
    uint16_t min_pulse_counts; /**< shortest high or low time of an active leg */
    uint8_t precharge_periods; /**< both legs low after start, periods */
} rpbb_mod_cfg_t;

/** @brief Period-average duties of one converter. */
typedef struct {
    float db; /**< buck high side on, 0 to 1 */
    float dB; /**< boost low side on, 0 to 1 */
} rpbb_duty_t;

/** @brief Modulator state of one converter. */
typedef struct {
    rpbb_mod_cfg_t cfg;      /**< parameters */
    rpbb_mode_t mode;        /**< present mode */
    bool on;                 /**< switching (after rpbb_mod_start()) */
    uint8_t precharge_left;  /**< precharge periods still to emit */
    bool skipping;           /**< pulse skipping: legs held off (OE high) */
    uint32_t skipped;        /**< periods of the present skip, saturating */
    uint8_t refresh_phase;   /**< period index within the refresh interval */
    uint32_t a_q;            /**< channel A compare value, Q10 counts */
    uint32_t b_q;            /**< channel B compare value, Q10 counts */
    uint32_t a_res;          /**< channel A sigma-delta residue, Q10 */
    uint32_t b_res;          /**< channel B sigma-delta residue, Q10 */
} rpbb_mod_t;

/**
 * @brief Fill @p cfg with the initial parameters.
 *
 * Thresholds 900 / 860 / 1140 / 1100 per mille, DB 0.20 in buck-boost,
 * refresh 15 counts every 8 periods, active-leg minimum pulse 3 counts
 * (40ns), precharge 10 periods (24.9us).
 *
 * @param cfg parameters to fill
 */
void rpbb_mod_default_cfg(rpbb_mod_cfg_t *cfg);

/**
 * @brief Initialise a modulator: off, buck mode, residues 0.
 * @param m   modulator
 * @param cfg parameters, copied; NULL takes rpbb_mod_default_cfg()
 */
void rpbb_mod_init(rpbb_mod_t *m, const rpbb_mod_cfg_t *cfg);

/**
 * @brief The mode that follows @p cur for a target and an input voltage.
 *
 * Every comparison is strict, in integer millivolts: from buck the mode
 * changes at VOUT * 1000 > VIN * buck_to_bb_pm, not at equality.  A jump
 * over buck-boost (buck to boost, boost to buck) happens when M crosses
 * both thresholds at once.  VIN 0 keeps @p cur.
 *
 * @param cur        present mode
 * @param cfg        thresholds
 * @param vout_mv    output voltage target, mV
 * @param vin_mv     measured input voltage, mV
 * @return the new mode
 */
rpbb_mode_t rpbb_mod_select(rpbb_mode_t cur, const rpbb_mod_cfg_t *cfg,
                            uint32_t vout_mv, uint32_t vin_mv);

/**
 * @brief Run rpbb_mod_select() on the modulator's own mode with the
 *        measured output voltage.
 *
 * The mode follows the measured VOUT_PRE, not the target: each mode
 * applies both signs of inductor voltage only over its own range of
 * M = VOUT / VIN (buck up to 0.98, buck-boost up to 1.23, boost from
 * 1.01, with the 3-count minimum pulse), and the hysteresis band of each
 * mode lies inside that range.  Selected on the target, a falling target
 * picked buck-boost or buck while VOUT was still above what they hold
 * (IL -13.8A on a 15V to 5V ramp from 8V with FPWM 1), and a rising one
 * picked boost for an output still below VIN, where the held-on buck
 * leg leaves no negative inductor voltage (a short ran IL away).
 *
 * @param m       modulator
 * @param vout_mv measured output voltage (VOUT_PRE), mV
 * @param vin_mv  measured input voltage, mV
 * @return the mode after the update
 */
rpbb_mode_t rpbb_mod_update_mode(rpbb_mod_t *m, uint32_t vout_mv,
                                 uint32_t vin_mv);

/**
 * @brief Average boost-leg (buck mode) or buck-leg (boost mode) duty that
 *        the refresh pulses cause: refresh_counts / 187 / refresh_interval.
 * @param cfg parameters
 * @return the duty, 0 to 1
 */
float rpbb_mod_refresh_duty(const rpbb_mod_cfg_t *cfg);

/**
 * @brief Map an inductor voltage demand to duties in the present mode.
 *
 * | Mode       | Db                          | DB                           |
 * |------------|-----------------------------|------------------------------|
 * | buck       | (VOUT (1 - DB_r) + vL) / VIN | DB_r                        |
 * | buck-boost | (VOUT (1 - DB_bb) + vL) / VIN | DB_bb                      |
 * | boost      | 1 - Db_r                    | 1 - (VIN (1 - Db_r) - vL) / VOUT |
 *
 * The result is clamped to 0 to 1.  Inside the clamp the applied inductor
 * voltage Db * VIN - (1 - DB) * VOUT equals @p vl in every mode.  VIN and
 * VOUT under 0.1V count as 0.1V.
 *
 * @param m    modulator (mode and parameters)
 * @param vl   inductor voltage demand, V
 * @param vin  measured input voltage, V
 * @param vout measured output voltage, V
 * @return the duties
 */
rpbb_duty_t rpbb_mod_map(const rpbb_mod_t *m, float vl, float vin, float vout);

/**
 * @brief The averaged inductor voltage a pair of duties applies.
 * @param d    duties
 * @param vin  input voltage, V
 * @param vout output voltage, V
 * @return Db * VIN - (1 - DB) * VOUT, V
 */
float rpbb_mod_applied_vl(rpbb_duty_t d, float vin, float vout);

/**
 * @brief Take new duties for the following periods.
 *
 * An active leg's compare value is clamped to min_pulse_counts ..
 * 187 - min_pulse_counts; a passive leg (boost leg in buck mode, buck leg
 * in boost mode) ignores its duty and holds 187 counts with the refresh
 * pulse.
 *
 * @param m modulator
 * @param d duties, normally from rpbb_mod_map()
 */
void rpbb_mod_set(rpbb_mod_t *m, rpbb_duty_t d);

/**
 * @brief Start switching: precharge_periods of both legs low (both low
 *        sides on, both bootstrap capacitors charge), then the set duties.
 *        Residues and refresh phase restart at 0.
 * @param m modulator
 */
void rpbb_mod_start(rpbb_mod_t *m);

/**
 * @brief Stop switching: every following word is 0.
 * @param m modulator
 */
void rpbb_mod_stop(rpbb_mod_t *m);

/** @brief A skip at least this long (1ms) ends with a precharge. */
#define RPBB_MOD_SKIP_PRECHARGE_PERIODS 401u

/**
 * @brief Enter or leave pulse skipping (PFM with the current demand at
 *        0A).
 *
 * While skipping, every word is 0 and @c skipping is true: the hardware
 * layer then holds both legs' OE high, so the SiC634 inputs float and
 * both FETs of each leg are off; no energy moves in either direction.
 * Leaving a skip of 401 periods (1ms) or more runs the precharge again,
 * since the bootstrap capacitors are not refreshed while skipping.
 *
 * @param m    modulator
 * @param skip true to skip
 */
void rpbb_mod_skip(rpbb_mod_t *m, bool skip);

/**
 * @brief Produce the compare words of the next @p n periods.
 *
 * Word layout as the RP2350 PWM CC register: channel A in bits 15:0,
 * channel B in bits 31:16.  Off, skip and precharge periods give 0.
 *
 * @param m     modulator
 * @param words output, @p n words
 * @param n     number of periods
 */
void rpbb_mod_fill(rpbb_mod_t *m, uint32_t *words, size_t n);

/**
 * @brief Pack two compare values into one CC word.
 * @param a channel A counts
 * @param b channel B counts
 * @return a | b << 16
 */
uint32_t rpbb_mod_word(uint16_t a, uint16_t b);

/**
 * @brief TPS55285 STATUS[1:0] of a mode: 00b boost, 01b buck,
 *        10b buck-boost.
 * @param mode mode
 * @return the two bits
 */
uint8_t rpbb_mod_status_bits(rpbb_mode_t mode);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_MOD_H */
