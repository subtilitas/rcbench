/**
 * @file
 * @brief Deflection about a hinge from gravity: the ANGLE node's maths.
 *
 * At rest an accelerometer measures gravity in its own frame.  A rotation
 * about the board's X axis moves gravity in the board's Y-Z plane only,
 * and one about Y in the X-Z plane:
 *
 *     angle about X = atan2(ay, az)     qx = sqrt(ay² + az²)   [g]
 *     angle about Y = atan2(-ax, az)    qy = sqrt(ax² + az²)   [g]
 *
 * Positive is a right-hand turn of the board about the axis.  Each is exact
 * for a pure rotation about that axis whatever the hinge's elevation above
 * horizontal, as long as the hinge is not vertical: q is 1g times the
 * cosine of the elevation, and noise and offset errors scale with 1/q.
 * Under HINGE_Q_MIN_G (0.50g, a hinge steeper than 60°) the axis is steep
 * and the node refuses it; from HINGE_Q_OK_G (0.87g, 30° and flatter) it
 * is good; between, it is usable with up to twice the noise.
 *
 * A hinge turned by δ from the chosen axis in the board's plane reads
 * atan(tan θ · cos δ) for a deflection θ with the hinge level: at δ = 5°
 * and θ = 30°, 29.90°.  With the hinge raised by e the board reads
 * atan(tan e · sin δ) at rest, which a ZERO removes; after the ZERO the
 * error at δ = 5° and θ = 30° grows about as tan e: 0.29° at e = 15°,
 * 0.54° at 30°, 0.93° at 45°, 1.73° at 60°.  At θ = 5° and e = 30° it is
 * under 0.05°.
 *
 * Yaw, a turn about Z, is never derived: gravity does not change with it.
 *
 * Angles run from -180° up to, not including, +180°.  A frame
 * (hinge_frame()) is the mean of a window's samples, calibrated
 * (acc_cal.h), then the two angles.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "acc_cal.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HINGE_Q_MIN_G 0.50f  /**< q under this: steep, refused */
#define HINGE_Q_OK_G  0.87f  /**< q from this: good */

/** @brief The hinge's axis on the board. */
typedef enum {
    HINGE_AXIS_X = 0,  /**< along X */
    HINGE_AXIS_Y = 1,  /**< along Y */
} hinge_axis_t;

/** @brief How well an axis can be measured. */
typedef enum {
    HINGE_GOOD = 0,   /**< q from 0.87g */
    HINGE_STEEP,      /**< q 0.50g to under 0.87g: usable, noisier */
    HINGE_TOO_STEEP,  /**< q under 0.50g, or not finite: refused */
} hinge_grade_t;

/** @brief Both axes' angles and qualities. */
typedef struct {
    float ang_x;    /**< angle about X, -180° to under 180° */
    float ang_y;    /**< angle about Y, -180° to under 180° */
    float qx;       /**< quality of X: gravity in the Y-Z plane, g */
    float qy;       /**< quality of Y: gravity in the X-Z plane, g */
    bool  steep_x;  /**< qx under HINGE_Q_MIN_G */
    bool  steep_y;  /**< qy under HINGE_Q_MIN_G */
} hinge_t;

/**
 * @brief An angle brought into -180° to under 180°.
 *
 * @param deg The angle, degrees; finite.
 * @return The same direction in -180° to under 180°.
 */
float hinge_wrap_deg(float deg);

/**
 * @brief An angle against a zero, wrapped: what the node's screen shows
 * after its own ZERO.
 *
 * @param deg The angle.  @param zero The angle taken as 0.
 * @return deg - zero in -180° to under 180°.
 */
float hinge_rel_deg(float deg, float zero);

/**
 * @brief An angle in 0.01° steps, rounded, wrapped to -18000 to 17999.
 *
 * @param deg The angle; finite.
 * @return The steps.
 */
int16_t hinge_cdeg(float deg);

/**
 * @brief A quality in 0.0001g steps, rounded, 0 to 65535.
 *
 * @param q The quality, g.
 * @return The steps; 0 for a value under 0 or not finite.
 */
uint16_t hinge_q_steps(float q);

/**
 * @brief Grades a quality.
 *
 * @param q The quality, g.
 * @return HINGE_GOOD, HINGE_STEEP or HINGE_TOO_STEEP.
 */
hinge_grade_t hinge_grade(float q);

/**
 * @brief Both angles and qualities of one gravity reading.
 *
 * @param g Gravity in the board's frame, g.
 * @param out Receives the result.
 */
void hinge_from_g(const float g[3], hinge_t *out);

/**
 * @brief The angle of one axis.
 *
 * @param h The result.  @param axis The axis.
 * @return ang_x or ang_y.
 */
float hinge_angle(const hinge_t *h, hinge_axis_t axis);

/**
 * @brief The quality of one axis.
 *
 * @param h The result.  @param axis The axis.
 * @return qx or qy.
 */
float hinge_q(const hinge_t *h, hinge_axis_t axis);

/** @brief The least change of gravity in the board's plane that shows a hinge
 *         line, g: a turn of 0.6° with the surface level, 1.2° with a hinge at
 *         60°.  The noise of a change is 0.00084g rms (0.034° rms a reading at
 *         1g, arithmetic from the datasheet), so at the least change 5 times
 *         it turns the line by 22° (atan(5 x 0.00084 / 0.0105)). */
#define HINGE_LINE_MIN_G 0.0105f

/** @brief The hinge as a turn about it showed it. */
typedef struct {
    bool  known;    /**< the turn was large enough (HINGE_LINE_MIN_G)      */
    float off_deg;  /**< the hinge line in the board's plane from its X axis,
                         -90° to 90°; 0 along X, 90 along Y                */
    float up_deg;   /**< the hinge line over level, 0° to 90°              */
} hinge_line_t;

/**
 * @brief Gravity's direction in the board's frame from the two angles, before
 *        any ZERO.
 * @param ang_x The angle about X, °.
 * @param ang_y The angle about Y, °.
 * @param g     Receives it, 1g long.
 * @return false, and nothing written, with the board within 3° of vertical:
 *         the two angles do not tell it there.
 */
bool hinge_gravity(float ang_x, float ang_y, float g[3]);

/**
 * @brief The hinge a surface turned about, from gravity before and after, for
 *        any hinge and any stand of the surface: gravity's part along the
 *        hinge does not change.  The hinge lies in the board's plane.
 * @param from Gravity before, g.
 * @param to   Gravity after, g.
 * @param out  Receives it.
 */
void hinge_line(const float from[3], const float to[3], hinge_line_t *out);

/**
 * @brief The mean of a window's samples per axis.
 *
 * @param s The samples, g.  @param n Their number.
 * @param out Receives the mean.
 * @return false when @p s or @p out is NULL or @p n is 0.
 */
bool hinge_mean(const float (*s)[3], size_t n, float out[3]);

/**
 * @brief One frame: the window's mean, calibrated, then both angles.
 *
 * @param s The samples, g.  @param n Their number.
 * @param cal The calibration, or NULL (or not valid) for none.
 * @param out Receives the result.
 * @return false when the window is empty or a pointer NULL.
 */
bool hinge_frame(const float (*s)[3], size_t n, const acc_cal_t *cal,
                 hinge_t *out);

#ifdef __cplusplus
}
#endif
