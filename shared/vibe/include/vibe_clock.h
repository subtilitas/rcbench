/**
 * @file
 * @brief A sensor's own sample clock timed against the host's: marks of
 *        (sample number, µs) in, the measured rate and the time of any
 *        sample out.
 *
 * A digital accelerometer such as the ADXL345 samples on its own
 * oscillator, whose tolerance its data sheet does not state.  Each FIFO
 * watermark interrupt is a mark: the host stamps it with its own clock
 * (the ESP32-C6's esp_timer, from its 40MHz crystal) and knows which
 * sample filled the FIFO to the watermark.  The rate is the slope from the
 * oldest kept mark to the newest, over at most VIBE_CLOCK_MARKS marks; a
 * longer span makes the stamps' jitter count for less.
 *
 * Until the kept marks span VIBE_CLOCK_SPAN_MIN_US, the rate is the
 * nominal one.  A mark more than VIBE_CLOCK_GAP_SAMPLES from where the
 * marks so far put it is a gap (samples lost to a full FIFO, or a stamp
 * taken late): the clock starts again from that mark and says so.
 *
 * Integer only.  Pure C, no SDK.  Host-tested in test_vibe_clock.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Marks kept: 128 marks of 16 samples at 3,200Hz span 640ms. */
#define VIBE_CLOCK_MARKS 128u
/** @brief The span below which the nominal rate stands, µs. */
#define VIBE_CLOCK_SPAN_MIN_US 200000u
/** @brief Samples a mark may sit from its prediction before it is a gap. */
#define VIBE_CLOCK_GAP_SAMPLES 3u

/** @brief One mark. */
typedef struct {
    uint32_t n;     /**< the sample number, wraps */
    uint64_t t_us;  /**< when it was taken, host µs */
} vibe_clock_mark_t;

/** @brief The clock's state. */
typedef struct {
    uint32_t nominal_mhz;                 /**< the rate before a span, mHz */
    vibe_clock_mark_t m[VIBE_CLOCK_MARKS]; /**< the kept marks, a ring */
    uint32_t count;                       /**< marks in the ring */
    uint32_t at;                          /**< the next slot written */
    uint32_t gaps;                        /**< gaps found since vibe_clock_init() */
} vibe_clock_t;

/** @brief What a mark did. */
typedef enum {
    VIBE_CLOCK_TAKEN = 0, /**< kept */
    VIBE_CLOCK_GAP,       /**< off the line: the clock starts again from it */
    VIBE_CLOCK_REFUSED    /**< not after the newest mark, in samples or time: dropped */
} vibe_clock_res_t;

/**
 * @brief Starts the clock with no marks.
 *
 * @param c            The state.
 * @param nominal_mhz  The rate the sensor is set to, mHz (3,200,000 for
 *                     3,200Hz); 0 is taken as 1.
 */
void vibe_clock_init(vibe_clock_t *c, uint32_t nominal_mhz);

/**
 * @brief Adds a mark.
 *
 * @param c     The state.
 * @param n     The sample number the mark belongs to.
 * @param t_us  Its stamp, host µs.
 * @return      What the mark did.
 */
vibe_clock_res_t vibe_clock_mark(vibe_clock_t *c, uint32_t n, uint64_t t_us);

/**
 * @brief The measured rate: the slope over the kept marks, or the nominal
 *        rate while they span less than VIBE_CLOCK_SPAN_MIN_US.
 *
 * @param c  The state.
 * @return   mHz.
 */
uint32_t vibe_clock_rate_mhz(const vibe_clock_t *c);

/**
 * @brief When a sample was taken, on the host's clock.
 *
 * @param c  The state.
 * @param n  The sample number (within 2^31 of the newest mark).
 * @return   µs; 0 before the first mark.
 */
uint64_t vibe_clock_time(const vibe_clock_t *c, uint32_t n);

#ifdef __cplusplus
}
#endif
