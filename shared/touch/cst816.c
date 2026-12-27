/**
 * @file cst816.c
 * @brief The CST816S and CST816T touch controllers' point (cst816.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "cst816.h"

#include <stddef.h>

bool cst816_decode(const uint8_t *d, uint16_t *x, uint16_t *y)
{
    if (d == NULL || x == NULL || y == NULL || d[0] != 1u) {
        return false;
    }
    *x = (uint16_t)(((unsigned)(d[1] & 0x0Fu) << 8) | d[2]);
    *y = (uint16_t)(((unsigned)(d[3] & 0x0Fu) << 8) | d[4]);
    return true;
}

bool cst816_lifted(const uint8_t *d)
{
    return d != NULL && d[0] == 0u;
}
