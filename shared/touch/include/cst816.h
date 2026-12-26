/**
 * @file cst816.h
 * @brief The CST816S and CST816T touch controllers' point: a read of
 *        CST816_READ_LEN bytes from CST816_REG_FINGERS at CST816_ADDR.
 *
 * | Byte | Register  | Bits read                          |
 * |------|-----------|------------------------------------|
 * | 0    | FingerNum | 0 lifted, 1 a finger               |
 * | 1    | XposH     | 3-0: X bits 11-8 (7-6 event)       |
 * | 2    | XposL     | X bits 7-0                         |
 * | 3    | YposH     | 3-0: Y bits 11-8                   |
 * | 4    | YposL     | Y bits 7-0                         |
 *
 * The part reports one finger.  After a lift the coordinate bytes keep the
 * last place, so FingerNum alone tells a touch.  Pure C; the I2C read is
 * the node core's (firmware/nodecore, nc_touch.c).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/** @brief The part's I2C address. */
#define CST816_ADDR 0x15u
/** @brief The first register a read covers: FingerNum. */
#define CST816_REG_FINGERS 0x02u
/** @brief The bytes one read takes. */
#define CST816_READ_LEN 5u

/**
 * @brief The point of a read.
 * @param d the CST816_READ_LEN bytes from CST816_REG_FINGERS
 * @param x receives the controller's x, 0 to 4095; unchanged without a
 *          finger
 * @param y receives the controller's y, as x
 * @return true with one finger; false with none, another count, or a NULL
 *         argument
 */
bool cst816_decode(const uint8_t *d, uint16_t *x, uint16_t *y);

/**
 * @brief Whether a read says that no finger is on the glass: FingerNum 0.
 *        A count over 1, which the part never sends, says nothing of the
 *        finger: the read was damaged.
 * @param d the CST816_READ_LEN bytes from CST816_REG_FINGERS
 * @return true for FingerNum 0; false for a NULL argument
 */
bool cst816_lifted(const uint8_t *d);
