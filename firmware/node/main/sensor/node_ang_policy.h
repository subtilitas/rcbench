/**
 * @file
 * @brief The angle role's decisions that need no hardware (node_ang.c):
 *        the screen zero and its refusal while linked, the warm-up after
 *        power-up, the frame's flags,
 *        which FIFO read the QMI8658 answers, the sensor's state, the
 *        calibration's record in NVS and the gathering of its 6 faces.
 *        Pure C, under the host suite
 *        (test_node_ang_policy).
 *
 * ZERO (PLAN B.4): the panel's ZERO (RCNODE_OP_ZERO) sets the node's
 * screen zero at the angle of the write, linked or not.  Both ZEROs wait
 * for the warm-up (nang_warm_blocks()): refused, never queued.  The node's own
 * ZERO (its face, its console) is refused while a panel is linked: the
 * panel holds the zero then ("ZERO ON THE PANEL").  The zero lives in RAM
 * only, and the angles on the link stay the calibrated raw angles.
 *
 * The FIFO read (shared/sense/qmi8658.h): CTRL9 command 05h
 * (CTRL_CMD_REQ_FIFO, QMI8658A Rev A Table 28).  After NANG_RD_TRIES reads
 * without CmdDone the node reads the acceleration registers once a frame
 * (one sample, no FIFO).  0Dh, which the C datasheet's Section 8.1 names,
 * is CTRL_CMD_CONFIGURE_PEDOMETER in the A datasheet's Table 28 and is
 * never sent.  05h answering once keeps the FIFO; the node logs it.
 *
 * The node frame: every sample is turned from the QMI8658's axes into the
 * node frame first (nang_axes_apply(), the board header's NC_IMU_AXIS_*),
 * so the calibration, the angles and the calibration faces' names see
 * one frame on every board: X from the board's middle away from USB-C,
 * Z out of the back (away from the screen), Y = Z x X.
 *
 * A calibration face (nang_cal_add(), nang_cal_take()) is taken from 2s
 * of samples held still.  Still means: the means of its 40ms blocks lie
 * within 8mg per axis.  A single raw sample does not decide it: the
 * QMI8658's raw samples on a still table spread about as far as that
 * limit.  A single outlier shifts its block's mean by a tenth of its
 * size: one under about 60mg is taken into the mean, a knock that leaves
 * a block 8mg off begins the face again.  At the take the block under
 * way joins the check once it holds half a block's samples, so no
 * sample of the mean escapes it; there one outlier weighs a fifth.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "acc_cal.h"
#include "hinge.h"
#include "ncore_store.h"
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
    NANG_ZERO_WARMING,    /**< refused: the node warms up
                               (nang_warm_blocks()) */
} nang_zero_res_t;

/** @brief No zero.  @param z the zero */
void nang_zero_init(nang_zero_t *z);

/**
 * @brief The node's own ZERO: its face or its console.  Refused while
 *        linked first, then without a frame, then while warming.
 * @param z       the zero
 * @param linked  a panel is linked
 * @param h       the last frame; NULL for none
 * @param warming the warm-up blocks ZERO (nang_warm_blocks())
 * @return NANG_ZERO_TAKEN, or why not
 */
nang_zero_res_t nang_zero_local(nang_zero_t *z, bool linked,
                                const hinge_t *h, bool warming);

/**
 * @brief The panel's ZERO (RCNODE_OP_ZERO).
 * @param z       the zero
 * @param h       the last frame; NULL for none
 * @param warming the warm-up blocks ZERO (nang_warm_blocks())
 * @return NANG_ZERO_TAKEN, NANG_ZERO_NO_FRAME or NANG_ZERO_WARMING
 */
nang_zero_res_t nang_zero_panel(nang_zero_t *z, const hinge_t *h,
                                bool warming);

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
    bool     warming; /**< the warm-up blocks ZERO (nang_warm_blocks()) */
    int8_t   warm;    /**< the temperature's rate, 0.1°C/min; 0 none
                           (nang_warm_rate()) */
    bool     zero_refused; /**< the last panel ZERO was refused on this
                                link */
} nang_frame_in_t;

/**
 * @brief The die temperature as the frame's byte.
 * @param c °C
 * @return rounded, -128 to 127; 0 when not finite
 */
