/**
 * @file ft5x06.h
 * @brief The FT5x06 touch register map's first point, as the FT6336G of
 *        the ES3C28P and the FT3267 of the M5Stack Dial answer it: a read
 *        of FT5X06_READ_LEN bytes from FT5X06_REG_STATUS.
 *
 * | Byte | Register   | Bits read                         |
 * |------|------------|-----------------------------------|
 * | 0    | TD_STATUS  | 3-0: touch points, 0 to 2         |
 * | 1    | P1_XH      | 3-0: X bits 11-8 (7-6 event flag) |
 * | 2    | P1_XL      | X bits 7-0                        |
 * | 3    | P1_YH      | 3-0: Y bits 11-8 (7-4 touch ID)   |
 * | 4    | P1_YL      | Y bits 7-0                        |
 *
 * Pure C; the I2C read is the node core's (firmware/nodecore, nc_touch.c).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/** @brief The first register a read covers: TD_STATUS. */
#define FT5X06_REG_STATUS 0x02u
/** @brief The bytes one read takes. */
#define FT5X06_READ_LEN 5u
/** @brief The address of the FT6336G and the FT3267. */
#define FT5X06_ADDR 0x38u

/**
 * @brief The first point of a read.
 * @param d the FT5X06_READ_LEN bytes from FT5X06_REG_STATUS
 * @param x receives the controller's x, 0 to 4095; unchanged without a
 *          point
 * @param y receives the controller's y, as x
 * @return true with 1 or 2 points; false with 0, a count the part does not
 *         give, or a NULL argument
 */
bool ft5x06_decode(const uint8_t *d, uint16_t *x, uint16_t *y);
