/**
 * @file
 * @brief The balance node's path for a digital accelerometer without an
 *        index: samples on the sensor's own clock in, a report a window
 *        out with the 1x magnitude at the frequency the signal shows.
 *
 * Parts.  vibe_clock times the sensor's sample clock against the host's
 * from the FIFO watermark marks; vibe_peak finds the 1x in the last
 * VIBE_PEAK_N samples every VIBE_DIG_FIND_EVERY samples; vibe_demod
 * demodulates in its no-index mode at that frequency.
 *
 * The frequency.  With an rpm from the panel (the ESC's telemetry, the
 * phase tap or a typed rpm, vibe_dig_set_rpm()), the peak is searched
 * within VIBE_DIG_HINT_PCT of it; a peak found there is the frequency,
 * otherwise the panel's rpm itself.  Without one the whole band of the
 * set-up is searched.  The demodulator's rpm moves when the frequency
 * moves by more than 1/VIBE_DIG_MOVE_DIV.  With neither a peak nor an rpm
 * no frequency is known: the reports carry VIBE_F_NO_INDEX without
 * VIBE_F_VALID, and their magnitudes read 0.
 *
 * Clocks.  Everything inside runs on the samples' clock at the nominal
 * rate.  A report's rpm is turned to the host's clock with the measured
 * rate, and its time is the host's time of its last sample.
 *
 * Samples are signed counts; the demodulator takes them shifted by
 * cfg.offset so that 0 and cfg.adc_max are the sensor's ends (clipped).
 *
 * Integer only.  Pure C, no SDK.  Host-tested in test_vibe_dig.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "vibe_clock.h"
#include "vibe_demod.h"
#include "vibe_peak.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Samples between two searches for the 1x: 250ms at 3,200Hz. */
#define VIBE_DIG_FIND_EVERY 800u
/** @brief Half the band searched around the panel's rpm, %. */
#define VIBE_DIG_HINT_PCT 8u
/** @brief The demodulator's rpm follows a move of more than 1/this. */
#define VIBE_DIG_MOVE_DIV 1000u
/** @brief The rpm the demodulator runs at while no frequency is known. */
#define VIBE_DIG_IDLE_RPM_X10 60000u

/** @brief The path's settings. */
typedef struct {
    uint32_t fs_hz;            /**< the sensor's nominal rate, Hz */
    uint32_t window;           /**< samples a report */
    uint32_t ug_per_count_q16; /**< µg a count, x 65,536 */
    int32_t  offset;           /**< added to each sample for the demodulator */
    uint16_t adc_max;          /**< the shifted samples' top: clipped there and at 0 */
    uint16_t dc_min;           /**< the lowest DC, shifted counts, for VIBE_F_DC_OK */
    uint16_t dc_max;           /**< the highest */
    uint8_t  rev_min;          /**< the fewest samples a turn (vibe_cfg_t::rev_min) */
    uint32_t lo_mhz;           /**< the band searched without the panel's rpm, mHz */
    uint32_t hi_mhz;           /**< its top */
} vibe_dig_cfg_t;

/**
 * @brief Fills @p cfg for the ADXL345 as the balance node sets it up:
 *        3,200Hz, 250ms windows (800 samples), 3.9mg a count, ±16g full
 *        resolution shifted by 4,096 into 0 to 8,190 (the lowest bit is 0
 *        at 3,200Hz, so +4,094 is the top the part reaches and is
 *        clipped there), DC within ±2g
 *        (VIBE_F_DC_OK: the axis across the shaft sees at most 1g of
 *        gravity and the part's ±150mg of zero-g offset), 5 samples a turn
 *        at the least (38,400rpm, the 2x at 1,280Hz under the 1,600Hz
 *        Nyquist frequency), the 1x searched from 10Hz to 640Hz.
 *
 * @param cfg  The settings to fill.
 */
void vibe_dig_cfg_default(vibe_dig_cfg_t *cfg);

