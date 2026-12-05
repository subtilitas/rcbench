/**
 * @file
 * @brief The accelerometer's 6-position calibration: offset and scale per
 * axis from the board resting on each of its 6 faces.
 *
 * At rest an accelerometer reads +1g on an axis that points up and -1g on
 * one that points down.  With u the mean reading of an axis pointing up
 * and d pointing down, in g:
 *
 *     offset = (u + d) / 2        scale = (u - d) / 2
 *     calibrated = (raw - offset) / scale
 *
 * The QMI8658's initial offset is up to ±100mg and its sensitivity off by
 * up to ±6% (QMI8658C Rev 0.9, Table 7): an offset of 0.1g on Z alone
 * turns a 30° deflection into 27.4°.
 *
 * A solve is refused when a face's dominant axis is not the one asked for
 * (ACC_CAL_E_FACE), when an offset is over ACC_CAL_OFF_MAX_G or a scale
 * outside ACC_CAL_SCALE_MIN to ACC_CAL_SCALE_MAX (ACC_CAL_E_RANGE), and
 * when the calibrated |g| of any face is off 1.000g by more than
 * ACC_CAL_GMAG_TOL, 2% (ACC_CAL_E_GMAG).  The two-point solve sets the
 * face's own axis to exactly ±1g, so a face's |g| over 1.02g comes from the
 * other two axes: a face held tilted by more than 11.6°, or
 * cross-axis error.
 *
 * Faces of the Waveshare ESP32-S3-Touch-LCD-1.85 (axes by the silkscreen
 * beside U10, schematic Rev2.1 sheet 2: X away from the USB-C socket, Y to
 * the right seen from the screen side, Z out of the back): screen up is
 * ACC_CAL_Z_DN, screen down ACC_CAL_Z_UP, USB-C up ACC_CAL_X_DN, USB-C down
 * ACC_CAL_X_UP, right edge up ACC_CAL_Y_UP, left edge up ACC_CAL_Y_DN.
 *
 * Each face's mean comes from samples held still: acc_cal_face_t gathers
 * them and gives their spread; the wizard asks for 2s under
 * ACC_CAL_STILL_G (5mg).
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ACC_CAL_GMAG_TOL   0.02f  /**< |g| off 1.000g by more: refused */
#define ACC_CAL_OFF_MAX_G  0.25f  /**< offset over this: refused, g */
#define ACC_CAL_SCALE_MIN  0.85f  /**< scale under this: refused */
#define ACC_CAL_SCALE_MAX  1.15f  /**< scale over this: refused */
#define ACC_CAL_FACE_MIN_G 0.70f  /**< the asked axis reads at least, g */
#define ACC_CAL_STILL_G    0.005f /**< a face's spread under this is still */

/** @brief The 6 faces: which axis points up or down. */
typedef enum {
    ACC_CAL_X_UP = 0,  /**< +X up: X reads +1g */
    ACC_CAL_X_DN,      /**< +X down: X reads -1g */
    ACC_CAL_Y_UP,      /**< +Y up */
    ACC_CAL_Y_DN,      /**< +Y down */
    ACC_CAL_Z_UP,      /**< +Z up */
    ACC_CAL_Z_DN,      /**< +Z down */
    ACC_CAL_FACES,     /**< the number of faces */
} acc_cal_face_id_t;

/** @brief A solve's outcome. */
typedef enum {
    ACC_CAL_OK = 0,   /**< solved and accepted */
    ACC_CAL_E_ARG,    /**< a NULL pointer or a value that is not finite */
    ACC_CAL_E_FACE,   /**< a face's dominant axis is not the asked one */
    ACC_CAL_E_RANGE,  /**< an offset or a scale out of its range */
    ACC_CAL_E_GMAG,   /**< a face's calibrated |g| off by more than 2% */
} acc_cal_err_t;

/** @brief A calibration: per axis, calibrated = (raw - off) / scale. */
typedef struct {
    float off[3];    /**< offset per axis, g */
    float scale[3];  /**< scale per axis, 1.0 = nominal */
    bool  valid;     /**< solved and accepted */
} acc_cal_t;

/** @brief One face's samples gathered: mean and spread. */
typedef struct {
    float    sum[3];  /**< the sum per axis, g */
    float    min[3];  /**< the lowest per axis, g */
    float    max[3];  /**< the highest per axis, g */
    uint32_t n;       /**< samples taken */
} acc_cal_face_t;

/**
 * @brief A calibration that changes nothing: offsets 0, scales 1, not
 * valid.
 *
 * @param c The calibration.
 */
void acc_cal_identity(acc_cal_t *c);

/**
 * @brief Applies a calibration.  Without one (NULL or not valid) the
 * reading passes unchanged.
 *
 * @param c The calibration or NULL.
 * @param in The reading, g.  @param out Receives it calibrated; may be
 *        @p in.
 */
void acc_cal_apply(const acc_cal_t *c, const float in[3], float out[3]);

/**
 * @brief Solves offset and scale per axis from the 6 face means.
 *
 * @param face The mean reading per face, g, indexed by acc_cal_face_id_t.
 * @param out Receives the calibration; valid only on ACC_CAL_OK.
 * @param gmag Receives each face's calibrated |g| (may be NULL); filled
 *        on ACC_CAL_OK and ACC_CAL_E_GMAG.
 * @param bad Receives the face at fault on ACC_CAL_E_FACE and
 *        ACC_CAL_E_GMAG, the axis (0 to 2) on ACC_CAL_E_RANGE (may be NULL).
 * @return The outcome.
 */
acc_cal_err_t acc_cal_solve(const float face[ACC_CAL_FACES][3],
                            acc_cal_t *out, float gmag[ACC_CAL_FACES],
                            int *bad);

/**
 * @brief Empties a face's gathering.
 *
 * @param f The gathering.
 */
void acc_cal_face_reset(acc_cal_face_t *f);

/**
 * @brief Adds one sample to a face's gathering.
 *
 * @param f The gathering.  @param g The sample, g.
 */
void acc_cal_face_add(acc_cal_face_t *f, const float g[3]);

/**
 * @brief A face's mean.
 *
 * @param f The gathering.  @param mean Receives the mean per axis, g.
 * @return false with no sample taken.
 */
bool acc_cal_face_mean(const acc_cal_face_t *f, float mean[3]);

/**
 * @brief A face's spread: the largest of max - min over the 3 axes.
 *
 * @param f The gathering.
 * @return The spread in g; 0 with fewer than 2 samples.
 */
float acc_cal_face_spread(const acc_cal_face_t *f);

#ifdef __cplusplus
}
#endif
