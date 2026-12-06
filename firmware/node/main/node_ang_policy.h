/**
 * @file node_ang_policy.h
 * @brief The angle role's decisions that need no hardware (node_ang.c):
 *        the screen zero and its refusal while linked, the frame's flags,
 *        which FIFO read the QMI8658 answers, the sensor's state, the
 *        calibration's record in NVS and the gathering of its 6 faces, and
 *        the boot face's readout.  Pure C, under the host suite
 *        (test_node_ang_policy).
 *
 * ZERO (PLAN B.4): the panel's ZERO (RCNODE_OP_ZERO) sets the node's
 * screen zero at the angle of the write, linked or not.  The node's own
 * ZERO (its face, its console) is refused while a panel is linked: the
 * panel holds the zero then ("ZERO ON THE PANEL").  The zero lives in RAM
 * only, and the angles on the link stay the calibrated raw angles.
 *
 * The FIFO read (shared/sense/qmi8658.h): the datasheet names the CTRL9
 * command 05h in Table 33 and Section 5.9.5, and 0Dh in Section 8.1.  The
 * node tries 05h; after NANG_RD_TRIES reads without CmdDone it tries 0Dh,
 * then reads the acceleration registers once a frame (one sample, no
 * FIFO).  The first command that answers stays; the node logs which.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "acc_cal.h"
#include "hinge.h"
#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------------- the zero */

/** @brief The screen zero: the angles taken as 0, both axes. */
typedef struct {
    bool  set;      /**< a zero is set */
    float zero[2];  /**< the angles about X and Y taken as 0, ° */
} nang_zero_t;

/** @brief What a ZERO did. */
typedef enum {
    NANG_ZERO_TAKEN = 0,  /**< the zero is set */
    NANG_ZERO_LINKED,     /**< refused: a panel is linked and holds the
                               zero (ZERO ON THE PANEL) */
    NANG_ZERO_NO_FRAME,   /**< refused: no frame to take it from */
} nang_zero_res_t;

/** @brief No zero.  @param z the zero */
void nang_zero_init(nang_zero_t *z);

/**
 * @brief The node's own ZERO: its face or its console.
 * @param z      the zero
 * @param linked a panel is linked
 * @param h      the last frame; NULL for none
 * @return NANG_ZERO_TAKEN, or why not
 */
nang_zero_res_t nang_zero_local(nang_zero_t *z, bool linked,
                                const hinge_t *h);

/**
 * @brief The panel's ZERO (RCNODE_OP_ZERO).
 * @param z the zero
 * @param h the last frame; NULL for none
 * @return NANG_ZERO_TAKEN or NANG_ZERO_NO_FRAME
 */
nang_zero_res_t nang_zero_panel(nang_zero_t *z, const hinge_t *h);

/**
 * @brief The angle the node's screen shows: against the zero when one is
 *        set.
 * @param z    the zero
 * @param h    the frame
 * @param axis the node's axis
 * @return the angle, -180° to under 180°
 */
float nang_shown(const nang_zero_t *z, const hinge_t *h, hinge_axis_t axis);

/* ------------------------------------------------------------ the frame */

/** @brief What a frame carries beside the angles. */
typedef struct {
    uint8_t  seq;     /**< the STREAM's sequence number */
    uint32_t t_us;    /**< the time of the window's last sample, µs */
    uint8_t  n;       /**< samples in the window */
    bool     clip;    /**< a sample at full scale */
    bool     cal;     /**< a calibration is applied */
    bool     zeroed;  /**< the screen zero is set */
    float    temp_c;  /**< the die temperature, °C */
} nang_frame_in_t;

/**
 * @brief The die temperature as the frame's byte.
 * @param c °C
 * @return rounded, -128 to 127; 0 when not finite
 */
int8_t nang_temp(float c);

/**
 * @brief One RCNODE_T_ANG frame: both angles and qualities, and the
 *        flags (RCNODE_ANF_NO_YAW always; UNCAL, STEEP_X, STEEP_Y, CLIP,
 *        ZEROED as they hold).
 * @param h   the frame's result (hinge_frame())
 * @param in  the rest
 * @param out receives the frame
 * @return false for a NULL argument, a sample count outside 1 to
 *         RCNODE_ANG_N_MAX, or an angle that is not finite
 */
bool nang_frame(const hinge_t *h, const nang_frame_in_t *in,
                rcnode_ang_t *out);

/* ------------------------------------------------------- the FIFO read */