/**
 * @brief Called once for each report.
 *
 * @param r       The report; rpm on the host's clock.  Valid for the call.
 * @param end_us  The host's time of the window's last sample, us; 0 before
 *                the first mark.
 * @param ctx     The context given to vibe_dig_init().
 */
typedef void (*vibe_dig_fn)(const vibe_report_t *r, uint64_t end_us, void *ctx);

/** @brief The path's state. */
typedef struct {
    vibe_dig_cfg_t cfg;          /**< the settings */
    vibe_dig_fn fn;              /**< the report callback */
    void *ctx;                   /**< its context */
    vibe_demod_t d;              /**< the demodulator */
    vibe_clock_t clk;            /**< the sensor's clock */
    vibe_peak_t pk;              /**< the 1x finder */
    int16_t ring[VIBE_PEAK_N];   /**< the last samples, signed */
    int16_t lin[VIBE_PEAK_N];    /**< the ring oldest first, for a search */
    uint32_t ring_at;            /**< the next slot written */
    uint32_t ring_n;             /**< samples in the ring */
    uint32_t samples;            /**< samples pushed since the start, wraps */
    uint32_t base;               /**< sample number of the demodulator's sample 0 */
    uint32_t to_find;            /**< samples until the next search */
    uint32_t rpm_hint;           /**< the panel's rpm, 0 none */
    uint32_t rpm_x10_s;          /**< the demodulator's rpm on the samples' clock, 0 none known */
    vibe_peak_res_t peak;        /**< the last search's result */
    uint8_t blades;              /**< the blade count */
} vibe_dig_t;

/**
 * @brief Starts the path: no marks, no samples, no frequency.
 *
 * @param g    The state.
 * @param cfg  The settings; copied.
 * @param fn   Called for each report; NULL drops them.
 * @param ctx  Passed to @p fn.
 */
void vibe_dig_init(vibe_dig_t *g, const vibe_dig_cfg_t *cfg, vibe_dig_fn fn, void *ctx);

/**
 * @brief Samples were lost: the ring, the frequency found, the
 *        demodulator and the clock start again from the next sample.  The
 *        sample count, the panel's rpm and the blade count stay; until the
 *        next search (VIBE_DIG_FIND_EVERY samples) the frequency is the
 *        panel's rpm, or none.
 *
 * @param g  The state.
 */
void vibe_dig_restart(vibe_dig_t *g);

/**
 * @brief The panel's rpm.
 *
 * @param g    The state.
 * @param rpm  The rpm on the host's clock, 0 for none.
 */
void vibe_dig_set_rpm(vibe_dig_t *g, uint32_t rpm);

/**
 * @brief The blade count for the blade-pass and the 1x search.
 *
 * @param g       The state.
 * @param blades  0 to VIBE_BLADES_MAX.
 */
void vibe_dig_set_blades(vibe_dig_t *g, uint8_t blades);

/**
 * @brief A FIFO watermark mark: sample @p n (the count of samples the
 *        sensor had produced) at host time @p t_us.
 *
 * @param g     The state.
 * @param n     The sample count at the mark.
 * @param t_us  The stamp, us.
 * @return      What the clock did with it; VIBE_CLOCK_GAP restarts the
 *              path as vibe_dig_restart() does, keeping this mark.
 */
vibe_clock_res_t vibe_dig_mark(vibe_dig_t *g, uint32_t n, uint64_t t_us);

/**
 * @brief Pushes samples; searches the 1x when due; closes the windows
 *        they complete.
 *
 * @param g  The state.
 * @param x  The samples, signed counts.
 * @param n  How many.
 */
void vibe_dig_push(vibe_dig_t *g, const int16_t *x, size_t n);

/**
 * @brief The measured rate.
 *
 * @param g  The state.
 * @return   mHz.
 */
uint32_t vibe_dig_odr_mhz(const vibe_dig_t *g);

#ifdef __cplusplus
}
#endif
