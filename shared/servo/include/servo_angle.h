/**
 * @file
 * @brief The angle source of the servo runs: the AS5600's counts as they
 *        come, or the IMU's or the angle node's angle converted to the
 *        same counts (SERVO_ANGLE_COUNTS a turn, center 0), so servo_test
 *        and servo_limrun read one form.  Pure C.
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "servo_test_io.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SERVO_ANGLE_COUNTS 4096u   /**< the AS5600's; 0.088° a count */

/** @brief Where a run takes the angle from: SET_ANGLE_SOURCE's options.
 *         The IMU is the Bluetooth BWT901CL; the NODE is the angle node
 *         (ang_node.h), whose angles go through an IMU model of their own. */
typedef enum {
    SERVO_ANGLE_AS5600 = 0, /**< the output encoder on the horn shaft */
    SERVO_ANGLE_IMU    = 1, /**< the Bluetooth IMU */
    SERVO_ANGLE_NODE   = 2, /**< the angle node */
} servo_angle_src_t;

/** @brief The angle node's axes that are too steep to be measured: bits. @{ */
#define SERVO_NODE_STEEP_X 0x01u  /**< X */
#define SERVO_NODE_STEEP_Y 0x02u  /**< Y */
/** @} */

/** @brief The angle node's two axes at one reading. */
typedef struct {
    bool     valid;       /**< the reading is one to use                  */
    float    deg[2];      /**< the angle about X and Y from the node's zero,
                               before NODE SIGN, ° */
    bool     level;       /**< g holds gravity; false near vertical       */
    float    g[3];        /**< gravity's direction in the node's frame, its
                               ZERO left out (hinge_gravity()), g          */
    uint16_t still_ms[2]; /**< each still this long (imu_still_ms()), ms  */
    uint8_t  steep;       /**< SERVO_NODE_STEEP_ bits: gravity on that axis
                               is under 0.50g, its angle is none           */
} servo_node_axes_t;

/** @brief What the IMU path, or the angle node's, hands in. */
typedef struct {
    bool     valid;      /**< a reading within IMU_STALE_MS */
    float    deg;        /**< from the zero, signed, -180 to 180 */
    uint16_t still_ms;   /**< the IMU's still time at the reading of the
                              axis deg comes from (imu_still_ms()), ms */
    uint32_t taken_ms;   /**< when the panel had it; for one not valid,
                              when it was found so */
    bool     gap;        /**< readings before this one were lost */
    uint8_t  axis;       /**< the angle node's axis deg is of: 1 X, 2 Y; 0
                              not told */
} servo_angle_in_t;

/**
 * @brief The IMU reading as a servo_test_enc_t: raw = lround(deg x
 *        SERVO_ANGLE_COUNTS / 360) mod SERVO_ANGLE_COUNTS, center 0; not
 *        valid carries taken_ms and gap, no_magnet false, weak and strong
 *        false.  A valid one also carries the degrees as they came,
 *        wrapped to -180 to 180, in deg with exact set.
 * @param in  The IMU path's reading.
 * @param out Receives the reading in counts; cleared for a NULL @p in.
 * @return out->valid; false for NULL.
 */
bool servo_angle_enc(const servo_angle_in_t *in, servo_test_enc_t *out);

/** @brief The center count the source's degrees are taken from: @p enc_center
 *         for the AS5600, 0 for the IMU and the NODE.
 *  @param src        The source.
 *  @param enc_center AS5600 center, 0 to 4095.
 *  @return the center count. */
uint16_t servo_angle_center(servo_angle_src_t src, uint16_t enc_center);

/**
 * @brief The source's name for the report and the CSV: "AS5600", "IMU X+",
 *        "IMU Z-", "NODE Y+".  The NODE has X and Y alone: another axis
 *        names it "NODE".  A value past the sources names the AS5600.
 * @param src  The source.
 * @param axis 0 X, 1 Y, 2 Z (the IMU's only).
 * @param neg  The sign.
 * @param buf  Receives the name; NULL writes nothing.
 * @param n    The size of @p buf; 0 writes nothing.
 * @return @p buf.
 */
const char *servo_angle_name(servo_angle_src_t src, uint8_t axis, bool neg,
                             char *buf, size_t n);

#ifdef __cplusplus
}
#endif
