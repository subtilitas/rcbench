/**
 * @file node_aface.h
 * @brief The round node's ANGLE faces and its power faces without
 *        hardware: the angle with the trailing edge's travel, the hinge's
 *        state, ZERO and its hold, the 6-step CALIBRATE and its result,
 *        the ANGLE SETUP's values, and the cell and switch-off faces of
 *        either role, as scenes of the round GUI (shared/dial,
 *        dial_scene_t) that dk518_render_scene() draws at 360 x 360.
 *        Pure C, under the host suite (test_node_rface); node_rface.c
 *        holds the faces' state and calls these builders.
 *
 * The ANGLE face (PLAN B.9), DIAL_FACE_ANGLE.  DEFLECTION over the angle the node's screen
 * shows (against its own zero when one is set), one decimal and signed,
 * "+12.4", "-23.0", "0.0".  Under it TRAILING EDGE and the travel
 * LENGTH x sin(angle) in mm, "+12.9mm", as the panel's RUDDER readout
 * (servo_rudder_mm()); without a LENGTH the line SET LENGTH FOR mm.  The
 * ring 0 runs from 12 o'clock, clockwise for a positive angle and
 * anticlockwise for a negative one, half a turn at ARC SCALE and no
 * further.  The hinge's quality q of the node's axis: HINGE OK from
 * 0.87g, HINGE STEEP and q in amber from 0.50g, HINGE TOO STEEP and q in
 * red under 0.50g with the number dimmed and the ring red.  NOT
 * CALIBRATED in amber while no calibration is applied.  The second hint
 * is LENGTH and its mm while a panel is linked, HOLD: ZERO without one.
 *
 * ZERO.  The middle held 1,000ms on the ANGLE face zeroes the node's
 * screen; a hold's progress shows as a second ring inside the first that
 * fills over the 1,000ms (naf_hold_ring(), every hold on the round node),
 * from NAF_HOLD_SHOW_MS on.  ZERO SET in OK green, THIS SCREEN ONLY and NOT
 * SAVED stand NAF_MSG_MS (2s) after it; while a panel is linked the hold
 * is refused with ZERO ON THE PANEL in amber (PLAN B.4).
 *
 * CALIBRATE.  The 6 faces in the order SCREEN UP, SCREEN DOWN, USB-C UP,
 * USB-C DOWN, LEFT EDGE UP, RIGHT EDGE UP (naf_cal_face()); RIGHT EDGE UP
 * before LEFT EDGE UP where the board's screen reads with USB-C at the top
 * (naf_cal_edges()); TOP EDGE UP and BOTTOM EDGE UP for the two where the
 * screen is turned to landscape (naf_cal_turn()).  Each step takes the
 * same pose of the board in every turn.  Each is held
 * still for 2s: a ring that fills over the 2s, the spread so far, 6 rim
 * ticks with the step's in the accent.  A face taken shows its mean's |g|
 * and the next face; a PRESS goes on.  The result: |g| of each face
 * calibrated, ACCEPTED and SAVED, or REFUSED and CALIBRATE AGAIN.
 *
 * Texts: the UI_DIAL_TEXT entries DIAL_N_* of shared/text's table, English
 * or German (RCNODE_LANG_*).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "dial_face.h"
#include "dial_text.h"
#include "ncore_latch.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Times, ms. @{ */
#define NAF_MSG_MS       2000u /**< ZERO SET, ZERO ON THE PANEL stand */
#define NAF_HOLD_SHOW_MS 200u  /**< a hold's ring shows from this on */
#define NAF_CAL_MS       2000u /**< a CALIBRATE face held still */
/** @} */

/** @brief CALIBRATE's steps: the 6 faces. */
#define NAF_CAL_STEPS 6u

/** @brief The hinge's quality limits, g (PLAN B.3). @{ */
#define NAF_Q_OK    0.87f /**< HINGE OK from here */
#define NAF_Q_STEEP 0.50f /**< HINGE STEEP from here; TOO STEEP under */
/** @} */

/** @brief NODE AXIS: the hinge along the board's X or Y (hinge_axis_t's
 *         values). @{ */
#define NAF_AXIS_X 0u /**< along X, the USB-C socket to the opposite rim */
#define NAF_AXIS_Y 1u /**< along Y, across it */
/** @} */

/** @brief ARC SCALE's choices, °, and the default. @{ */
#define NAF_ARC_N       6u
#define NAF_ARC_DEFAULT 45u /**< the default */
/** @} */

/** @brief LENGTH's limits, mm: 0 or NAF_LEN_MIN to NAF_LEN_MAX (the
 *         panel's rule, RCNODE_LEN_*). @{ */
#define NAF_LEN_MIN 10u
#define NAF_LEN_MAX 500u /**< the longest */
/** @} */

/** @brief The ANGLE role's own settings, kept in NVS (node_ang.c,
 *         node_ws185_pwr.c). */
