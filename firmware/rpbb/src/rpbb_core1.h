/**
 * @file rpbb_core1.h
 * @brief Core 1 of the rpbb firmware: the control tick of both
 *        converters and the trip interrupt.
 *
 * Core 1 owns two interrupts and nothing else:
 *
 * - Trip interrupt (IO_IRQ_BANK0, priority 0, the highest): a rising edge
 *   on TRIP_I1, TRIP_V1, TRIP_I2 or TRIP_V2 sets all four OE lines high
 *   when that converter's trips count (levels read back, converter
 *   started) and marks the edge for the next tick.
 * - Control tick (PWM_IRQ_WRAP_0 of slice 2, priority 40h), every
 *   9.973us, one wrap after every 4th PWM wrap.  In order: take 4 ADC
 *   entries and scale them; read the trip, clamp and EN lines; step the
 *   ADS131M08 read; take core 0's newest command; run rpbb_ctl_step()
 *   (requests, fault policy, disconnect sequence, both converters'
 *   control steps, discharge); on a new latch set all four OE lines high
 *   at once; then per converter fill its compare ring half and write
 *   DISCH low, OE, DCON and DISCH high in that order; count the
 *   heartbeat.
 *
 * Core 0 hands its commands (rpbb_cmds_t) to core 1 through a
 * sequence-locked mailbox; core 1 takes a new one at the next tick and
 * keeps the last one while core 0 is writing.  Core 0 reads core 1's
 * state through a sequence-locked copy that core 1 refreshes every 64
 * ticks (0.64ms).  The console can put a fixed compare word on a slice
 * whose converter is not asked to run, while its legs stay off (bring-up
 * step 4).  Once the converter is asked to run, its slice gets 0 or
 * control words, and its legs stay off until both compare ring halves
 * hold them (2 ticks), so no test word reaches a switching leg.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_CORE1_H
#define RPBB_CORE1_H

#include <stdbool.h>
#include <stdint.h>

#include "rpbb_ctl.h"
#include "rpbb_fault.h"
#include "rpbb_scale.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Core 1's state as core 0 sees it. */
typedef struct {
    rpbb_sample_t s;          /**< measurements */
    rpbb_report_t r;          /**< control report (rpbb_ctl_report()) */
    uint32_t ticks;           /**< control ticks */
    uint32_t adc_late;        /**< ticks with more than 4 ADC entries */
    uint32_t cc_late;         /**< ticks off a compare ring half boundary */
    uint32_t trip_edges;      /**< trip edges seen by the interrupt */
    uint32_t cmd_taken;       /**< commands taken from the mailbox */
} rpbb_core1_view_t;

/**
 * @brief Set up the PWM slices, the ADC sequence and the control state,
 *        launch core 1 and wait for its first ticks.
 * @param cause reset cause, for the fault state
 */
void rpbb_core1_start(rpbb_reset_t cause);

/**
 * @brief Heartbeat count, advanced by every tick.
 * @return the count
 */
uint32_t rpbb_core1_ticks(void);

/**
 * @brief A consistent copy of core 1's state (at most 0.64ms old).
 * @param v copy
 */
void rpbb_core1_view(rpbb_core1_view_t *v);

/**
 * @brief Hand core 0's commands to core 1 (core 0 only).
 * @param c commands, copied
 */
void rpbb_core1_command(const rpbb_cmds_t *c);

/**
 * @brief A fixed compare word for the slices of stopped converters; their
 *        legs stay off.
 * @param word CC word, channel A in bits 15:0, B in 31:16; 0 ends it
 */
void rpbb_core1_set_test_word(uint32_t word);

/**
 * @brief State of the heartbeat line, from core 0: false once core 0
 *        found the tick stopped.
 * @param ok heartbeat line running
 */
void rpbb_core1_set_hb_line(bool ok);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_CORE1_H */
