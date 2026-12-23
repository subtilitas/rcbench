/**
 * @file nc_touch.h
 * @brief The node core's touch controller on an I2C bus the caller owns:
 *        the board's controller (NC_BOARD_TOUCH) added at its address,
 *        and one read of its first point through the pure decoders of
 *        shared/touch (ft5x06.h, cst816.h).
 *
 * The caller resets the part (a GPIO on the ES3C28P, the display's reset
 * on the M5 Dial) before nc_touch_add() and maps the controller's
 * coordinates to its screen.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "driver/i2c_master.h"
#include "nc_board.h"
#include "touch_hold.h"

/** @brief What nc_touch_add() found. */
typedef enum {
    NC_TOUCH_OK = 0,   /**< added, and it answered */
    NC_TOUCH_SILENT,   /**< added; no answer at its address yet */
    NC_TOUCH_FAILED,   /**< not added: no bus, or the bus refused it */
} nc_touch_add_t;

/**
 * @brief Add the board's touch controller to a bus and probe it.
 * @param bus        the bus; NULL fails
 * @param hz         the controller's clock, Hz
 * @param timeout_ms one transaction's timeout, ms
 * @return NC_TOUCH_OK, NC_TOUCH_SILENT or NC_TOUCH_FAILED
 */
nc_touch_add_t nc_touch_add(i2c_master_bus_handle_t bus, uint32_t hz,
                            int timeout_ms);

/**
 * @brief One read of the first point, a failed read told from no finger.
 * @param x receives the controller's x with TOUCH_RD_FINGER
 * @param y receives the controller's y with TOUCH_RD_FINGER
 * @return TOUCH_RD_FINGER, TOUCH_RD_NONE, or TOUCH_RD_FAILED without the
 *         controller or when the read failed
 */
touch_rd_t nc_touch_poll(uint16_t *x, uint16_t *y);

/**
 * @brief One read of the first point.
 * @param x receives the controller's x
 * @param y receives the controller's y
 * @return true when a finger is on the glass; false without one, without
 *         the controller, or when the read failed
 */
bool nc_touch_read(uint16_t *x, uint16_t *y);

/**
 * @brief The controller's I2C address, from its decoder's header.
 * @return the 7-bit address: 0x38 for the FT5x06 map, 0x15 for the CST816
 */
uint8_t nc_touch_addr(void);
