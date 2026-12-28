/**
 * @file
 * @brief SETUP > WIRELESS' ANGLE NODE entry: ON/OFF, SCAN FOR NODE, the
 *        bound node, its name, the live angles about X and Y with their
 *        hinge quality q, the node's battery, its calibration, ZERO and
 *        CLEAR ZERO, and the node's state word on the entry's line.
 *
 * The panel hands the controller's view in each frame
 * (wireless_pane_set_ang()) and takes the rows' commands
 * (wireless_pane_take_ang()).  A scan tapped while ARMED is refused on the
 * band and queued not at all.  An angle row reads "--" without a frame of
 * the last 300ms, and "q 0.42g STEEP" for an axis whose RCNODE_ANF_STEEP_
 * flag says the hinge is too steep to read it (q under 0.50g).  ZERO takes
 * no tap without a current angle, CLEAR ZERO none while no zero is set.
 * wireless_pane.c calls the wireless_ang_ functions for its WL_ENTRY_ANG.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "ang_node.h"
#include "gfx.h"
#include "wireless_pane.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The entry's rows: ON/OFF, and while ON the scan, the bound node,
 *        the node's name, ANGLE X, ANGLE Y, the battery, the calibration,
 *        ZERO and CLEAR ZERO, then ANGLE SOURCE NODE's settings: NODE AXIS,
 *        NODE SIGN and, under ADVANCED, NODE FILTER, NODE SETTLING TIME and
 *        NODE PRECISION.
 * @param out The rows, NULL to count.  @param max Their room.
 * @return The count.
 */
int wireless_ang_rows(wl_row_t *out, int max);

/**
 * @brief Whether a setting is one of the entry's.
 * @param id The setting.
 * @return true for SET_ANODE_EN and SET_NOD_AXIS to SET_NOD_PREC.
 */
bool wireless_ang_owns(setting_id_t id);

/**
 * @brief The entry's state on the left list: OFF, or the node's word.
 * @param buf The text.  @param n Its size.  @param ink Receives its colour.
 * @return buf; "" for no buffer or no @p ink.
 */
const char *wireless_ang_state(char *buf, size_t n, gfx_color_t *ink);

/** @brief The entry's settings back to their defaults; the bind stays. */
void wireless_ang_reset(void);

/**
 * @brief The node's word for a view: OFF, STARTING, ... SENDING ANGLES.
 * @param v   The view, NULL reads as OFF.
 * @param buf The text.  @param n Its size.
 * @param ink Receives its colour, may be NULL.
 * @return buf; "" for no buffer.
 */
const char *wireless_pane_ang_word(const ang_view_t *v, char *buf, size_t n,
                                   gfx_color_t *ink);

/**
 * @brief The controller's view, each frame.  A change of what SETUP shows
 *        but the live values repaints SETUP; a change of the live values
 *        alone repaints their boxes (settings_screen_live()).  A refusal
 *        the controller counted since the last view says why on the band,
 *        as wln_alerts() orders it.
 * @param v The view, NULL clears it.
 */
void wireless_pane_set_ang(const ang_view_t *v);

/**
 * @brief The node as the panel last read it (wireless_pane_set_ang()), for
 *        the SERVO screens' ANGLE SOURCE NODE.
 * @return The view; never NULL.
 */
const ang_view_t *wireless_ang_view(void);

/**
 * @brief Whether the node warms up: its current frame carries
 *        RCNODE_ANF_WARMING.  ZERO is refused then.
 * @return true while it does; false without a current frame.
 */
bool wireless_ang_warming(void);

/**
 * @brief ZERO asked of the controller, as the entry's ZERO row asks it:
 *        the node's angles now as 0°, RCNODE_OP_ZERO to the node.
 * @return false, and nothing asked, without a current angle, while the
 *         node warms up (wireless_ang_warming()) or with the command
 *         queue full.
 */
bool wireless_ang_zero(void);

/**
 * @brief SCAN FOR NODE asked of the controller, as SEARCH asks it, for
 *        the ANGLE SOURCE list's SEARCH FOR NODE.
 * @return false, and nothing asked, while a scan runs or with the command
 *         queue full.
 */
bool wireless_ang_scan(void);

/**
 * @brief A bind of node @p i of the last scan asked of the controller, as
 *        SEARCH's BIND asks it, for the ANGLE SOURCE list's pick.
 * @param i The node's index in the view's found list.
 * @return false, and nothing asked, past the list, while a scan runs, or
 *         with the command queue full.
 */
bool wireless_ang_bind(uint8_t i);

/**
 * @brief The oldest command the rows queued.
 * @param out Receives it.
 * @return false when none waits.
 */
bool wireless_pane_take_ang(ang_cmd_t *out);

/** @brief SCAN FOR NODE; public for the tests. */
extern const ui_setlist_custom_t wireless_ang_scan_row;
/** @brief BOUND NODE. */
extern const ui_setlist_custom_t wireless_ang_bind_row;
/** @brief NODE NAME (node_cfg_link.h). */
extern const ui_setlist_custom_t wireless_ang_name_row;
/** @brief NODE ROLE: the role the node runs; a tap lists the roles its
 *         image runs (wireless_node.h). */
extern const ui_setlist_custom_t wireless_ang_role_row;
/** @brief ANGLE X: the angle about X from the zero and its q, live. */
extern const ui_setlist_custom_t wireless_ang_x_row;
/** @brief ANGLE Y, alike. */
extern const ui_setlist_custom_t wireless_ang_y_row;
/** @brief NODE BATTERY, a row that only shows. */
extern const ui_setlist_custom_t wireless_ang_bat_row;
/** @brief CALIBRATION: CALIBRATED or NOT CALIBRATED (RCNODE_ANF_UNCAL). */
extern const ui_setlist_custom_t wireless_ang_cal_row;
/** @brief WARM-UP: WAIT and the temperature's rate while the node warms
 *         up (RCNODE_ANF_WARMING), DONE after. */
extern const ui_setlist_custom_t wireless_ang_warm_row;
/** @brief ZERO: a tap takes the angles now as 0°; locked while the node
 *         warms up. */
extern const ui_setlist_custom_t wireless_ang_zero_row;
/** @brief CLEAR ZERO: a tap forgets the panel's zero. */
extern const ui_setlist_custom_t wireless_ang_unzero_row;

#ifdef __cplusplus
}
#endif