typedef struct {
    uint8_t  axis;     /**< NAF_AXIS_X or NAF_AXIS_Y */
    uint16_t len_mm;   /**< LENGTH, mm: 0 none, else 10 to 500 */
    uint8_t  arc_deg;  /**< ARC SCALE, one of naf_arc_deg() */
    uint8_t  auto_off; /**< AUTO OFF, min: 0 (OFF), 5, 10, 30 */
    uint8_t  dim;      /**< DIM AFTER, s: 0 (OFF), 10, 30, 60 */
} naf_set_t;

/** @brief What a ZERO on the face gave (nang_zero_res_t's order). */
typedef enum {
    NAF_ZERO_TAKEN = 0, /**< the screen zero is set */
    NAF_ZERO_LINKED,    /**< refused: the panel holds the zero */
    NAF_ZERO_NO_FRAME,  /**< refused: no fresh frame */
} naf_zero_t;

/** @brief The ANGLE role's readings for the faces. */
typedef struct {
    bool     online;        /**< the QMI8658 is online */
    bool     have;          /**< a frame of the last 100ms holds */
    float    deg;           /**< the angle the screen shows, ° */
    float    q;             /**< the node axis's quality, g */
    bool     cal;           /**< a calibration is applied */
    bool     zeroed;        /**< the screen zero is set */
    uint16_t len_mm;        /**< LENGTH in force, mm: the linked panel's
                                 once it sent one, else the node's own; 0
                                 none */
    uint16_t cal_ms;        /**< CALIBRATE: the face held still so far */
    uint16_t cal_spread_mg; /**< CALIBRATE: its spread so far, mg */
    uint16_t cal_mg;        /**< CALIBRATE: the face taken, its |g|, mg */
} naf_live_t;

/** @brief The face's own state that node_rface.c keeps. */
typedef struct {
    uint8_t  axis;      /**< NODE AXIS in force */
    uint8_t  arc_deg;   /**< ARC SCALE in force */
    bool     linked;    /**< a panel is linked */
    uint32_t hold_ms;   /**< the middle held so far, 0 none */
    bool     msg;       /**< a ZERO's message stands */
    uint8_t  zero;      /**< naf_zero_t of the last ZERO */
    uint16_t batt_mv;   /**< the cell, mV */
} naf_face_t;

/** @brief CALIBRATE's progress. */
typedef struct {
    uint8_t  step;                  /**< 0 to NAF_CAL_STEPS - 1 */
    bool     taken;                 /**< the step's face is taken */
    bool     done;                  /**< the solve ran: the result shows */
    bool     ok;                    /**< it was accepted */
    bool     saved;                 /**< the calibration is kept in NVS */
    uint16_t g_mg[NAF_CAL_STEPS];   /**< each face's calibrated |g|, mg,
                                         in the steps' order */
} naf_cal_t;

/**
 * @brief The defaults: X, no LENGTH, 45°, AUTO OFF 10min, DIM AFTER 30s.
 * @param s receives them
 */
void naf_set_default(naf_set_t *s);

/**
 * @brief The settings with each value outside its choices at its default.
 * @param s the settings, mended in place
 * @return true when every value was one of its choices
 */
bool naf_set_mend(naf_set_t *s);

/**
 * @brief ARC SCALE's choice @p i.
 * @param i 0 to NAF_ARC_N - 1; another gives NAF_ARC_DEFAULT
 * @return 10, 20, 30, 45, 60 or 90, °
 */
uint8_t naf_arc_deg(unsigned i);

/**
 * @brief LENGTH moved by detents: 0 and 10 next to each other, 1mm a step
 *        up to 100mm, 5mm a step above, 500mm at most.
 * @param mm the LENGTH
 * @param n  detents, clockwise above 0
 * @return the LENGTH
 */
uint16_t naf_len_turn(uint16_t mm, int32_t n);

/**
 * @brief The acc_cal face of a CALIBRATE step.
 * @param step 0 to NAF_CAL_STEPS - 1
 * @return acc_cal_face_id_t; -1 for another step
 */
int naf_cal_face(unsigned step);

/**
 * @brief Which edge CALIBRATE's steps 5 and 6 name, from the board header's
 *        NC_CAL_EDGE_SWAP (node_ang.c sets it at the role's start).
 * @param swap false: node +Y down reads LEFT EDGE UP (the 1.85, the
 *             default); true: RIGHT EDGE UP (the C6-1.47, whose screen
 *             reads with USB-C at the top)
 */
void naf_cal_edges(bool swap);

/**
 * @brief Which way the screen reads, for the names of CALIBRATE's steps 5
 *        and 6: turned to landscape, the edges the portrait names LEFT and
 *        RIGHT read as the bottom and the top edge (USB-C at the left) or
 *        the top and the bottom edge (USB-C at the right).  node_rdisp.c
 *        sets it with the screen's turn.
 * @param turn NST_TURN_*; another reads as NST_TURN_NONE
 */
void naf_cal_turn(uint8_t turn);

/**
 * @brief The name of a CALIBRATE step, as the board's edges read on the
 *        screen as it is turned (naf_cal_edges(), naf_cal_turn()).
 * @param step 0 to NAF_CAL_STEPS - 1
 * @return its text; DIAL_N_RESULT for another step
 */
