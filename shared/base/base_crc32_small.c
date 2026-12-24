/**
 * @file
 * @brief CRC-32 as ZIP takes it, computed bit by bit; see base_crc32.h.
 *
 * A file of its own: an image that does not call it, such as the IOmcu's
 * normal one, takes nothing of it from the library.
 *
 * SPDX-License-Identifier: MIT
 */

#include "base_crc32.h"

uint32_t base_crc32_small(uint32_t crc, const void *data, size_t n)
{
    const uint8_t *p = (const uint8_t *)data;

    crc = ~crc;
    for (size_t i = 0; i < n; ++i) {
        crc ^= p[i];
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc >> 1) ^ (0xEDB88320uL & (0u - (crc & 1u)));
        }
    }
    return ~crc;
}
