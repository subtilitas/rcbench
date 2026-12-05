/**
 * @file rpbb_pwm.h
 * @brief PWM (pulse-width modulation) slices, compare DMA (direct memory
 *        access) rings and leg enable lines of the rpbb board.
 *
 * Slice 0 (converter 1 on GPIO0/1) and slices 1 and 5 (converter 2:
 * buck leg GPIO2 on slice 1 channel A, boost leg GPIO11 on slice 5
 * channel B) run phase-correct at TOP 186, divider 1: 374 clk_sys cycles, 2.493us,
 * 401.07kHz at 150MHz, all in phase from one enable mask.  Per slice one
 * DMA channel, paced by the slice's wrap, writes the CC register from an
 * 8-word ring with the layout rpbb_mod_fill() produces (channel A in bits
 * 15:0, B in 31:16); the ring starts at word 7 (rpbb_hwseq.h).  Slices 1
 * and 5 read the same ring of converter 2 with one channel each, so both
 * legs get the words of one period at the same wrap; slice 1 channel B
 * and slice 5 channel A have no pin with the PWM function.
 *
 * Slice 3 has no pin (GPIO6/7 are the SIO lines OE2A/OE2B) and runs as
 * slices 0, 1 and 5 do: its wrap paces the ADC conversions, so no DMA
 * request is shared between channels.
 *
 * Slice 2 has no pin either (GPIO4/5 are OE1A/OE1B) and is the
 * control tick: free-running at TOP 1495, 1496 cycles = 4 PWM periods,
 * counter preset to 1122, so its wrap interrupt comes at wrap 4k + 1 of
 * slices 0, 1 and 5.  All five start in one register write.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_PWM_H
#define RPBB_PWM_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#include "rpbb_pins.h" /* RPBB_PWM_SLICE_TICK, RPBB_PWM_SLICE_ADC */

/**
 * @brief Set up the five slices (stopped, compare 0), hand the four leg
 *        GPIO from SIO (low) to the PWM function (low while stopped at
 *        compare 0), and start the three compare DMA channels (waiting
 *        for the first wrap).
 */
void rpbb_pwm_init(void);

/** @brief Start slices 0, 1, 2, 3 and 5 in the same clock cycle. */
void rpbb_pwm_start(void);

/**
 * @brief The 4 ring words of converter @p conv the tick fills now.
 * @param conv 0 or 1
 * @param late set when the DMA was not on a half boundary, or (converter
 *             2) its two channels were not on the same word
 * @return pointer to 4 words in the ring
 */
uint32_t *rpbb_pwm_fill_words(unsigned conv, bool *late);

/**
 * @brief Leg enable of converter @p conv: both OE lines low (on) or high.
 * @param conv 0 or 1
 * @param on   true to let both legs switch
 */
void rpbb_pwm_legs(unsigned conv, bool on);

/** @brief All four OE lines high, from any context on either core. */
void rpbb_pwm_all_legs_off(void);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_PWM_H */
