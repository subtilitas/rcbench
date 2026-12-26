/**
 * @file nc_touch.h
 * @brief The node core's touch controller on an I2C bus the caller owns:
 *        the board's controller (NC_BOARD_TOUCH) added at its address,
 *        and one read of its first point through the pure decoders of
 *        shared/touch (ft5x06.h, cst816.h).
 *
 * The display nodes start it in up to three calls: nc_touch_reset(), the
 * bus (nc_touch_bus(), or the one the sensors share) and nc_touch_start();
 * nc_touch_point() then reads in the frame's pixels.  What differs between
 * the boards stands in nc_board_*.h:
 *
 * | | ES3C28P | Waveshare 1.85 | Waveshare 1.69 | K518 |
 * | --- | --- | --- | --- | --- |
 * | NC_TP_RST_LOW_MS, _WAIT_MS | 10ms, 300ms | none: the reset is on the I/O expander | 10ms, 50ms | 10ms, 50ms |
 * | NC_TP_PULLUP, for nc_touch_bus() | 0 | 1 | none: node_ws169.c opens the shared bus | none: dial_k518_io.c opens it |
 * | NC_TP_NO_SLEEP | none: no such register | 1 | 1 | 1 |
 * | NC_TP_LONG_TOUCH | none | none | none | 1 |
 * | NC_TP_W, NC_TP_H | 240, 320 | 360, 360 | 240, 280 | none: 360 x 360, as the frame |
 * | NC_TP_ROTATION | 270 degrees, 90 with NC_LCD_TURN | 0 | 270 degrees | none |
 *
 * The M5Stack Dial uses nc_touch_add() and nc_touch_read(): its
 * controller's reset is the display's, a controller that does not answer
 * is no touch there, and one read may take 10ms.  The K518 uses
 * nc_touch_reset(), nc_touch_start(), nc_touch_poll(), nc_touch_again() and
 * nc_touch_sleep().
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "driver/i2c_master.h"
#include "nc_board.h"
#include "touch_hold.h"

/** @brief The display nodes' touch: the controller's bus clock and one
 *         transaction's timeout. @{ */
#define NC_TOUCH_HZ         400000u
#define NC_TOUCH_TIMEOUT_MS 5        /**< ms */
/** @} */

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

#ifdef NC_TP_RST_LOW_MS
/** @brief The controller's reset on NC_PIN_TP_RST: low NC_TP_RST_LOW_MS,
 *         then NC_TP_RST_WAIT_MS until it may be read.  Blocks for both. */
void nc_touch_reset(void);
#endif

#ifdef NC_TP_PULLUP
/**
 * @brief Open the I2C bus the controller is on, on NC_PIN_TP_SDA and
 *        NC_PIN_TP_SCL, where no other task has it open.
 * @param tag the caller's log tag
 * @return the bus; NULL when it did not start, which is logged
 */
i2c_master_bus_handle_t nc_touch_bus(const char *tag);
#endif

/**
 * @brief Add the controller at NC_TOUCH_HZ; on a board with NC_TP_NO_SLEEP
 *        its auto sleep is switched off first, so a poll finds it awake.
 * @param bus the bus; NULL fails without a word, as who opened it has said
 *            why
 * @param tag the caller's log tag
 * @return true when it was added, also while it does not answer yet, which
 *         is logged
 */
bool nc_touch_start(i2c_master_bus_handle_t bus, const char *tag);

/**
 * @brief One read of the first point, a failed read told from no finger.
 * @param x receives the controller's x with TOUCH_RD_FINGER
 * @param y receives the controller's y with TOUCH_RD_FINGER
 * @return TOUCH_RD_FINGER, TOUCH_RD_NONE, or TOUCH_RD_FAILED without the
 *         controller, when the read failed, or when a CST816 names a finger
 *         count it never sends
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

#ifdef NC_TP_ROTATION
/**
 * @brief One read of the first point, turned with the picture
 *        (NC_TP_ROTATION) into the frame of NC_LCD_W x NC_LCD_H pixels; a
 *        point outside it is put on its edge.
 * @param x receives the column with TOUCH_RD_FINGER
 * @param y receives the row with TOUCH_RD_FINGER
 * @return as nc_touch_poll()
 */
touch_rd_t nc_touch_point(int *x, int *y);
#endif

#if defined(NC_TP_RST_LOW_MS) && defined(NC_TP_NO_SLEEP)
/**
 * @brief A CST816 that stopped answering: its reset pulse and wait, which
 *        take NC_TP_RST_LOW_MS and NC_TP_RST_WAIT_MS, then its settings.
 *        A controller not added yet is started.
 * @param bus the bus, for that start
 * @param tag the caller's log tag
 * @return true when it took its settings, or was added
 */
bool nc_touch_again(i2c_master_bus_handle_t bus, const char *tag);
#endif

#ifdef NC_TP_NO_SLEEP
/**
 * @brief The CST816 into its deep sleep, until its next reset.
 * @return true when it took the write
 */
bool nc_touch_sleep(void);
#endif

/**
 * @brief The controller's I2C address, from its decoder's header.
 * @return the 7-bit address: 0x38 for the FT5x06 map, 0x15 for the CST816
 */
uint8_t nc_touch_addr(void);
