/**
 * @file
 * @brief CRC-32 (cyclic redundancy check) as ZIP and IEEE 802.3 take it:
 *        polynomial 0x04C11DB7 reflected (0xEDB88320), seed and final XOR
 *        0xFFFFFFFF.  One sum, two speeds.
 *
 * - base_crc32_fast() reads a table of 1KiB: the Wi-Fi page's ZIP archives and
 *   file tags, the files of a plane, a settings backup, the PNG screenshots,
 *   and FILES' editor, which compares the file on the card with the one it
 *   opened before SAVE writes over it (fm_ops.h fm_job_match()).
 * - base_crc32_small() has no table: the panel's check of a fetched logic
 *   analyser capture (la_xfer.c) against LINK_LC_CRC_LO/HI.  The IOmcu
 *   computes that sum with la_crc32() (protocols/la).
 *
 * The table is constant, so tasks that sum at the same time share nothing
 * they write.  Pure C: no card access, no heap.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The published check value: either function, 0, "123456789", 9. */
#define BASE_CRC32_CHECK 0xCBF43926uL

/**
 * @brief The CRC-32 of @p n more bytes after @p crc, by a table.
 * @param crc   the sum so far, 0 at the start
 * @param data  the bytes; may be NULL only with @p n 0
 * @param n     how many
 * @return the sum with them
 */
uint32_t base_crc32_fast(uint32_t crc, const void *data, size_t n);

/**
 * @brief The same sum bit by bit, without the table.
 * @param crc   the sum so far, 0 at the start
 * @param data  the bytes; may be NULL only with @p n 0
 * @param n     how many
 * @return the sum with them
 */
uint32_t base_crc32_small(uint32_t crc, const void *data, size_t n);

#ifdef __cplusplus
}
#endif
