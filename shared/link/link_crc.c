/**
 * @file
 * @brief CRC-16, polynomial 0x1021, FNV-1a and CRC-32, computed bit by bit;
 *        see link_crc.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "link_crc.h"

/*
 * Bitwise rather than table-driven: 8 iterations per byte, a few
 * microseconds for a 64-byte frame on either processor, against a 512-byte
 * table that would have to be identical in two firmwares and the test
 * binary.
 */
uint16_t link_crc(uint16_t crc, const void *data, size_t len)
{
    const uint8_t *p = (const uint8_t *)data;

    for (size_t i = 0; i < len; ++i) {
        crc ^= (uint16_t)((uint16_t)p[i] << 8);
        for (int bit = 0; bit < 8; ++bit) {
            const uint16_t poly = (crc & 0x8000u) != 0u ? 0x1021u : 0u;

            crc = (uint16_t)((uint16_t)(crc << 1) ^ poly);
        }
    }
    return crc;
}

uint32_t link_fnv1a32(uint32_t hash, const void *data, size_t len)
{
    const uint8_t *p = (const uint8_t *)data;

    for (size_t i = 0; i < len; ++i) {
        hash ^= p[i];
        hash *= 16777619uL;
    }
    return hash;
}

uint32_t link_crc32(uint32_t crc, const void *data, size_t len)
{
    const uint8_t *p = (const uint8_t *)data;

    crc = ~crc;
    for (size_t i = 0; i < len; ++i) {
        crc ^= p[i];
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc >> 1) ^ (0xEDB88320uL & (0u - (crc & 1u)));
        }
    }
    return ~crc;
}
