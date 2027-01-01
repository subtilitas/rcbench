/**
 * @file
 * @brief The pulse input: edge stamps of an rpm sensor in, frequency and rpm
 *        out.
 *
 * Words.  The capture (rp2350/pulse_cap.pio) pushes one word for a rising
 * edge: its down counter, which starts at 0 and loses 1 a tick.  A tick is 4
 * system clocks, 26.7ns at 150MHz.  The ticks since the start are 0 less the
 * word, modulo 2^32 (114.5s).
 *
 * Ring.  A DMA (direct memory access) channel writes the words into a ring of
 * PULSE_IN_RING_WORDS words, endlessly.  The capture clears the ring before
 * it starts.  pulse_in_step() takes what was written since the last call.
 * When the channel laps the reader, the slot of the word taken last holds
 * another word: the reader drops the ring's content and its history and
 * reports an overrun.
 *
 * Window.  The value is the mean over the newest pulses: the fewest whole
 * mechanical turns that span PULSE_IN_SPAN_MIN_US or more.  Whole turns
 * cancel marks that are unevenly spaced.  Where one turn is longer than
 * PULSE_IN_QUIET_US, the window is the most pulses that fit into that time.
 *
 * No value.  The state says why there is none; the frequency and the rpm are
 * then 0 and mean nothing.
 *
 * Pure C, no SDK (software development kit), no floating point.  Host-tested
 * in test_pulse_in, and behind the PIO (programmable input/output) program in
 * test_pulse_pio.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The system clock the capture needs. */
#define PULSE_IN_SYS_HZ 150000000u
/** @brief Ticks a second: one in 4 system clocks. */
#define PULSE_IN_TICK_HZ (PULSE_IN_SYS_HZ / 4u)
/** @brief Words in the capture's ring: 51ms at 20kHz. */
#define PULSE_IN_RING_WORDS 1024u
/** @brief Edges the reader keeps, a power of two: 20ms at 25kHz. */
#define PULSE_IN_EDGES 512u
/** @brief The shortest window. */
#define PULSE_IN_SPAN_MIN_US 20000u
/** @brief The longest window, and the silence after which there is no pulse:
 *         4Hz. */
#define PULSE_IN_QUIET_US 250000u
/** @brief Allowance on PULSE_IN_QUIET_US for the error of the start time and
 *         of a stamp, so a period of 250ms is still a period. */
#define PULSE_IN_SLACK_US 2u
/** @brief The highest frequency with a value.  The check allows 1% more for
 *         jitter. */
#define PULSE_IN_HZ_MAX 20000u
/** @brief The most pulses in a mechanical turn. */
#define PULSE_IN_PER_TURN_MAX 84u
/** @brief The usual hold-off: a low shorter than this starts no pulse. */
#define PULSE_IN_HOLD_NS 5000u
/** @brief The longest hold-off: half a period at 20kHz. */
#define PULSE_IN_HOLD_MAX_NS 25000u

/** @brief What the input has to say. */
typedef enum {
    PULSE_IN_WAIT = 0,   /**< pulses or none yet, too few for a value       */
    PULSE_IN_RUNS,       /**< a value                                       */
    PULSE_IN_QUIET,      /**< no pulse for PULSE_IN_QUIET_US                */
    PULSE_IN_FAST        /**< over PULSE_IN_HZ_MAX: no value                */
} pulse_in_state_t;

/** @brief One reading. */
typedef struct {
    pulse_in_state_t state; /**< whether the next two hold a value          */
    bool     overrun;     /**< this call found edges lost                   */
    uint32_t chz;         /**< pulses a second in 0.01Hz; 0 without a value */
    uint32_t rpm;         /**< mechanical rpm; 0 without a value            */
    uint32_t age_ms;      /**< since the newest edge, or since the start    */
    uint32_t window;      /**< pulses the value is the mean of              */
    uint32_t edges;       /**< edges taken since the start, modulo 2^32     */
    uint32_t overruns;    /**< calls that found edges lost                  */
} pulse_in_reading_t;

/** @brief The reader: its place in the ring and the newest edges. */
typedef struct {
    uint32_t hist[PULSE_IN_EDGES]; /**< edge ticks modulo 2^32              */
    uint32_t head;      /**< the history's next slot                        */
    uint32_t n;         /**< edges in the history                           */
    uint32_t rd;        /**< the ring's next slot to read                   */
    uint32_t last;      /**< the word taken last, in slot rd - 1            */
    uint64_t t_word;    /**< tick of the word taken last                    */
    uint64_t t_last;    /**< tick of the newest edge, the start or a loss   */
    uint64_t t_call;    /**< tick of the last call                          */
    uint32_t edges;     /**< edges taken                                    */
    uint32_t overruns;  /**< calls that found edges lost                    */
} pulse_in_t;

/**
 * @brief The ticks of a time since the capture's start.
 *
 * @param us  Microseconds.
 * @return    Ticks, 37.5 a microsecond, rounded down.
 */
uint64_t pulse_in_ticks(uint64_t us);

/**
 * @brief The hold-off in ticks for the capture.
 *
 * @param ns  The hold-off, 1 to PULSE_IN_HOLD_MAX_NS.
 * @return    Ticks, rounded up; 0 for a hold-off outside the range.
 */
uint32_t pulse_in_hold_ticks(uint32_t ns);

/**
 * @brief Pulses a mechanical turn of a sensor on one motor phase.
 *
 * @param poles      The motor's magnets: even, 2 or more.
 * @param per_eturn  Pulses the sensor gives in one electrical turn.
 * @return           The pulses, 1 to PULSE_IN_PER_TURN_MAX; 0 when the poles
 *                   are odd or the product is outside the range.
 */
uint32_t pulse_in_per_turn(uint32_t poles, uint32_t per_eturn);

/**
 * @brief Start reading at the ring's slot 0, as the capture starts.
 *
 * @param p  The reader.
 */
void pulse_in_init(pulse_in_t *p);

/**
 * @brief Take the new edges and give a reading.
 *
 * Called every 20ms or so.  A call more than 57.2s after the one before drops
 * the edges between them and reports an overrun, because a word no longer
 * says which wrap of the counter it is from.
 *
 * @param p         The reader.
 * @param ring      The capture's ring, PULSE_IN_RING_WORDS words.
 * @param wr        The slot the DMA writes next.  Read before @p now.
 * @param now       The present tick: pulse_in_ticks() of the time since the
 *                  capture's start.
 * @param dropped   The capture dropped a word since the last call.
 * @param per_turn  Pulses a mechanical turn, 1 to PULSE_IN_PER_TURN_MAX.  It
 *                  may change between two calls.
 * @param out       The reading.
 * @return          false, with the edges left in the ring, when a pointer is
 *                  NULL or @p per_turn is outside its range.
 */
bool pulse_in_step(pulse_in_t *p, const volatile uint32_t *ring, uint32_t wr,
                   uint64_t now, bool dropped, uint32_t per_turn,
                   pulse_in_reading_t *out);

#ifdef __cplusplus
}
#endif
