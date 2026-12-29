/**
 * @file
 * @brief The surface's angle about the hinge line a run's first move showed,
 *        from the angle node's gravity: the true angle of the surface however
 *        the node is turned on it and however high the hinge stands over
 *        level (hinge.h).  The node lies flat on the surface.
 *
 * Every reading of the node goes in once.  Before the line is known the
 * tracker says whether gravity stands still and gives the mean of the last
 * SERVO_LINE_MEAN readings; with the line set it gives the angle about it, from
 * the angle where the run's zero is.  That angle is of the same mean: a rest
 * begins anew with every move past 0.5°, so a move is not smoothed, and at rest
 * the noise is a third.  One reading's would span more than NODE PRECISION's
 * 0.10° at a hinge of 45° and more.
 *
 * Pure C, no clock of its own; its millisecond clock wraps at 2^32.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "servo_angle.h"
#include "servo_test_io.h"

/** @brief How many readings the mean takes: 320ms at the node's 50Hz. */
#define SERVO_LINE_MEAN 16u
/** @brief For how many independent ones they count: the node's 9.1Hz filter
 *         passes noise up to 14.3Hz, 28.6 independent readings a second. */
#define SERVO_LINE_MEAN_N 9u
/** @brief Gravity stands still within this of where it stood first, g: 0.5°,
 *         as the still time of an axis (IMU_STILL_DEG). */
#define SERVO_LINE_STILL_G 0.0087f

/** @brief The tracker's state; zeroed, no reading and no line. */
typedef struct {
    servo_grav_t now;      /**< the last reading's                         */
    float    ref[3];       /**< where gravity stood first in this rest, g  */
    uint32_t from_ms;      /**< since when it rests, ms                    */
    uint32_t at_ms;        /**< the last reading's time, ms                */
    float    last[SERVO_LINE_MEAN][3]; /**< the last readings of the rest, g */
    uint8_t  n;            /**< how many, SERVO_LINE_MEAN at most          */
    uint8_t  put;          /**< where the next one goes                    */
    bool     on;           /**< the line is set                            */
    bool     neg;          /**< NODE SIGN negative: the angle turned round */
    float    off_deg;      /**< the line from the node's X axis, °         */
    float    zero_deg;     /**< the angle about it at the zero, °          */
    uint32_t gen;          /**< counts each line set and each cleared      */
} servo_node_line_t;

/**
 * @brief A reading of the angle node, each once.
 * @param l The tracker.
 * @param e The reading; without gravity the rest and the mean are over.
 */
void servo_line_reading(servo_node_line_t *l, const servo_test_enc_t *e);

/**
 * @brief How long gravity stands still, at the last reading.
 * @param l The tracker.
 * @return ms, 60000 at most; 0 without gravity
 */
uint16_t servo_line_still_ms(const servo_node_line_t *l);

/**
 * @brief The mean of the last readings of this rest.
 * @param l The tracker.
 * @return it, n the independent readings in it; the last reading's state
 *         where gravity is not known
 */
servo_grav_t servo_line_mean(const servo_node_line_t *l);

/**
 * @brief From here on the angle is the one about a line.
 * @param l       The tracker.
 * @param off_deg The line from the node's X axis, °.
 * @param zero    Gravity where the angle is 0°, g.
 * @param neg     NODE SIGN negative.
 * @return false, and nothing changed, where @p zero has no angle about it
 */
bool servo_line_set(servo_node_line_t *l, float off_deg, const float zero[3],
                    bool neg);

/**
 * @brief The angle is the axis' again.
 * @param l The tracker.
 */
void servo_line_clear(servo_node_line_t *l);

/**
 * @brief A reading with the angle about the line in place of the axis'.
 * @param l   The tracker, its line set, @p e taken by servo_line_reading().
 * @param e   The reading.
 * @param out Receives it: valid with an angle about the line, whatever the
 *            axis read says; its time and its gap as they were.
 */
void servo_line_enc(const servo_node_line_t *l, const servo_test_enc_t *e,
                    servo_test_enc_t *out);