dial_text_id_t naf_cal_name(unsigned step);

/**
 * @brief The trailing edge's travel, LENGTH x sin(angle), in 0.1mm,
 *        rounded half away from zero.
 * @param deg    the angle, °
 * @param len_mm LENGTH, mm; under NAF_LEN_MIN gives 0
 * @return 0.1mm
 */
int32_t naf_edge_mm10(float deg, uint16_t len_mm);

/**
 * @brief The ring of the angle: |angle| / ARC SCALE of half a turn from 12
 *        o'clock, clockwise for a positive angle, no longer than half a
 *        turn.
 * @param s       the scene; ring 0 is set
 * @param deg     the angle, °
 * @param arc_deg ARC SCALE, °
 * @param color   ui_color_id_t
 */
void naf_angle_ring(dial_scene_t *s, float deg, uint8_t arc_deg,
                    uint8_t color);

/**
 * @brief A hold's progress: the first ring after the face's own rings,
 *        hold_ms of 1,000ms, in TEXT.  Nothing under NAF_HOLD_SHOW_MS or
 *        with every ring in use.
 * @param s       the scene
 * @param hold_ms the middle held so far, ms
 */
void naf_hold_ring(dial_scene_t *s, uint32_t hold_ms);

/**
 * @brief The ANGLE face's body, rings and hints; the caller sets the
 *        title and the furniture.
 * @param s    the scene
 * @param lang RCNODE_LANG_*
 * @param f    the face's state
 * @param a    the readings
 */
void naf_angle(dial_scene_t *s, uint8_t lang, const naf_face_t *f,
               const naf_live_t *a);

/**
 * @brief A CALIBRATE face: a step under way or taken, or the result.
 * @param s    the scene; the caller's furniture stays, the pill goes
 * @param lang RCNODE_LANG_*
 * @param c    the progress
 * @param a    the readings: the face's still time, spread and |g|
 */
void naf_cal(dial_scene_t *s, uint8_t lang, const naf_cal_t *c,
             const naf_live_t *a);

/**
 * @brief LENGTH's value face: 0 to 500mm, the step at the value, the value
 *        before.
 * @param s    the scene
 * @param lang RCNODE_LANG_*
 * @param mm   the value on the face
 * @param was  the value on entry
 */
void naf_len_face(dial_scene_t *s, uint8_t lang, uint16_t mm, uint16_t was);

/**
 * @brief The words of the ANGLE SETUP rows and values (NODE AXIS, LENGTH,
 *        ARC SCALE, AUTO OFF, DIM AFTER, ORIENTATION, CALIBRATE).
 * @{ */
/** @brief NODE AXIS.  @param lang RCNODE_LANG_*  @return the row's name */
const char *naf_row_axis(uint8_t lang);
/** @brief LENGTH.  @param lang RCNODE_LANG_*  @return the row's name */
const char *naf_row_len(uint8_t lang);
/** @brief ARC SCALE.  @param lang RCNODE_LANG_*  @return the row's name */
const char *naf_row_arc(uint8_t lang);
/** @brief AUTO OFF.  @param lang RCNODE_LANG_*  @return the row's name */
const char *naf_row_auto_off(uint8_t lang);
/** @brief DIM AFTER.  @param lang RCNODE_LANG_*  @return the row's name */
const char *naf_row_dim(uint8_t lang);
/** @brief ORIENTATION.  @param lang RCNODE_LANG_*  @return the row's
 *  name */
const char *naf_row_turn(uint8_t lang);
/** @brief CALIBRATE.  @param lang RCNODE_LANG_*  @return the row's name */
const char *naf_row_cal(uint8_t lang);
/** @} */

/**
 * @brief A value of the ANGLE SETUP as text.
 * @param lang RCNODE_LANG_*
 * @param kind 'a' NODE AXIS, 'l' LENGTH, 'r' ARC SCALE, 'o' AUTO OFF,
 *             'd' DIM AFTER, 't' ORIENTATION (v: NST_TURN_*), 'c'
 *             CALIBRATE (v: 1 calibrated)
 * @param v    the value
 * @param buf  receives the text
 * @param n    its size
 */
void naf_value(uint8_t lang, char kind, unsigned v, char *buf, size_t n);

/**
 * @brief A power message of the latch as its face: the switch-off's warning
 *        (blinking, DIAL_OFF_WARN) and choice (DIAL_OFF_ASK), BATTERY EMPTY,
 *        SWITCHING OFF, and ON USB.  The caller's furniture stays; the pill
 *        goes.
 * @param s       the scene
 * @param lang    RCNODE_LANG_*
 * @param o       the latch's output; o->msg is not NCORE_LM_NONE
 * @param title   the node's title, "ANGLE-3A10"
 * @param batt_mv the cell, mV
 * @param now_ms  the clock: the warning's blink, 500ms red and 500ms dark
 */
void naf_power(dial_scene_t *s, uint8_t lang, const ncore_latch_out_t *o,
               const char *title, uint16_t batt_mv, uint32_t now_ms);

#ifdef __cplusplus
}
#endif
