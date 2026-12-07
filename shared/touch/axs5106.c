/**
 * @file axs5106.c
 * @brief The AXS5106L touch controller's first point (axs5106.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "axs5106.h"

#include <stddef.h>

bool axs5106_decode(const uint8_t *d, uint16_t *x, uint16_t *y)
{
    if (d == NULL || x == NULL || y == NULL || (d[1] & 0x0Fu) == 0u) {
        return false;
    }
    *x = (uint16_t)(((unsigned)(d[2] & 0x0Fu) << 8) | d[3]);
    *y = (uint16_t)(((unsigned)(d[4] & 0x0Fu) << 8) | d[5]);
    return true;
}

void axs5106_map(uint16_t x, uint16_t y, int w, int h, bool mirror, int *sx,
                 int *sy)
{
    const int cx = (int)x < w ? (int)x : w - 1;
    *sx = mirror ? w - 1 - cx : cx;
    *sy = (int)y < h ? (int)y : h - 1;
}