int8_t nang_temp(float c);

/**
 * @brief One RCNODE_T_ANG frame: both angles and qualities, the
 *        temperature and its rate, and the flags (RCNODE_ANF_NO_YAW
 *        always; UNCAL, STEEP_X, STEEP_Y, CLIP, ZEROED, WARMING,
 *        ZERO_REFUSED as they hold).
 * @param h   the frame's result (hinge_frame())
 * @param in  the rest
 * @param out receives the frame
 * @return false for a NULL argument, a sample count outside 1 to
 *         RCNODE_ANG_N_MAX, or an angle that is not finite
 */
bool nang_frame(const hinge_t *h, const nang_frame_in_t *in,
                rcnode_ang_t *out);

/* ---------------------------------------------------------- NODE AXIS */

/** @brief NODE AXIS whose stored choice cannot be read (NAF_AXIS_UNREAD). */
#define NANG_AXIS_UNREAD 2u

/**
 * @brief NODE AXIS from the store.
 * @param s the store
 * @return HINGE_AXIS_X when none is stored; the stored axis;
 *         NANG_AXIS_UNREAD for a failed read and for a value that is no axis
 */
uint8_t nang_axis_load(const ncore_store_t *s);

/**
 * @brief Keep NODE AXIS.
 * @param s    the store
 * @param axis HINGE_AXIS_X, HINGE_AXIS_Y or NANG_AXIS_UNREAD, which is no
 *             choice: the store stays as it is
 * @return false when the store did not take a choice
 */
bool nang_axis_save(const ncore_store_t *s, uint8_t axis);

/**
 * @brief The axis the node turns about.
 * @param axis NODE AXIS or NANG_AXIS_UNREAD
 * @return the axis; HINGE_AXIS_X, the choice of a node never set, for
 *         NANG_AXIS_UNREAD
 */
hinge_axis_t nang_axis_used(uint8_t axis);

/**
 * @brief Whether a frame counts as calibrated: with a calibration and a
 *        known axis.
 * @param cal  a calibration is applied
 * @param axis NODE AXIS or NANG_AXIS_UNREAD
 * @return false: the frame carries RCNODE_ANF_UNCAL
 */
bool nang_cal_holds(bool cal, uint8_t axis);

/* ------------------------------------------------------- the FIFO read */

/** @brief Reads without CmdDone before the registers are taken. */
#define NANG_RD_TRIES 5u

