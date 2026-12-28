/**
 * @file
 * @brief SETUP > WIRELESS' SERVO NODE entry: ON/OFF, SCAN FOR NODE, the
 *        bound node, and the node as its frames show it: its view of the
 *        panel and its heartbeat, the IOmcu behind it (board 3, the
 *        Core2350B, or board 4, the rsn9 carrier), SAFE or ARMED, the rail
 *        and its voltage, the input, the ports switched on and the IOmcu's
 *        faults; ARM NODE (a 2s hold) and SAFE NODE.
 *
 * The panel hands the controller's view in each frame
 * (wireless_pane_set_srv()) and takes the rows' commands
 * (wireless_pane_take_srv()).  Every live row reads "--" without a frame of
 * the last 500ms.  The entry's word on the left list names what is live
 * first: ARMED in the danger colour, then RAIL ON and PORTS ON in the
 * warning colour, then the node's view of the panel.  ARM NODE takes no
 * hold without a current frame or while the panel stands stopped; an ARM
 * the controller refused says why on the band.  wireless_pane.c calls the
 * wireless_srv_ functions for its WL_ENTRY_SRV.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "gfx.h"
#include "srv_node.h"
#include "wireless_pane.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The entry's rows: ON/OFF, and while ON the scan, the bound node,
 *        NODE LINK, IOMCU, NODE STATE, RAIL, INPUT, PORTS ON, FAULTS, ARM
 *        NODE and SAFE NODE.
 * @param out The rows, NULL to count.  @param max Their room.
 * @return The count.
 */
int wireless_srv_rows(wl_row_t *out, int max);

/**
 * @brief Whether a setting is one of the entry's.
 * @param id The setting.
 * @return true for SET_SNODE_EN.
 */
bool wireless_srv_owns(setting_id_t id);

/**
 * @brief The entry's state on the left list: OFF, or the node's word.
 * @param buf The text.  @param n Its size.  @param ink Receives its colour.
 * @return buf; "" for no buffer or no @p ink.
 */
const char *wireless_srv_state(char *buf, size_t n, gfx_color_t *ink);

/**
 * @brief Whether wireless_srv_state()'s words say that an output is on.
 * @return true while the node is armed or its rail is on
 */
bool wireless_srv_state_on(void);

/** @brief The entry's settings back to their defaults; the bind stays. */
void wireless_srv_reset(void);

/**
 * @brief The node's word for a view: OFF, the link's states, then, with a
 *        current frame, ARMED, RAIL STARTING, RAIL ON, PORTS ON, or the
 *        node's view of the panel (LINKED, STANDALONE, PANEL LOST, STOP).
 * @param v   The view, NULL reads as OFF.
 * @param buf The text.  @param n Its size.
 * @param ink Receives its colour, may be NULL.
 * @return buf; "" for no buffer.
 */
const char *wireless_pane_srv_word(const srv_view_t *v, char *buf, size_t n,
                                   gfx_color_t *ink);

/**
 * @brief Whether wireless_pane_srv_word() says that an output is on.
 * @param v The view, NULL reads as OFF.
 * @return true while the node is armed or its rail is on
 */
bool wireless_srv_word_on(const srv_view_t *v);

/**
 * @brief The controller's view, each frame.  A change of what SETUP shows
 *        repaints it; an ARM refused since the last view says why on the
 *        band.
 * @param v The view, NULL clears it.
 */
void wireless_pane_set_srv(const srv_view_t *v);

/**
 * @brief The next command of the entry's rows for the controller.
 * @param out Receives it.
 * @return false with none queued.
 */
bool wireless_pane_take_srv(srv_cmd_t *out);

/**
 * @brief Why the bond stays: the node is not SAFE, or its rail or a port is
 *        on, by its last frame however old (srv_node_bond_held()).  Without
 *        the bond no command of the panel reaches the node.
 * @return The reason; NULL when the bond may go.
 */
const char *wireless_srv_bond_locked(void);

/**
 * @brief The node as the panel last read it (wireless_pane_set_srv()).
 * @return The view; never NULL.
 */
const srv_view_t *wireless_srv_view(void);

/** @brief The entry's rows, for the help pages and the tests. @{ */
extern const ui_setlist_custom_t wireless_srv_scan_row;  /**< SCAN FOR NODE */
extern const ui_setlist_custom_t wireless_srv_bind_row;  /**< BOUND NODE */
extern const ui_setlist_custom_t wireless_srv_link_row;  /**< NODE LINK */
extern const ui_setlist_custom_t wireless_srv_iomcu_row; /**< IOMCU */
extern const ui_setlist_custom_t wireless_srv_state_row; /**< NODE STATE */
extern const ui_setlist_custom_t wireless_srv_rail_row;  /**< RAIL */
extern const ui_setlist_custom_t wireless_srv_vin_row;   /**< INPUT */
extern const ui_setlist_custom_t wireless_srv_ports_row; /**< PORTS ON */
extern const ui_setlist_custom_t wireless_srv_faults_row; /**< FAULTS */
extern const ui_setlist_custom_t wireless_srv_arm_row;   /**< ARM NODE */
extern const ui_setlist_custom_t wireless_srv_bond_row;  /**< BOND */
extern const ui_setlist_custom_t wireless_srv_pair_row;  /**< PAIR NODE, SAME NUMBER in a comparison */
extern const ui_setlist_custom_t wireless_srv_not_same_row; /**< NOT THE SAME NUMBER, in a comparison only */
extern const ui_setlist_custom_t wireless_srv_forget_row; /**< FORGET BOND */
extern const ui_setlist_custom_t wireless_srv_safe_row;  /**< SAFE NODE */
/** @} */

#ifdef __cplusplus
}
#endif
