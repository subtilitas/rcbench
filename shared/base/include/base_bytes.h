/**
 * @file
 * @brief Numbers out of bytes and into them, low byte first (le) or high
 *        byte first (be), at any alignment and on either byte order.
 *
 * A write returns the byte after the number, so one follows the other.
 *
 * A module under protocols/ does not include this header, because a protocol
 * module stands alone (CONTRIBUTING.md, "Where code goes"); it keeps its own
 * copy.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Read 16 bits, low byte first.
 * @param p 2 bytes
 * @return the number
 */
static inline uint16_t base_le16(const uint8_t *p)
{
    return (uint16_t)((unsigned)p[0] | ((unsigned)p[1] << 8));
}

/**
 * @brief Read 32 bits, low byte first.
 * @param p 4 bytes
 * @return the number
 */
static inline uint32_t base_le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16)
           | ((uint32_t)p[3] << 24);
}

/**
 * @brief Read 16 bits, high byte first.
 * @param p 2 bytes
 * @return the number
 */
static inline uint16_t base_be16(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | (unsigned)p[1]);
}

/**
 * @brief Write the low 16 bits of @p v, low byte first.
 * @param p takes 2 bytes
 * @param v the number
 * @return the byte after it
 */
static inline uint8_t *base_put_le16(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    return p + 2;
}

/**
 * @brief Write 32 bits, low byte first.
 * @param p takes 4 bytes
 * @param v the number
 * @return the byte after it
 */
static inline uint8_t *base_put_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
    return p + 4;
}

/**
 * @brief Write 64 bits, low byte first.
 * @param p takes 8 bytes
 * @param v the number
 * @return the byte after it
 */
static inline uint8_t *base_put_le64(uint8_t *p, uint64_t v)
{
    p = base_put_le32(p, (uint32_t)v);
    return base_put_le32(p, (uint32_t)(v >> 32));
}

/**
 * @brief Write the low 16 bits of @p v, high byte first.
 * @param p takes 2 bytes
 * @param v the number
 * @return the byte after it
 */
static inline uint8_t *base_put_be16(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
    return p + 2;
}

/**
 * @brief Write 32 bits, high byte first.
 * @param p takes 4 bytes
 * @param v the number
 * @return the byte after it
 */
static inline uint8_t *base_put_be32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
    return p + 4;
}

#ifdef __cplusplus
}
#endif