/** @brief How the node reads the accelerometer. */
typedef enum {
    NANG_RD_FIFO_05 = 0,  /**< FIFO, CTRL9 command 05h */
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
 * @return 05h; 0 when the node reads the registers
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

/* ------------------------------------------------------- the node frame */

/** @brief One entry of a chip-to-node axis map as a matrix element:
 *         1 or -1 where node axis row takes chip axis col (1 to 3), else
 *         0.  @param m the map's entry @param col the chip axis, 1 to 3 */
#define NANG_AXES_E(m, col) ((m) == (col) ? 1 : (m) == -(col) ? -1 : 0)
/**
 * @brief The determinant of a chip-to-node axis map, a constant
 *        expression: +1 for a proper rotation, -1 for a mirror, 0 when two
 *        entries name one chip axis.
 * @param a node X's entry (1 X, 2 Y, 3 Z, negative: negated)
 * @param b node Y's entry
 * @param c node Z's entry
 */
#define NANG_AXES_DET(a, b, c)                                              \
    (NANG_AXES_E(a, 1) * (NANG_AXES_E(b, 2) * NANG_AXES_E(c, 3)             \
                          - NANG_AXES_E(b, 3) * NANG_AXES_E(c, 2))          \
     - NANG_AXES_E(a, 2) * (NANG_AXES_E(b, 1) * NANG_AXES_E(c, 3)           \
                            - NANG_AXES_E(b, 3) * NANG_AXES_E(c, 1))        \
     + NANG_AXES_E(a, 3) * (NANG_AXES_E(b, 1) * NANG_AXES_E(c, 2)           \
                            - NANG_AXES_E(b, 2) * NANG_AXES_E(c, 1)))

/**
 * @brief Whether a chip-to-node axis map is a proper rotation: each entry
 *        1 to 3 or -1 to -3, determinant +1.
 * @param map node X, Y and Z: chip axis |v| (1 X, 2 Y, 3 Z), negated for
 *            v < 0
 * @return true when a chip-to-node axis map is a proper rotation
 */
bool nang_axes_proper(const int map[3]);

/**
 * @brief Whether a map leaves the chip's axes as they are.
 * @param map as nang_axes_proper()
 * @return true for { 1, 2, 3 }
 */
bool nang_axes_identity(const int map[3]);

/**
 * @brief One sample from the chip's axes into the node frame.
 * @param map as nang_axes_proper(); a map that is not proper copies @p in
 * @param in  the chip's sample, g
 * @param out receives the node frame's, g; may be @p in
 */
void nang_axes_apply(const int map[3], const float in[3], float out[3]);

/**
 * @brief The board's sign on both hinge angles (NC_ANG_SIGN): the angles
 *        as the node in its mount reads them, before ZERO, STREAM and the
 *        face.  Negating both equals a 180° turn about Z for the angles.
 * @param h    the frame's angles; ang_x and ang_y change, q and the steep
 *             flags stay
 * @param sign -1 negates both (wrapped to -180° to under 180°); any other
 *             value leaves them
 */
void nang_ang_sign(hinge_t *h, int sign);

/* ------------------------------------------------------ the calibration */

/** @brief The calibration's NVS record, bytes. */
#define NANG_CAL_LEN 36u
/** @brief The record's versions. @{ */
#define NANG_CAL_VER_CHIP 1u /**< taken in the QMI8658's axes */
#define NANG_CAL_VER_NODE 2u /**< taken in the node frame; written now */
/** @} */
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
 * @brief A calibration from its NVS record.  Refused: another mark, a
 *        version other than NANG_CAL_VER_NODE (NANG_CAL_VER_CHIP as well
 *        where @p chip_is_node), a wrong sum, a value not finite, an offset over
 *        ACC_CAL_OFF_MAX_G, a scale outside ACC_CAL_SCALE_MIN to
 *        ACC_CAL_SCALE_MAX.
 * @param in   NANG_CAL_LEN bytes
 * @param chip_is_node the board's chip axes are the node frame
 *             (nang_axes_identity()): a record in the chip's axes holds
 * @param c    receives the calibration, valid
 * @param when receives its time, s (may be NULL)
 * @param kind receives the time's kind (may be NULL)
 * @return false when refused; @p c is then the identity, not valid
 */
bool nang_cal_unpack(const uint8_t in[NANG_CAL_LEN], bool chip_is_node,
                     acc_cal_t *c, uint32_t *when, uint8_t *kind);

/** @brief How long a face is held still, ms. */
#define NANG_FACE_MS 2000u
/** @brief The longest gap between two samples of a face, ms: a longer one
 *         begins the face again.  5 frames of RCNODE_ANG_MS; a FIFO
 *         batch's samples share one time. */
#define NANG_FACE_GAP_MS 100u
/** @brief The fewest samples a face is taken from: one per 40ms. */
#define NANG_FACE_MIN 50u
/** @brief A block's length, ms: the stillness compares the means of
 *         blocks this long, 2 frames of about 5 samples at 250Hz.  Its
 *         mean cancels a shake at 25Hz; hand tremor (4 to 12Hz) keeps 66%
 *         to 97% of its amplitude in it. */
#define NANG_BLOCK_MS 40u
/** @brief A face is still while its blocks' means lie within this per
 *         axis, g.  The node's own limit; ACC_CAL_STILL_G stays the
 *         BWT901CL's.  Simulated with the 9.1Hz filter on (host suite, 200
 *         faces each): white noise of 2.24mg rms before the filter (the
 *         datasheet's 200ug/sqrt(Hz)) takes every face first time, as do
 *         3mg; 5mg takes 199, 6mg 182 and 8mg 25 first time.  The raw
 *         samples' 5mg of the old rule took 149 at 2.24mg and none from
 *         3mg.  The part's real noise is not measured. */
#define NANG_STILL_G 0.008f
/** @brief How long the reason of a begin-again shows, ms. */
#define NANG_WHY_MS 1000u

/** @brief The 6 faces' gathering. */
typedef struct {
    acc_cal_face_t cur;                    /**< the face under way: every
                                                sample, for its mean */
    float          mean[ACC_CAL_FACES][3]; /**< each face's mean, g */
    float          b_sum[3];               /**< the block under way: sums */
    float          m_min[3];               /**< the blocks' means: least */
    float          m_max[3];               /**< the blocks' means: most */
    uint16_t       b_n;                    /**< the block's samples */
    uint16_t       blocks;                 /**< blocks finished */
    uint32_t       b_t0;                   /**< the block's first sample */
    uint8_t        have;                   /**< bit per face taken */
    int8_t         face;                   /**< the face under way, -1 none */
    bool           started;                /**< a sample came since t0 */
    uint8_t        why;                    /**< the last begin-again:
                                                NANG_FACE_SHAKY or
                                                NANG_FACE_GAP, else
                                                NANG_FACE_NONE */
    uint16_t       why_mg;                 /**< its spread, mg */
    uint32_t       why_ms;                 /**< its time, ms */
    uint16_t       agains;                 /**< begin-agains counted,
                                                wraps: one that
                                                nang_cal_add() found as
                                                well as the step's */
    uint32_t       t0;                     /**< when the window began, ms */
    uint32_t       t_last;                 /**< the last sample, ms */
} nang_cal_t;

/** @brief What a face's gathering gave. */
typedef enum {
    NANG_FACE_TAKEN = 0,  /**< still for 2s: its mean is kept */
    NANG_FACE_BUSY,       /**< not 2s yet */
    NANG_FACE_SHAKY,      /**< the blocks' means spread NANG_STILL_G or
                               more: begun again */
    NANG_FACE_GAP,        /**< no sample for NANG_FACE_GAP_MS: begun
                               again */
    NANG_FACE_NONE,       /**< no face under way */
    NANG_FACE_WARMING,    /**< the node warms up: begun again
                               (nang_cal_step()) */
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
 *        within NANG_FACE_GAP_MS of @p now, and the means of its
 *        NANG_BLOCK_MS blocks lie within NANG_STILL_G per axis.  At the
 *        take the block under way joins them once it holds half a
 *        finished block's samples on average; a shorter one waits for
 *        the next batch.  Begun
 *        again at @p now when they spread that far or the samples
 *        stopped, the reason kept (nang_cal_why()).
 * @param k   the gathering
 * @param now the time, ms
 * @return NANG_FACE_*
 */
nang_face_res_t nang_cal_take(nang_cal_t *k, uint32_t now);

/**
 * @brief One step of the face under way, as the node's screen and the
 *        remote CALIBRATE both take it: while the node warms up
 *        (nang_warm_blocks()) the face begins again at @p now and keeps
 *        NANG_FACE_WARMING as its reason, so no sample of the warm-up
 *        joins a face; else nang_cal_take().
 * @param k       the gathering
 * @param now     the time, ms
 * @param warming the warm-up blocks
 * @return NANG_FACE_*
 */
nang_face_res_t nang_cal_step(nang_cal_t *k, uint32_t now, bool warming);

/**
 * @brief The face's stillness so far: the most any axis's finished block
 *        means lie apart.
 * @param k the gathering
 * @return g; 0 before 2 blocks
 */
float nang_cal_spread(const nang_cal_t *k);

/**
 * @brief Why the face under way began again, for NANG_WHY_MS after it.
 * @param k   the gathering
 * @param now the time, ms
 * @param mg  receives the spread that began it again, mg (may be NULL)
 * @return NANG_FACE_SHAKY, NANG_FACE_GAP or NANG_FACE_WARMING;
 *         NANG_FACE_NONE without a face under way, a begin-again or after
 *         NANG_WHY_MS
 */
nang_face_res_t nang_cal_why(const nang_cal_t *k, uint32_t now,
                             uint16_t *mg);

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

/* ----------------------------------------------------------- the warm-up */

/** @brief The warm-up's window: the rate is the least-squares slope of the
 *         1s temperature samples of the last NANG_WARM_WIN_S, s.  At 120s
 *         one step of 0.25°C in the window reads 0.19°C/min at most
 *         (1.5 x step / window), under the threshold, so the step size of
 *         a coarse reading alone never holds WARMING; 60s would read
 *         0.375°C/min.  White noise of 0.07°C rms (a 0.25°C step's
 *         quantisation) reads 0.011°C/min rms.  The slope is the rate at
 *         the window's middle, 60s back: while the warm-up slows it reads
 *         high, and STABLE comes late rather than early. */
#define NANG_WARM_WIN_S 120u
/** @brief The fewest valid samples in the window for a verdict: half of
 *         it.  Fewer, and the state stays. */
#define NANG_WARM_MIN_N 60u
/** @brief The fewest valid samples for a rate to show, 10s of them. */
#define NANG_WARM_RATE_N 10u
/** @brief WARMING ends at this rate or under, 0.01°C/min (0.2°C/min, the
 *         owner's figure of 2026-12-11). */
#define NANG_WARM_STABLE_C100 20
/** @brief STABLE turns to WARMING again above this rate, 0.01°C/min
 *         (0.3°C/min): 0.1°C/min of hysteresis. */
#define NANG_WARM_AGAIN_C100 30
/** @brief The longest stretch the warm-up blocks ZERO, s: 10min.  The
 *         owner's node moved 0.5° in its first 3min; the cap is 3 times
 *         that and more.  A temperature that keeps moving, or none, gives
 *         CAPPED after it. */
#define NANG_WARM_CAP_S 600u
/** @brief The die temperature's step, 1/256°C (QMI8658A Table 21). */
#define NANG_WARM_LSB_PER_C 256

/** @brief The warm-up's state. */
typedef enum {
    NANG_WARM_UNKNOWN = 0,  /**< no temperature since the start: ZERO
                                 waits, up to NANG_WARM_CAP_S */
    NANG_WARM_WARMING,      /**< the window is not full yet, or the rate
                                 is over the threshold: ZERO waits */
    NANG_WARM_STABLE,       /**< the rate is under the threshold */
    NANG_WARM_CAPPED,       /**< NANG_WARM_CAP_S passed without STABLE:
                                 ZERO is taken; STABLE follows once the
                                 rate falls under the threshold */
} nang_warm_state_t;

/** @brief The warm-up: a ring of one temperature a second. */
typedef struct {
    int16_t  lsb[NANG_WARM_WIN_S];   /**< each second's temperature,
                                          1/256°C */
    uint32_t sec[NANG_WARM_WIN_S];   /**< its second since the start */
    bool     ok[NANG_WARM_WIN_S];    /**< the slot holds a reading */
    uint8_t  state;                  /**< nang_warm_state_t */
    bool     seen;                   /**< a reading came since the start */
    uint32_t first_s;                /**< the first reading's second */
    uint32_t since_s;                /**< when the blocking stretch began */
    uint32_t now_s;                  /**< the last sample's second */
} nang_warm_t;

/**
 * @brief The start: UNKNOWN, its stretch from @p now_s.
 * @param w     the warm-up
 * @param now_s the time since the start, s
 */
void nang_warm_init(nang_warm_t *w, uint32_t now_s);

/**
 * @brief One temperature read: kept in its second's slot (a second read
 *        within it replaces it), then the state follows.  A read that
 *        failed (NAN, an infinity) leaves the slot empty and moves the
 *        clock alone.
 * @param w     the warm-up
 * @param now_s the time since the start, s; not before the last
 * @param c     the die temperature, °C; NAN when the read failed
 */
void nang_warm_add(nang_warm_t *w, uint32_t now_s, float c);

/**
 * @brief The state.
 * @param w the warm-up
 * @return nang_warm_state_t
 */
nang_warm_state_t nang_warm_state(const nang_warm_t *w);

/**
 * @brief Whether the warm-up refuses ZERO: UNKNOWN and WARMING.
 * @param w the warm-up
 * @return true while it does
 */
bool nang_warm_blocks(const nang_warm_t *w);

/**
 * @brief The temperature's rate over the window, least squares.
 * @param w   the warm-up
 * @param c10 receives it, 0.1°C/min, rounded half away from zero and
 *            held to -127 to 127 (the frame's byte); may be NULL
 * @return false with fewer than NANG_WARM_RATE_N readings in the window
 */
bool nang_warm_rate(const nang_warm_t *w, int8_t *c10);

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

#ifdef __cplusplus
}
#endif
