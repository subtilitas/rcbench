/**
 * @file ft5x06.c
 * @brief The FT5x06 touch register map's first point (ft5x06.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "ft5x06.h"

#include <stddef.h>

bool ft5x06_decode(const uint8_t *d, uint16_t *x, uint16_t *y)
{
    if (d == NULL || x == NULL || y == NULL) {
        return false;
    }
    const unsigned n = d[0] & 0x0Fu;
    if (n == 0u || n > 2u) {
        return false;   /* no point, or a count the part does not give */
    }
    *x = (uint16_t)(((unsigned)(d[1] & 0x0Fu) << 8) | d[2]);
    *y = (uint16_t)(((unsigned)(d[3] & 0x0Fu) << 8) | d[4]);
    return true;
}
