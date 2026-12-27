/**
 * @file
 * @brief The ANGLE SOURCE list of the SERVO function screens
 *        (servo_angle_pick.c): the AS5600, the IMUs the last scan found,
 *        SEARCH FOR IMU and NO IMU FOUND on the choice list over the left
 *        column, and what a pick sets.
 *
 * The screen's files call it: the READY rows and the SETTINGS list rows
 * that open it, the ANGLE row TEST's and LIMIT RUN's cards draw with
 * angle_pick_run_row(), the list's press and draw code
 * (servo_settings_panel.c, servo_settings_draw.c) and the frame step that
 * keeps it on the IMU's view.  The tests read its entries through the last three calls.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#include "gfx.h"
#include "servo_ready_int.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The list opened over the left column on a SAFE bench, as the
 *        SETTINGS list opens; refused with the reason as a notice while
 *        the bench is ARMED, asked to arm, sweeping or running, or a
 *        press is held.  With the IMU on, nothing bound, nothing scanned
 *        and no error, it starts a scan at once.
 */
void angle_pick_open(void);
/**
 * @brief Each frame: the entries rebuilt from the IMU's view while no
 *        finger is on the list, and the list closed when the bench leaves
 *        SAFE under it.
 */
void angle_pick_follow(void);
/**
 * @brief A pick of an entry the list does not refuse.
 * @param value The entry's value.
 */
void angle_pick_choose(int value);
/**
 * @brief A tap on a refused entry: `AS5600: OFF IN SETUP` opens SETUP >
 *        SENSORS on the AS5600 entry; any other names its line in the
 *        alert band.
 * @param k The entry.
 */
void angle_pick_refused(int k);
/**
 * @brief Whether entry @p k is the source in force: the AS5600, or with
 *        ANGLE SOURCE IMU the sensor bound.
 * @param k The entry.
 * @return true to draw it in the accent.
 */
bool angle_pick_current(int k);
/**
 * @brief The ANGLE row of TEST's and LIMIT RUN's READY cards: the source
 *        a run reads and whether it reads, never a refusal of the hold.  A
 *        tap opens the list (angle_pick_open()).
 * @param r     The row, cleared by the caller; its label, state, value and
 *              fix are set.
 * @param name  The source's name: "AS5600", "IMU X+".
 * @param reads Whether a run started now, or the run under way, reads
 *              angles from it.
 */
void angle_pick_run_row(rdy_row_t *r, const char *name, bool reads);
/**
 * @brief Entry @p k drawn on two lines when it names a sensor and its one
 *        line does not fit its button, a column of two: the name and the
 *        RSSI in 10 x 20 over the full address and its type in 8 x 16.
 * @param c       The canvas.
 * @param k       The entry.
 * @param fill    Its button's fill.
 * @param refused Whether it is refused: the text in the warning colour.
 * @param down    Whether a finger holds it.
 * @return true when drawn; false leaves it to the one-line button.
 */
bool angle_pick_draw_entry(gfx_canvas_t *c, int k, gfx_color_t fill,
                           bool refused, bool down);
/**
 * @brief Why RUDDER AUTO refuses the angle source: the IMU's AXIS Z, yaw,
 *        in 6-AXIS and in 9-AXIS alike; yaw does not follow the surface
 *        in either.
 * @return RA_IMU_YAW for AXIS Z; NULL for the
 *         AS5600, AXIS X or Y.
 */
const char *angle_pick_yaw_why(void);
/**
 * @brief The IMU YAW list over the left column, refused as the ANGLE
 *        SOURCE list is: `USE IMU AXIS X (ROLL)`, `USE IMU AXIS Y
 *        (PITCH)`; AXIS Z is not offered.
 */
void angle_fix_open(void);
/**
 * @brief A pick of the IMU YAW list: SET_IMU_AXIS to X or Y with the
 *        runs' axis (servo_screen_set_imu_axis()), saved.
 *        Nothing on a bench that is not SAFE.
 * @param value The entry's value.
 */
void angle_fix_choose(int value);
/* --- servo_angle_node.c: ANGLE SOURCE NODE ---------------------------- */

/**
 * @brief The node entries the ANGLE SOURCE list holds now: the bound node,
 *        the nodes of the last scan, NO NODE FOUND and SEARCH FOR NODE;
 *        none while ANGLE NODE is OFF.
 * @return Their count, which the IMU's entries leave room for.
 */
int angle_node_reserve(void);
/** @brief The node entries added to the list under construction. */
void angle_node_add(void);
/**
 * @brief Whether @p value is a node entry's.
 * @param value An entry's value.
 * @return true when @p value is a node entry's.
 */
bool angle_node_owns(int value);
/**
 * @brief A pick of a node entry: the bound node sets ANGLE SOURCE NODE; a
 *        node of the scan is bound first; SEARCH FOR NODE scans.
 * @param value The entry's value.
 * @return true when the list stays open (SEARCH FOR NODE, or a bind not
 *         taken, whose reason is in the alert band).
 */
bool angle_node_choose(int value);
/**
 * @brief A tap on a refused node entry: why, in the alert band.
 * @param value The entry's value.
 * @param label Its text.
 */
void angle_node_refused(int value, const char *label);
/**
 * @brief Whether node entry @p value is the source in force: with ANGLE
 *        SOURCE NODE the bound node.
 * @param value The entry's value.
 * @return true to draw it in the accent.
 */
bool angle_node_current(int value);
/**
 * @brief Whether the ANGLE SOURCE list can mend an ANGLE row that refuses
 *        for @p why: not a hinge too steep nor a node not calibrated, which
 *        are the node's own to mend.
 * @param why The row's reason.
 * @return true when it can.
 */
bool angle_fixable(const char *why);
/**
 * @brief The angle node's state on a READY row ANGLE with ANGLE SOURCE
 *        NODE: not linked, the hinge of NODE AXIS too steep, not
 *        calibrated, its cell low, the first that applies.
 * @param hard RUDDER AUTO's: not linked and not calibrated refuse too.
 * @param why  Receives the state's text, NULL for none; may be NULL.
 * @return RDY_BAD for a refusal of ARM + START, RDY_WARN for amber,
 *         RDY_OK for none and for another source.
 */
rdy_state_t angle_node_state(bool hard, const char **why);
/**
 * @brief The node's refusal of ARM + START for a function's gate.
 * @param hard As angle_node_state().
 * @return The text of a RDY_BAD state; NULL otherwise.
 */
const char *angle_node_hold_why(bool hard);
/**
 * @brief Row @p r of a READY card's ANGLE with the node's state laid over
 *        it: its state, the tag as its value, the text in why; nothing
 *        for RDY_OK.
 * @param r    The row; NULL does nothing.
 * @param hard As angle_node_state().
 */
void angle_node_row(rdy_row_t *r, bool hard);

/**
 * @brief The entries of the ANGLE SOURCE or the IMU YAW list, for the
 *        tests.
 * @return Their count while one shows, -1 while none does.
 */
int angle_pick_count(void);
/**
 * @brief Entry @p i's label, for the tests.
 * @param i       The entry.
 * @param refused Takes whether it is refused; may be NULL.
 * @return The label; "" past the last.
 */
const char *angle_pick_label(int i, bool *refused);
/**
 * @brief Entry @p i's button in the body, for the tests.
 * @param i The entry.
 * @return Its rectangle.
 */
gfx_rect_t angle_pick_rect(int i);

#ifdef __cplusplus
}
#endif