/** @brief Reads without CmdDone before the next way is tried. */
#define NANG_RD_TRIES 5u

/** @brief How the node reads the accelerometer. */
typedef enum {
    NANG_RD_FIFO_05 = 0,  /**< FIFO, CTRL9 command 05h */
    NANG_RD_FIFO_0D,      /**< FIFO, CTRL9 command 0Dh */
    NANG_RD_REGS,         /**< the acceleration registers, once a frame */
} nang_rd_mode_t;

/** @brief Which way answers. */
typedef struct {
    uint8_t mode;     /**< nang_rd_mode_t */
    uint8_t misses;   /**< reads without CmdDone in a row */
    bool    settled;  /**< a command answered: the mode stays */
} nang_rd_t;

/** @brief Start with 05h.  @param r the state */
void nang_rd_init(nang_rd_t *r);

/**
 * @brief The CTRL9 command to send.
 * @param r the state
 * @return 05h or 0Dh; 0 when the node reads the registers
 */
uint8_t nang_rd_cmd(const nang_rd_t *r);

/**
 * @brief A FIFO read's handshake.
 * @param r    the state
 * @param done CmdDone came
 * @return true when the mode changed or settled: the caller logs it
 */
bool nang_rd_result(nang_rd_t *r, bool done);

/* ----------------------------------------------------------- the sensor */

/** @brief Failed frames in a row before the sensor is offline: 500ms. */
#define NANG_OFFLINE_FRAMES 25u

/**
 * @brief The sensor's state from its WHO_AM_I read.
 * @param answered the read was acknowledged
 * @param id       WHO_AM_I
 * @return RCNODE_SENSOR_ABSENT, RCNODE_SENSOR_WRONG_ID or
 *         RCNODE_SENSOR_ONLINE
 */
uint8_t nang_sensor_id(bool answered, uint8_t id);

/**
 * @brief The sensor's state after a frame's read.
 * @param state RCNODE_SENSOR_* now
 * @param fails failed frames in a row, counted here
 * @param ok    this frame's read worked
 * @return the state: ONLINE after a good read, OFFLINE after
 *         NANG_OFFLINE_FRAMES failed ones; else unchanged
 */
uint8_t nang_sensor_frame(uint8_t state, uint8_t *fails, bool ok);

/* ------------------------------------------------------ the calibration */

/** @brief The calibration's NVS record, bytes. */
#define NANG_CAL_LEN 36u
/** @brief Where the calibration's time comes from. @{ */
#define NANG_CAL_RUNTIME 0u /**< the node's run time, s */
#define NANG_CAL_RTC     1u /**< the RTC's date, s since 1970 */
/** @} */

/**
 * @brief A calibration as its NVS record: a mark, a version, the time's
 *        kind, the time, 3 offsets and 3 scales (float, the CPU's order)
 *        and a Fletcher-16 sum.
 * @param c    the calibration; refused when not valid
 * @param when the time it was taken, s
 * @param kind NANG_CAL_RUNTIME or NANG_CAL_RTC
 * @param out  receives NANG_CAL_LEN bytes
 * @return false for a NULL argument or a calibration not valid
 */
bool nang_cal_pack(const acc_cal_t *c, uint32_t when, uint8_t kind,
                   uint8_t out[NANG_CAL_LEN]);

/**
 * @brief A calibration from its NVS record.  Refused: another mark or
 *        version, a wrong sum, a value not finite, an offset over
 *        ACC_CAL_OFF_MAX_G, a scale outside ACC_CAL_SCALE_MIN to
 *        ACC_CAL_SCALE_MAX.
 * @param in   NANG_CAL_LEN bytes
 * @param c    receives the calibration, valid
 * @param when receives its time, s (may be NULL)
 * @param kind receives the time's kind (may be NULL)
 * @return false when refused; @p c is then the identity, not valid
 */
bool nang_cal_unpack(const uint8_t in[NANG_CAL_LEN], acc_cal_t *c,
                     uint32_t *when, uint8_t *kind);

/** @brief How long a face is held still, ms. */
#define NANG_FACE_MS 2000u
/** @brief The longest gap between two samples of a face, ms: a longer one
 *         begins the face again. */
#define NANG_FACE_GAP_MS 100u
/** @brief The fewest samples a face is taken from: one per 40ms. */
#define NANG_FACE_MIN 50u

