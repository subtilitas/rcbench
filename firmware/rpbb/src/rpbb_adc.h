/**
 * @file rpbb_adc.h
 * @brief The RP2354B ADC of the rpbb board: one conversion at every PWM
 *        wrap through the slot table of rpbb_hwseq.h, results into a
 *        16-entry ring, both by DMA (direct memory access).
 *
 * clk_adc 48MHz: one conversion takes 2.0us, the wrap period is 2.493us.
 * The CS writer DMA is paced by the wrap of slice 3, which runs in phase
 * with slices 0, 1 and 5; the FIFO (first-in,
 * first-out buffer) reader DMA by the ADC's data request.  The FIFO
 * carries the error flag in bit 15.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_ADC_H
#define RPBB_ADC_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Set up the ADC inputs GPIO40 to GPIO47 (not GPIO42, the digital
 *        input TRIP_V2), the FIFO and both DMA
 *        channels; the first conversion starts at the first wrap after
 *        rpbb_pwm_start().
 */
void rpbb_adc_init(void);

/**
 * @brief Entry the FIFO DMA writes next.
 * @return 0 to 15
 */
unsigned rpbb_adc_write_index(void);

/**
 * @brief The result ring.
 * @return 16 entries
 */
const volatile uint16_t *rpbb_adc_ring(void);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_ADC_H */
