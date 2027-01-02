/**
 * @file
 * @brief The pulse input's capture: one PIO (programmable input/output) state
 *        machine on one input pin (pulse_cap.pio) and one DMA (direct memory
 *        access) channel that collects its words in a ring.
 *
 * One capture at a time.  Nothing here drives the pin.
 *
 * Pull-up.  The pin's pull-up is on while the capture runs.  It serves a
 * sensor with an open collector and one that drives both levels, and an open
 * pin reads high, which gives no pulse.  Erratum RP2350-E9 concerns the
 * pull-down; the pull-up still works.
 *
 * Time.  The counter starts at 0 when the state machine is enabled.
 * pulse_cap_start_us() is the microsecond timer at that instant, to about
 * 1us.  The timer ticks from clk_ref and the counter from clk_sys; with both
 * clocks from the crystal oscillator, as the SDK (software development kit)
 * sets them up, they do not drift apart.
 *
 * One pass: pulse_cap_dropped(), then pulse_cap_wr(), then the timer, then
 * pulse_in_step().  The reader does not run while pulse_cap_start() or
 * pulse_cap_stop() does.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_PULSE_CAP_H
#define RCBENCH_PULSE_CAP_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What a start came to. */
typedef enum {
    PULSE_CAP_OK = 0,     /**< the capture runs                             */
    PULSE_CAP_BAD,        /**< the hold-off is outside its range, or the
                               system clock is not PULSE_IN_SYS_HZ          */
    PULSE_CAP_NO_PIO,     /**< no block that reaches the pin has 10 words
                               and a state machine                          */
    PULSE_CAP_NO_DMA      /**< no DMA channel                               */
} pulse_cap_result_t;

/**
 * @brief Claim a state machine and a DMA channel and start the capture.  A
 *        capture that runs is stopped first.
 *
 * @param pin      GPIO of the sensor's signal.
 * @param hold_ns  The hold-off, 1 to PULSE_IN_HOLD_MAX_NS; usually
 *                 PULSE_IN_HOLD_NS.
 * @return         PULSE_CAP_OK, or the reason with nothing claimed.
 */
pulse_cap_result_t pulse_cap_start(uint8_t pin, uint32_t hold_ns);

/**
 * @brief Stop the capture and give back what it claimed.  The pin is left an
 *        input with its pull-down on.  No effect when none runs.
 */
void pulse_cap_stop(void);

/**
 * @brief Whether the capture runs.
 *
 * @return true while it does.
 */
bool pulse_cap_running(void);

/**
 * @brief The microsecond timer when the counter began.
 *
 * @return The timer's value.
 */
uint64_t pulse_cap_start_us(void);

/**
 * @brief The ring, PULSE_IN_RING_WORDS words.
 *
 * @return The ring.
 */
const volatile uint32_t *pulse_cap_ring(void);

/**
 * @brief The slot the DMA writes next.
 *
 * @return The slot; 0 when the capture does not run.
 */
uint32_t pulse_cap_wr(void);

/**
 * @brief Whether the state machine dropped a word, its FIFO (first in, first
 *        out) being full, since the last call.  Clears the flag.
 *
 * @return true when it did.
 */
bool pulse_cap_dropped(void);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_PULSE_CAP_H */
