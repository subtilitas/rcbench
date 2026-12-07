/**
 * @file axs5106.h
 * @brief The AXS5106L touch controller's first point: a read of
 *        AXS5106_READ_LEN bytes from AXS5106_REG_FIRST at AXS5106_ADDR,
 *        and the point's place on the display's frame.
 *
 * | Byte | Register | Bits read                              |
 * |------|----------|----------------------------------------|
 * | 0    | 0x01     | gesture, not read                      |
 * | 1    | 0x02     | 3-0: the points on the glass, 0 none   |
 * | 2    | 0x03     | 3-0: the first point's X bits 11-8     |
 * | 3    | 0x04     | X bits 7-0                             |
 * | 4    | 0x05     | 3-0: Y bits 11-8                       |
 * | 5    | 0x06     | Y bits 7-0                             |
 *
 * The layout is the one the vendor's driver reads (Waveshare's
 * esp_lcd_touch_axs5106.c, ESP32-C6-Touch-LCD-1.47 factory example): the
 * register address written, a stop, then the bytes read.  The part reports
 * up to 2 points; the first is taken.  Pure C; the I2C read is the node
 * core's (firmware/nodecore, nc_touch.c).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/** @brief The part's I2C address. */
#define AXS5106_ADDR 0x63u
/** @brief The first register a read covers. */
#define AXS5106_REG_FIRST 0x01u
/** @brief The bytes one read takes. */
#define AXS5106_READ_LEN 6u

/**
 * @brief The first point of a read.
 * @param d the AXS5106_READ_LEN bytes from AXS5106_REG_FIRST
 * @param x receives the controller's x, 0 to 4095; unchanged without a
 *          point
 * @param y receives the controller's y, as x
 * @return true with one point or more; false with none or a NULL argument
 */
bool axs5106_decode(const uint8_t *d, uint16_t *x, uint16_t *y);

/**
 * @brief A controller point on the frame: x mirrored where the board
 *        mounts the glass so, both clipped to the frame.
 * @param x      the controller's x
 * @param y      the controller's y
 * @param w      the frame's width, pixels, 1 or more
 * @param h      the frame's height, pixels, 1 or more
 * @param mirror the controller's x runs right to left on the frame
 * @param sx     receives the column, 0 to w - 1
 * @param sy     receives the row, 0 to h - 1
 */
void axs5106_map(uint16_t x, uint16_t y, int w, int h, bool mirror, int *sx,
                 int *sy);
