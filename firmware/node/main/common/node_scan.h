/**
 * @file
 * @brief The node SETUP's I2C (Inter-Integrated Circuit) SCAN: every 7-bit
 *        address of 0x08 to 0x77 asked once, the INA228s and TMP1075s among
 *        them marked.
 *        Pure C over two bus calls, under the host suite (test_node_scan).
 *
 * Each address of 0x08 to 0x77 (112) gets one probe: its address byte and
 * a STOP, with no data byte, as ESP-IDF's i2c_master_probe() sends it.  An
 * address that acknowledges answers.  The only other transaction is the
 * INA228 check (ina228_identity_ok()) at the answering addresses
 * of 0x40 to 0x4F only: MANUFACTURER_ID (3Eh), then DEVICE_ID (3Fh) from a
 * part that answers 5449h.  Each is a write of 1 byte, the register
 * pointer, then a repeated START and a read of 2 bytes, as every read of
 * the power role and the INA228 search do.  An answering address of 0x40 to
 * 0x5F that holds no INA228 gets the TMP1075 check (tmp1075_id_ok()):
 * DIEID (0Fh) read the same way, 7500h a TMP1075.  The pointer write
 * selects the register to read and writes no register; no other byte is
 * written.
 * 0x00 to 0x07 and 0x78 to 0x7F are I2C's reserved addresses and are not
 * asked.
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

/** @brief The addresses asked. @{ */
#define NSCAN_FIRST 0x08u  /**< the first */
#define NSCAN_LAST  0x77u  /**< the last */
/** @} */

/** @brief The bus calls the scan makes. */
typedef struct {
    /** @brief The address byte and a STOP, no data.  @param ctx ctx.
     *  @param addr The address.  @return true when it acknowledged. */
    bool (*probe)(void *ctx, uint8_t addr);
    /** @brief A write of @p wn bytes, then a repeated START and a read of
     *  @p rn bytes: every data byte the scan puts on the bus passes here.
     *  @param ctx ctx.  @param addr The address.  @param wr The bytes
     *  written.  @param wn Their count.  @param rd Receives the bytes read.
     *  @param rn Their count.  @return true when both acknowledged. */
    bool (*xfer)(void *ctx, uint8_t addr, const uint8_t *wr, size_t wn,
                 uint8_t *rd, size_t rn);
    void *ctx;  /**< passed unchanged */
} nscan_io_t;

/** @brief A scan's result: a bit per address, bit (a & 7) of byte a / 8. */
typedef struct {
    uint8_t answered[16];  /**< the addresses that acknowledged */
    uint8_t ina228[16];    /**< those that hold an INA228 */
    uint8_t tmp1075[16];   /**< those that hold a TMP1075 */
    uint8_t n;             /**< the addresses that acknowledged */
    uint8_t n_ina228;      /**< the INA228s among them */
    uint8_t n_tmp1075;     /**< the TMP1075s among them */
    bool    done;          /**< a scan ran */
} nscan_t;

/** @brief A part a board carries on its I2C bus: the round node's
 *         expander, RTC and IMU, named on I2C SCAN so that they are not
 *         taken for sensors. */
typedef struct {
    uint8_t     addr;  /**< its 7-bit address */
    const char *name;  /**< its part number, "TCA9554" */
} nscan_part_t;

/**
 * @brief The board's part at an address.
 * @param t    the board's table; NULL is none
 * @param n    its entries
 * @param addr the address
 * @return the part's name; NULL when the table names none there
 */
const char *nscan_part(const nscan_part_t *t, size_t n, uint8_t addr);

/**
 * @brief Run the scan: 0x08 to 0x77 probed, the INA228 check at the
 *        answering addresses of 0x40 to 0x4F, the TMP1075 check at those
 *        of 0x40 to 0x5F without an INA228.
 * @param io  The bus.
 * @param out Receives the result; cleared first.
 */
void nscan_run(const nscan_io_t *io, nscan_t *out);

/**
 * @brief Whether an address answered.
 * @param r The result.  @param addr The address.
 * @return true when it did.
 */
bool nscan_answered(const nscan_t *r, uint8_t addr);

/**
 * @brief Whether an address holds an INA228.
 * @param r The result.  @param addr The address.
 * @return true when an address holds an INA228.
 */
bool nscan_is_ina228(const nscan_t *r, uint8_t addr);

/**
 * @brief Whether an address holds a TMP1075.
 * @param r The result.  @param addr The address.
 * @return true when an address holds a TMP1075.
 */
bool nscan_is_tmp1075(const nscan_t *r, uint8_t addr);

/**
 * @brief The @p i-th answering address, lowest first.
 * @param r The result.
 * @param i The index; past the count gives 0.
 * @param only_ina228 Count the INA228s only.
 * @return The address, 0 past the last.
 */
uint8_t nscan_at(const nscan_t *r, unsigned i, bool only_ina228);

#ifdef __cplusplus
}
#endif
