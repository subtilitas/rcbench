/**
 * @file
 * @brief The ADXL345 3-axis digital accelerometer (Analog Devices) over
 *        4-wire SPI (serial peripheral interface): its registers, the
 *        set-up the balance node writes, the command byte, the FIFO's
 *        samples, the self-test's limits.
 *
 * Source: the ADXL345 data sheet, Rev. G (5/2022).  The register map
 * (DEVID 0x00 = 0xE5, BW_RATE 0x2C, POWER_CTL 0x2D, INT_ENABLE 0x2E,
 * INT_MAP 0x2F, INT_SOURCE 0x30, DATA_FORMAT 0x31, DATAX0 0x32 to DATAZ1
 * 0x37, FIFO_CTL 0x38, FIFO_STATUS 0x39); "Serial Communications" (SPI
 * mode 3, 5MHz at most, bit 7 read, bit 6 multiple bytes); Table 7 (rate
 * code 1111: 3,200Hz, bandwidth 1,600Hz); "FIFO" (stream mode, the
 * watermark, 5µs between the end of one data read and the next FIFO read);
 * Table 1, Table 14 and Table 15 (the self-test).
 *
 * The set-up: 3,200Hz, normal power, full resolution at ±16g (3.9mg a
 * count, 13 bits), right-justified, 4-wire SPI, INT1 active high; the FIFO
 * in stream mode with its watermark at ADXL345_WATERMARK samples on INT1;
 * measurement on, written last.
 *
 * Pure C, no SDK.  Host-tested in test_adxl345.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @name Registers (Rev. G register map) */
/** @{ */
#define ADXL345_DEVID       0x00u /**< device ID, reads ADXL345_ID */
#define ADXL345_BW_RATE     0x2Cu /**< data rate and power mode */
#define ADXL345_POWER_CTL   0x2Du /**< power control: bit 3 measure */
#define ADXL345_INT_ENABLE  0x2Eu /**< interrupt enables */
#define ADXL345_INT_MAP     0x2Fu /**< interrupt map: 0 is INT1 */
#define ADXL345_INT_SOURCE  0x30u /**< interrupt sources */
#define ADXL345_DATA_FORMAT 0x31u /**< data format */
#define ADXL345_DATAX0      0x32u /**< X, low byte; DATAX1 at 0x33 */
#define ADXL345_FIFO_CTL    0x38u /**< FIFO control */
#define ADXL345_FIFO_STATUS 0x39u /**< FIFO status: bits 5..0 entries */
/** @} */

/** @brief DEVID's fixed value. */
#define ADXL345_ID 0xE5u

/** @name Bits */
/** @{ */
#define ADXL345_SPI_READ      0x80u /**< command bit 7: read */
#define ADXL345_SPI_MULTI     0x40u /**< command bit 6: multiple bytes */
#define ADXL345_RATE_3200     0x0Fu /**< BW_RATE rate code 1111: 3,200Hz */
#define ADXL345_MEASURE       0x08u /**< POWER_CTL bit 3 */
#define ADXL345_INT_WATERMARK 0x02u /**< INT_ENABLE / INT_SOURCE bit 1 */
#define ADXL345_INT_OVERRUN   0x01u /**< INT_ENABLE / INT_SOURCE bit 0 */
#define ADXL345_SELF_TEST     0x80u /**< DATA_FORMAT bit 7 */
#define ADXL345_FULL_RES      0x08u /**< DATA_FORMAT bit 3 */
#define ADXL345_RANGE_16G     0x03u /**< DATA_FORMAT bits 1..0 */
#define ADXL345_FIFO_STREAM   0x80u /**< FIFO_CTL bits 7..6 = 10 */
#define ADXL345_ENTRIES_MASK  0x3Fu /**< FIFO_STATUS bits 5..0 */
/** @} */

/** @brief The output data rate set, Hz. */
#define ADXL345_ODR_HZ 3200u
/** @brief The FIFO's watermark, samples: 5ms at 3,200Hz, and 16 more
 *         samples (5ms) before a full FIFO overwrites. */
#define ADXL345_WATERMARK 16u
/** @brief The FIFO's depth. */
#define ADXL345_FIFO_DEPTH 32u
/** @brief µg a count at full resolution: 3.9mg (Table 1). */
#define ADXL345_UG_PER_COUNT 3900u
/** @brief The highest count at ±16g full resolution: 13 bits. */
#define ADXL345_COUNT_MAX 4095
/** @brief The lowest. */
#define ADXL345_COUNT_MIN (-4096)

/** @brief One register write of the set-up. */
typedef struct {
    uint8_t reg;  /**< the register */
    uint8_t val;  /**< its value */
} adxl345_write_t;

/** @brief The set-up's writes, in order. */
#define ADXL345_SETUP_N 7u

/**
 * @brief The set-up, in the order to write it: measurement off, the format,
 *        the rate, the FIFO, the interrupt's pin and enable, measurement on.
 *
 * @return ADXL345_SETUP_N writes.
 */
const adxl345_write_t *adxl345_setup(void);

/**
 * @brief The SPI command byte.
 *
 * @param reg    The first register, 0x00 to 0x3F.
 * @param read   true for a read.
 * @param multi  true for more than one byte.
 * @return       The byte.
 */
uint8_t adxl345_cmd(uint8_t reg, bool read, bool multi);

