/**
 * @file node_aface.h
 * @brief The angle role's settings, readings and CALIBRATE's steps for the
 *        touch-face boards' screens (node_bui.h), without hardware: NODE
 *        AXIS, LENGTH and its steps, ARC SCALE, AUTO OFF and DIM AFTER, the
 *        trailing edge's travel LENGTH x sin(angle), the 6 faces of
 *        CALIBRATE and their names, turned with the screen, and the rows'
 *        names and values.  Pure C, under the host suite (test_node_bui,
 *        test_node_bui_nav).
 *
 * CALIBRATE.  The 6 faces in the order SCREEN UP, SCREEN DOWN, USB-C UP,
 * USB-C DOWN, LEFT EDGE UP, RIGHT EDGE UP (naf_cal_face()); RIGHT EDGE UP
 * before LEFT EDGE UP where the board's screen reads with USB-C at the top
 * (naf_cal_edges()); TOP EDGE UP and BOTTOM EDGE UP for the two where the
 * screen is turned to landscape (naf_cal_turn()).  Each step takes the
 * same pose of the board in every turn.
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
    NAF_ZERO_WARMING,   /**< refused: the node warms up */
} naf_zero_t;

/** @brief Why CALIBRATE's face began again, shown 1s. */
typedef enum {
    NAF_WHY_NONE = 0,  /**< no begin-again to show */
    NAF_WHY_MOVED,     /**< the node moved: cal_why_mg names how far */
    NAF_WHY_GAP,       /**< no samples for 100ms */
    NAF_WHY_WARMING,   /**< the node warms up: no face is taken */
} naf_why_t;

/** @brief The ANGLE role's readings for the faces. */
typedef struct {
    bool     online;        /**< the QMI8658 is online */
    bool     have;          /**< a frame of the last 100ms holds */
    float    deg;           /**< the angle the screen shows, ° */
    float    q;             /**< the node axis's quality, g */
    bool     cal;           /**< a calibration is applied */
    bool     zeroed;        /**< the screen zero is set */
    bool     warming;       /**< the warm-up refuses ZERO: WARMING UP */
    bool     remote_cal;    /**< a central runs CALIBRATE
                                 (RCNODE_OP_CAL) */
    bool     warm_rated;    /**< warm holds */
    int8_t   warm;          /**< the temperature's rate, 0.1°C/min */
    uint16_t len_mm;        /**< LENGTH in force, mm: the linked panel's
                                 once it sent one, else the node's own; 0
                                 none */
    uint16_t cal_ms;        /**< CALIBRATE: the face held still so far */
    uint16_t cal_spread_mg; /**< CALIBRATE: its 40ms means' spread so
                                 far, mg */
    uint8_t  cal_why;       /**< CALIBRATE: naf_why_t of the last
                                 begin-again, for 1s */
    uint16_t cal_why_mg;    /**< CALIBRATE: the spread that began it
                                 again, mg */
    uint16_t cal_mg;        /**< CALIBRATE: the face taken, its |g|, mg */
} naf_live_t;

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

#ifdef __cplusplus
}
#endif
