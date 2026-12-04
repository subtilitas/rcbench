/**
 * @file rpbb_core1.h
 * @brief Core 1 of the rpbb firmware: the control tick and the trip
 *        interrupt.
 *
 * Core 1 owns two interrupts and nothing else:
 *
 * - Trip interrupt (IO_IRQ_BANK0, priority 0, the highest): a rising edge
 *   on TRIP_I1, TRIP_V1, TRIP_I2 or TRIP_V2 sets all four OE lines high
 *   when that converter's trips count (levels written, converter
 *   enabled) and marks the edge for the next tick.
 * - Control tick (PWM_IRQ_WRAP_0 of slice 2, priority 40h), every
 *   9.973us, one wrap after every 4th PWM wrap.  In order: take 4 ADC
 *   entries and scale them; read the trip and clamp lines; step the
 *   ADS131M08 read; run the fault policy (rpbb_fault.h), raise the
 *   marked trips and, on a new latch, stop both modulators and set all
 *   four OE lines high; step each converter's disconnect sequence
 *   (rpbb_outsw.h; CLAMPk high disconnects that output and holds its
 *   legs off until VOUT_PRE is below its trip level), write its OE lines
 *   first and its DCON line second;
 *   fill the compare ring half of each converter; count the heartbeat.
 *
 * No converter runs in this image: run is never asked, so OE stays high.
 * The console can ask an output to connect (DCON high with the legs off)
 * and can put a fixed compare word on both slices while the legs stay off
 * (bring-up steps 1 and 4).
 *
 * Core 0 reads core 1's state through a sequence-locked copy that core 1
 * refreshes every 64 ticks (0.64ms).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_CORE1_H
#define RPBB_CORE1_H

#include <stdbool.h>
#include <stdint.h>

#include "rpbb_fault.h"
#include "rpbb_scale.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Measurements of one tick. */
typedef struct {
    rpbb_fast_t fast;         /**< RP2354B ADC */
    rpbb_prec_t prec;         /**< ADS131M08, last frame with a good CRC */
    bool prec_valid;          /**< prec holds a frame */
    uint32_t prec_frames;     /**< frames with a good CRC */
    uint32_t prec_crc_errors; /**< frames with a bad CRC */
    bool trip_i[2];           /**< TRIP_Ik high */
    bool trip_v[2];           /**< TRIP_Vk high */
    bool clamp[2];            /**< CLAMPk high: clamp current above 0.48A */
    bool adc_ok;              /**< ADC sequence running */
} rpbb_sample_t;

/** @brief Core 1's state as core 0 sees it. */
typedef struct {
    rpbb_sample_t s;          /**< measurements */
    bool latched;             /**< fault latch */
    rpbb_fault_cause_t cause; /**< first cause */
    uint8_t cause_conv;       /**< its converter, or 0xFF */
    bool dcon[2];             /**< DCON levels */
    bool legs_on[2];          /**< OE lines low */
    bool clamped[2];          /**< output held off by a clamp event */
    uint32_t ticks;           /**< control ticks */
    uint32_t adc_late;        /**< ticks with more than 4 ADC entries */
    uint32_t cc_late;         /**< ticks off a compare ring half boundary */
    uint32_t trip_edges;      /**< trip edges seen by the interrupt */
} rpbb_core1_view_t;

/**
 * @brief Set up the PWM slices, the ADC sequence and the fault state,
 *        launch core 1 and wait for its first tick.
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
 * @brief Ask output @p conv to connect or disconnect.
 * @param conv    0 or 1
 * @param connect true for DCON high
 */
void rpbb_core1_set_connect(unsigned conv, bool connect);

/**
 * @brief Whether converter @p conv's trip levels are written: its trip
 *        lines count only then (the MCP4728 starts at code 0, which holds
 *        every trip line high).
 * @param conv  0 or 1
 * @param armed true once both levels of @p conv are written
 */
void rpbb_core1_set_levels_armed(unsigned conv, bool armed);

/**
 * @brief Over-voltage trip level of output @p conv, the VOUT_PRE the
 *        VLIM level stands for: after a clamp event the output stays
 *        disconnected until VOUT_PRE is below it (0 until set).
 * @param conv 0 or 1
 * @param mv   trip level, mV
 */
void rpbb_core1_set_vtrip(unsigned conv, int32_t mv);

/**
 * @brief A fixed compare word for both slices while their legs are off.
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
