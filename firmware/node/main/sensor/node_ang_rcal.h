/**
 * @file
 * @brief The angle node's remote CALIBRATE (RCNODE_OP_CAL) and its report
 *        (RCNODE_T_ANG_SET), without hardware: a central starts a
 *        session, gathers the 6 faces one at a time, solves or cancels.
 *        Pure C, under the host suite (test_node_ang_rcal).
 *
 * A face is gathered as the node's own CALIBRATE gathers it
 * (nang_cal_begin(), nang_cal_step()): 2s held still, its 40ms means
 * within 8mg per axis, begun again on a move (RCNODE_ACW_MOVED), on 100ms
 * without samples (RCNODE_ACW_NO_SAMPLES) and while the node warms up
 * (RCNODE_ACW_WARMING).  A session takes the gathering from START to its
 * end: START is refused while the node's screen or its console gathers
 * (RCNODE_ACW_BUSY), FACE while the node warms up or has no sensor, FACE
 * and SOLVE without a session.  The caller ends a session at the link's
 * end (nrc_cancel()).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "acc_cal.h"
#include "node_ang_policy.h"
#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The remote session. */
typedef struct {
    bool     active;   /**< a session runs: it owns the gathering */
    uint8_t  state;    /**< RCNODE_ACS_* */
    uint8_t  face;     /**< RCNODE_FACE_* under way or last, 0xFF none */
    uint8_t  why;      /**< RCNODE_ACW_* */
    uint16_t why_mg;   /**< the spread that began the face again, mg */
    uint8_t  result;   /**< the last solve's acc_cal_err_t */
    uint8_t  bad;      /**< its face or axis at fault, 0xFF none */
    bool     saved;    /**< the last accepted solve is kept in NVS */
    int8_t   dg[RCNODE_FACES]; /**< each face's |g| - 1000mg */
    uint16_t agains;   /**< the gathering's begin-agains taken in */
} nrc_t;

/** @brief The node's settings and state the report carries. */
typedef struct {
    uint8_t  axis;     /**< NODE AXIS, RCNODE_AXIS_*, or NANG_AXIS_UNREAD: the
                            report names X and no calibration then, as the
                            frames do */
    uint8_t  arc_deg;  /**< ARC SCALE, ° */
    uint16_t len_mm;   /**< the node's own LENGTH, mm */
    bool     cal;      /**< a calibration is in force */
    bool     warming;  /**< the warm-up blocks */
} nrc_node_t;

/** @brief No session.  @param r the session */
void nrc_init(nrc_t *r);

/**
 * @brief START: every face forgotten, the gathering the session's.
 * @param r    the session
 * @param k    the gathering
 * @param busy the node's screen or console gathers
 * @return RCNODE_ACW_NONE, or RCNODE_ACW_BUSY (nothing changes but why)
 */
uint8_t nrc_start(nrc_t *r, nang_cal_t *k, bool busy);

/**
 * @brief FACE: gather @p face from @p now; a face under way is dropped.
 * @param r       the session
 * @param k       the gathering
 * @param face    RCNODE_FACE_*
 * @param now     the time, ms
 * @param warming the warm-up blocks
 * @param online  the accelerometer is online
 * @return RCNODE_ACW_NONE, or RCNODE_ACW_NO_SESSION, _WARMING or
 *         _NO_SENSOR (the face under way goes on)
 */
uint8_t nrc_face(nrc_t *r, nang_cal_t *k, uint8_t face, uint32_t now,
                 bool warming, bool online);

/**
 * @brief The face under way after the samples so far (nang_cal_step()).
 *        A begin-again nang_cal_add() found among the samples counts as
 *        the step's own: its reason is taken in.
 * @param r       the session
 * @param k       the gathering
 * @param now     the time, ms
 * @param warming the warm-up blocks
 * @return true when a field of the report but held_ms and spread_mg
 *         changed
 */
bool nrc_step(nrc_t *r, nang_cal_t *k, uint32_t now, bool warming);

/**
 * @brief SOLVE: the 6 faces solved (nang_cal_solve()).  An accepted solve
 *        ends the face under way and leaves the session open; the caller
 *        keeps the result in force and in NVS and says so (nrc_saved()).
 * @param r   the session
 * @param k   the gathering
 * @param out receives the calibration when accepted
 * @return ACC_CAL_OK, ACC_CAL_E_ARG without a session or with a face
 *         missing (bad names it), or the solve's refusal
 */
acc_cal_err_t nrc_solve(nrc_t *r, nang_cal_t *k, acc_cal_t *out);

/**
 * @brief Whether the accepted solve is kept in NVS.
 * @param r     the session
 * @param saved it is
 */
void nrc_saved(nrc_t *r, bool saved);

/**
 * @brief CANCEL, or the link's end: the session ends, the face under way
 *        is dropped; the calibration in force stays.
 * @param r the session
 * @param k the gathering; left alone when no session owns it
 */
void nrc_cancel(nrc_t *r, nang_cal_t *k);

/**
 * @brief The report, RCNODE_T_ANG_SET.
 * @param r   the session
 * @param k   the gathering
 * @param n   the node's settings and state
 * @param now the time, ms
 * @param out receives it; hdr.seq and hdr.t_node are the caller's
 */
void nrc_report(const nrc_t *r, const nang_cal_t *k, const nrc_node_t *n,
                uint32_t now, rcnode_ang_set_t *out);

#ifdef __cplusplus
}
#endif