/**
 * @brief An axis from its two data bytes, right-justified, low byte first.
 *
 * @param b  DATAx0 and DATAx1.
 * @return   Counts, ADXL345_COUNT_MIN to ADXL345_COUNT_MAX.
 */
int16_t adxl345_axis(const uint8_t b[2]);

/**
 * @brief FIFO_STATUS's entries.
 *
 * @param status  FIFO_STATUS.
 * @return        Entries, 0 to 32 (33 can be read: one waits in the data
 *                registers).
 */
uint8_t adxl345_entries(uint8_t status);

/**
 * @brief Whether a self-test change lies within the data sheet's limits
 *        for any supply from 2.0V to 3.6V: Table 15's limits at 2.5V scaled
 *        by Table 14's lowest factor (2.0V: 0.64 for X and Y, 0.8 for Z)
 *        and highest (3.6V: 2.11, 1.69).  A breakout's regulator puts the
 *        part on a supply the node does not measure.
 *
 * @param dx  X with self-test on minus off, counts at full resolution.
 * @param dy  Y.
 * @param dz  Z.
 * @return    true when all three lie inside.
 */
bool adxl345_selftest_ok(int32_t dx, int32_t dy, int32_t dz);

/** @brief FIFO_STATUS reads a drain takes at most. */
#define ADXL345_DRAIN_ROUNDS 4u
/** @brief Samples a drain takes at most: 33 a round. */
#define ADXL345_DRAIN_MAX (ADXL345_DRAIN_ROUNDS * (ADXL345_FIFO_DEPTH + 1u))

/** @brief The bus, as a drain uses it. */
typedef struct {
    /** @brief Reads one register. @param ctx The context. @param reg The
     *  register. @return Its value. */
    uint8_t (*rd)(void *ctx, uint8_t reg);
    /** @brief Pops one sample's X (a 3-byte read of DATAX0, CS high after,
     *  5µs before the next FIFO read). @param ctx The context.
     *  @return X, counts. */
    int16_t (*pop_x)(void *ctx);
    void *ctx;  /**< passed to both */
} adxl345_io_t;

/** @brief What a drain took. */
typedef struct {
    uint32_t n;       /**< samples taken, in order, without a gap */
    bool overrun;     /**< the FIFO overwrote samples after the last one taken */
} adxl345_drain_t;

/**
 * @brief Empties the FIFO in batches.  Before each batch INT_SOURCE is
 *        read: an overrun there means samples were lost after the ones
 *        taken so far; the FIFO is then emptied without keeping its
 *        samples (reading it clears the overrun) and the drain stops.
 *        Without one, FIFO_STATUS's entries are popped; a batch that
 *        filled a watermark is followed by another, up to
 *        ADXL345_DRAIN_ROUNDS.
 *
 * @param io  The bus.
 * @param x   Receives the samples, ADXL345_DRAIN_MAX of room.
 * @return    What it took.
 */
adxl345_drain_t adxl345_drain(const adxl345_io_t *io, int16_t *x);

/**
 * @brief The watermark stamps shared between the INT1 interrupt and the
 *        task that pops the FIFO.  The caller makes each call one critical
 *        section (the ISR's variant in the ISR).
 *
 * At INT1's rising edge the FIFO holds ADXL345_WATERMARK samples, so the
 * stamp belongs to sample count popped + ADXL345_WATERMARK, where popped
 * counts the samples the task took out before.  A stamp taken between
 * adxl345_marks_pop_begin() and adxl345_marks_pop_end() is no mark: the
 * count moves under it.  The latter publishes the new count and ends the
 * pop in one step, before the samples go on to slower work, so a stamp
 * during that work counts them.
 */
typedef struct {
    uint32_t popped;   /**< samples taken out since the start */
    bool popping;      /**< the task is between pop_begin and pop_end */
    bool ok;           /**< a mark waits */
    uint32_t n;        /**< its sample count */
    uint64_t t;        /**< its stamp */
} adxl345_marks_t;

/**
 * @brief Starts with nothing popped and no mark.
 * @param m The state.
 */
void adxl345_marks_init(adxl345_marks_t *m);

/**
 * @brief The watermark's stamp (ISR).
 * @param m The state.
 * @param t The stamp, host µs.
 */
void adxl345_marks_isr(adxl345_marks_t *m, uint64_t t);

/**
 * @brief The task starts popping.
 * @param m The state.
 */
void adxl345_marks_pop_begin(adxl345_marks_t *m);

/**
 * @brief The task popped @p n samples: the count published, the pop ended.
 * @param m The state.
 * @param n Samples popped.
 */
void adxl345_marks_pop_end(adxl345_marks_t *m, uint32_t n);

/**
 * @brief Takes the waiting mark.
 * @param m The state.
 * @param n Receives its sample count; may be NULL.
 * @param t Receives its stamp; may be NULL.
 * @return true when one waited.
 */
bool adxl345_marks_take(adxl345_marks_t *m, uint32_t *n, uint64_t *t);

/**
 * @brief Drops the waiting mark (samples were lost after it).
 * @param m The state.
 */
void adxl345_marks_drop(adxl345_marks_t *m);

/**
 * @brief Samples popped since the start.
 * @param m The state.
 * @return The count.
 */
uint32_t adxl345_marks_popped(const adxl345_marks_t *m);

#ifdef __cplusplus
}
#endif