/** @brief The 6 faces' gathering. */
typedef struct {
    acc_cal_face_t cur;                    /**< the face under way */
    float          mean[ACC_CAL_FACES][3]; /**< each face's mean, g */
    uint8_t        have;                   /**< bit per face taken */
    int8_t         face;                   /**< the face under way, -1 none */
    bool           started;                /**< a sample came since t0 */
    uint32_t       t0;                     /**< when the window began, ms */
    uint32_t       t_last;                 /**< the last sample, ms */
} nang_cal_t;

/** @brief What a face's gathering gave. */
typedef enum {
    NANG_FACE_TAKEN = 0,  /**< still for 2s: its mean is kept */
    NANG_FACE_BUSY,       /**< not 2s yet */
    NANG_FACE_SHAKY,      /**< the spread reached 5mg: begun again */
    NANG_FACE_GAP,        /**< no sample for NANG_FACE_GAP_MS: begun
                               again */
    NANG_FACE_NONE,       /**< no face under way */
} nang_face_res_t;

/** @brief Nothing gathered.  @param k the gathering */
void nang_cal_init(nang_cal_t *k);

/**
 * @brief Begin a face.
 * @param k    the gathering
 * @param face acc_cal_face_id_t
 * @param now  the time, ms
 * @return false for a face outside 0 to 5
 */
bool nang_cal_begin(nang_cal_t *k, int face, uint32_t now);

/**
 * @brief Add a sample to the face under way; nothing without one.  A gap
 *        over NANG_FACE_GAP_MS since the last sample begins the window
 *        again at this one.
 * @param k   the gathering
 * @param g   the sample, g, uncalibrated
 * @param now the sample's time, ms
 */
void nang_cal_add(nang_cal_t *k, const float g[3], uint32_t now);

/**
 * @brief The face under way after its samples: taken once its samples span
 *        NANG_FACE_MS without a gap, number NANG_FACE_MIN or more, the last
 *        within NANG_FACE_GAP_MS of @p now, and spread under
 *        ACC_CAL_STILL_G; begun again at @p now when the spread reached
 *        it or the samples stopped.
 * @param k   the gathering
 * @param now the time, ms
 * @return NANG_FACE_*
 */
nang_face_res_t nang_cal_take(nang_cal_t *k, uint32_t now);

/**
 * @brief Solve once all 6 faces are taken (acc_cal_solve()).
 * @param k    the gathering
 * @param out  receives the calibration
 * @param gmag receives each face's calibrated |g| (may be NULL)
 * @param bad  receives the face or axis at fault, or the first face
 *             missing (may be NULL)
 * @return ACC_CAL_OK, ACC_CAL_E_ARG when a face is missing, or the
 *         solve's refusal
 */
acc_cal_err_t nang_cal_solve(const nang_cal_t *k, acc_cal_t *out,
                             float gmag[ACC_CAL_FACES], int *bad);

/* ------------------------------------------------------ the last frame */

/** @brief A frame older than this, ms, is no frame: ZERO and the face
 *         take nothing from it. */
#define NANG_FRAME_STALE_MS 100u

/**
 * @brief Whether the last frame is fresh.
 * @param have     a frame was taken
 * @param frame_ms its time, ms
 * @param now      the time, ms
 * @return true when one was taken at most NANG_FRAME_STALE_MS ago
 */
bool nang_frame_fresh(bool have, uint32_t frame_ms, uint32_t now);

/* ------------------------------------------------------- the boot face */

/** @brief The readout's longest text, characters. */
#define NANG_READOUT_MAX 6u
/** @brief The hint's longest text, characters. */
#define NANG_HINT_MAX 16u

/**
 * @brief The angle as the boot face's large line: one decimal, "-12.4",
 *        "0.0", "-180.0".
 * @param buf receives it, NANG_READOUT_MAX + 1 bytes or more
 * @param n   its size
 * @param deg the angle; "--" when not finite
 */
void nang_readout(char *buf, size_t n, float deg);

/**
 * @brief The boot face's hint line under the angle: the axis and its
 *        quality, "X 0.98g", "X STEEP 0.62g", "X TOO STEEP", then
 *        " UNCAL" when it fits and no calibration is applied; "NO IMU"
 *        without the sensor.
 * @param buf    receives it, NANG_HINT_MAX + 1 bytes or more
 * @param n      its size
 * @param online the sensor is online
 * @param h      the last frame; NULL for none
 * @param axis   the node's axis
 * @param cal    a calibration is applied
 */
void nang_hint(char *buf, size_t n, bool online, const hinge_t *h,
               hinge_axis_t axis, bool cal);

#ifdef __cplusplus
}
#endif
