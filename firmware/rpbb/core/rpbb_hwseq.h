/**
 * @file rpbb_hwseq.h
 * @brief Index arithmetic of the rpbb hardware layer's DMA (direct memory
 *        access) rings: the RP2354B ADC slot table, the ADC result ring
 *        and the PWM compare ring.
 *
 * ADC: at every PWM wrap (2.493us) a DMA channel writes the ADC CS
 * register from a 16-entry table (START_ONCE and the channel); one
 * conversion takes 96 clk_adc cycles, 2.0us at 48MHz.  A second DMA
 * channel moves each result from the ADC FIFO (first-in, first-out
 * buffer) into a 16-entry ring, so ring entry i always holds the
 * conversion table entry i started.  Both slices run in phase, so every
 * wrap is the center of both converters' pulses.
 *
 * | Entry   | 0   | 1   | 2     | 3   | 4   | 5   | 6     | 7    |
 * |---------|-----|-----|-------|-----|-----|-----|-------|------|
 * | 0 to 7  | IL1 | IL2 | VOUT1 | VIN | IL1 | IL2 | VOUT2 | NTC1 |
 * | 8 to 15 | IL1 | IL2 | VOUT1 | VIN | IL1 | IL2 | VOUT2 | NTC2 |
 * | AINSEL  | 3   | 4   | 1     | 0   | 3   | 4   | 5     | 6, 7 |
 *
 * ADC2 (GPIO42) carries the digital input TRIP_V2 and is in no entry.
 *
 * IL1 and IL2 every 4 wraps (100.3kHz, once per control tick), VOUT1,
 * VOUT2 and VIN every 8 (50.1kHz), NTC1 and NTC2 every 16 (25.1kHz).
 *
 * The control tick comes every 4 wraps (9.973us), one wrap after the
 * wrap that starts table entries 3, 7, 11 and 15: wrap 4k + 1, counting
 * the first wrap after the start as 1.  The conversion of wrap 4k ends
 * 2.0us after it, 0.49us before the tick, so the 4 entries the tick
 * takes are complete.  The first tick (wrap 1) finds no entry and takes
 * none.
 *
 * PWM compare: per slice a DMA channel paced by the slice's wrap writes
 * the CC (counter compare) register from an 8-word ring; the PWM block
 * latches CC at the next wrap.  The DMA starts at word 7, so after wrap
 * 4k + 1 it reads word 0 or 4 next, and the tick fills the other half.
 *
 * Plain C11, no SDK header.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_HWSEQ_H
#define RPBB_HWSEQ_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Entries of the ADC slot table and of the result ring. */
#define RPBB_ADC_RING 16u
/** @brief ADC conversions per control tick. */
#define RPBB_ADC_PER_TICK 4u
/** @brief Most entries waiting at a tick before the sequence counts as lost. */
#define RPBB_ADC_MAX_WAITING 8u
/** @brief Words of a PWM compare ring. */
#define RPBB_CC_RING 8u
/** @brief Words the tick writes per converter: one half of the ring. */
#define RPBB_CC_HALF 4u

/** @brief RP2354B ADC channels (AINSEL) of the board, rpbb_pins.h. */
typedef enum {
    RPBB_AIN_VIN = 0,   /**< VIN_SENSE, GPIO40 */
    RPBB_AIN_VOUT1 = 1, /**< VOUT1_SENSE (VOUT1_PRE), GPIO41 */
    /* ADC2 (GPIO42) is the digital input TRIP_V2, never converted */
    RPBB_AIN_ISNS1 = 3, /**< ISNS1, inductor current 1, GPIO43 */
    RPBB_AIN_ISNS2 = 4, /**< ISNS2, GPIO44 */
    RPBB_AIN_VOUT2 = 5, /**< VOUT2_SENSE (VOUT2_PRE), GPIO45 */
    RPBB_AIN_NTC1 = 6,  /**< NTC1, GPIO46 */
    RPBB_AIN_NTC2 = 7,  /**< NTC2, GPIO47 */
    RPBB_AIN_COUNT = 8, /**< AINSEL values 0 to 7, ADC2 unused */
} rpbb_ain_t;

/** @brief Bit 15 of a FIFO entry: the conversion had an error. */
#define RPBB_ADC_ERR_BIT 0x8000u

/** @brief The slot table: ADC channel of each ring entry. */
extern const uint8_t rpbb_adc_slots[RPBB_ADC_RING];

/** @brief Latest code per ADC channel. */
typedef struct {
    uint16_t code[RPBB_AIN_COUNT]; /**< 12-bit codes */
    uint8_t fresh;                 /**< channels written by the last take */
} rpbb_adc_codes_t;

/** @brief Reader of the result ring. */
typedef struct {
    uint8_t next;  /**< next entry to take */
    bool started;  /**< the first tick has passed */
    bool lost;     /**< sequence lost; stays until rpbb_adcseq_init() */
    uint32_t late; /**< ticks that found more than 4 entries waiting */
} rpbb_adcseq_t;

/**
 * @brief Start the reader at entry 0 (the DMA channels start there),
 *        before the first tick.
 * @param s reader
 */
void rpbb_adcseq_init(rpbb_adcseq_t *s);

/**
 * @brief Take the 4 entries after the last ones taken.
 *
 * The first call after rpbb_adcseq_init() is the first tick: it takes
 * nothing and returns true.  After it, @p write_idx is the entry the
 * FIFO DMA writes next.  Between 4 and 8
 * entries waiting is good (more than 4: the tick ran late, counted in
 * @c late); fewer than 4 (the ADC stopped) or more than 8 (the ring is
 * about to be overwritten), or an entry with the error bit, marks the
 * sequence lost.  A lost sequence takes nothing.
 *
 * @param s         reader
 * @param write_idx next entry the DMA writes, 0 to 15
 * @param ring      the result ring
 * @param out       codes; the 4 entries' channels are written and set in
 *                  @c fresh
 * @return false when the sequence is lost
 */
bool rpbb_adcseq_take(rpbb_adcseq_t *s, unsigned write_idx,
                      const volatile uint16_t *ring, rpbb_adc_codes_t *out);

/**
 * @brief First word of the compare ring half the tick fills.
 * @param read_idx next word the compare DMA reads, 0 to 7
 * @param late     set when @p read_idx is not on a half boundary (the
 *                 tick came at least one period late)
 * @return 0 or 4: the other half from the one @p read_idx is in
 */
unsigned rpbb_cc_fill_start(unsigned read_idx, bool *late);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_HWSEQ_H */
