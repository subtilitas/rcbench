/**
 * @file node_srv_rail.h
 * @brief The servo rail as the node's screen shows it: its state from the
 *        POWER page, why it is off or failed, and the words for a refused
 *        ON.  Pure C, under the host suite (test_node_srv_power).
 *
 * | Board | OFF | STARTING | ON | FAULT |
 * | --- | --- | --- | --- | --- |
 * | 3 | RAIL 0, TRIPPED 0 | the screen's RAIL ON under way (pw_rail_busy) | RAIL 1 | RAIL 0, TRIPPED set |
 * | 4 (4.44 or later) | STATE OFF | every other STATE | STATE RUN | STATE FAULT |
 *
 * Why: on board 4 REASON by name (link_pw_reason_name()), with the port
 * when the page names it: CRIT with TRIPPED's lowest CF bit, PORT NOT
 * FOUND with the lowest PORT_WANT bit the port check did not find (CHECK).
 * No other reason names a port on the page.  On board 3 TRIPPED in words
 * (link_pw_trip_text()).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "node_srv.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The rail's state. */
typedef enum {
    NSR_OFF = 0,   /**< off */
    NSR_STARTING,  /**< board 4's controller on its way to RUN */
    NSR_ON,        /**< on */
    NSR_FAULT,     /**< stopped by a failure */
} nsr_state_t;

/**
 * @brief Whether the page has board 4's registers 6 to 12.
 * @param v The view.
 * @return true for board 4 at protocol 4.44 or later.
 */
bool nsr_rsn9(const node_srv_view_t *v);

/**
 * @brief The rail's state.
 * @param v The view.
 * @return nsr_state_t.
 */
uint8_t nsr_state(const node_srv_view_t *v);

/**
 * @brief The port a board 4 REASON names on the page.
 * @param v The view.
 * @return 0 to 8, or -1 when the page names none.
 */
int nsr_reason_port(const node_srv_view_t *v);

/**
 * @brief Why the rail is off or failed: "PORT NOT FOUND S9", "CRIT S3",
 *        "GATE BLOCK"; board 3's TRIPPED words; "" for none.
 * @param v   The view.
 * @param buf Receives the text.
 * @param n   Its size, 32 or more.
 * @return The length.
 */
size_t nsr_why(const node_srv_view_t *v, char *buf, size_t n);

/** @brief A refused ON's words. */
typedef enum {
    NSR_N_NO_PANEL = 0,  /**< NO PANEL */
    NSR_N_STOP,          /**< STOP LATCHED */
    NSR_N_NO_IOMCU,      /**< NO IOMCU */
    NSR_N_OFF_OWED,      /**< OUTPUTS GOING OFF */
    NSR_N_NO_HEARTBEAT,  /**< NO HEARTBEAT: NOT_ARMED */
    NSR_N_LIMITS,        /**< LIMITS NOT SET: board 3's RAIL BUSY */
    NSR_N_BUSY,          /**< IOMCU BUSY: another BUSY */
    NSR_N_PORT,          /**< THROTTLE OR BEC ON S<k>: a port's BAD_VALUE */
    NSR_N_REASON,        /**< board 4's RAIL BAD_VALUE: REASON's name */
    NSR_N_BOARD,         /**< NOT ON THIS BOARD: another refusal */
    NSR_N_NO_ANSWER,     /**< NO ANSWER */
    NSR_N_RAIL_PORT,     /**< THROTTLE OR BEC ON A PORT: RAIL's BAD_VALUE without a REASON */
    NSR_N_NO_SUPPLY,     /**< NO PD MINI: board 3, SUPPLY off or silent */
    NSR_N_SUP_UNSET,     /**< PD MINI NOT SET: SET_MV or SET_MA 0 */
    NSR_N_SUP_UNSAVED,   /**< PD MINI NOT SAVED: SUPPLY's NOT_ARMED with the heartbeat running */
    NSR_N_SUP_REFUSED,   /**< PD MINI REFUSED ON: SUPPLY's BAD_VALUE */
    NSR_N_SUP_TIMEOUT,   /**< PD MINI NOT AT the set voltage: the wait ran out */
    NSR_N_SUP_OFF,       /**< PD MINI WENT OFF: during the wait */
    NSR_N_PORTS_OFF,     /**< S<k> OFF REFUSED: PORTS OFF: PORT_WANT 0 in its place */
    NSR_N_ALL_OFF,       /**< OFF REFUSED: ALL OFF: the all-off writes in its place */
    NSR_N_ON_BUSY,       /**< ON UNDER WAY: another ON on its way */
    NSR_N_COUNT,         /**< the count */
} nsr_note_t;

/**
 * @brief The note for the screen's last ON in the view.
 * @param v The view.
 * @return nsr_note_t, or -1 when it was taken.
 */
int nsr_note(const node_srv_view_t *v);

/**
 * @brief The text of a refused ON: "REFUSED: NO HEARTBEAT",
 *        "ABGELEHNT: KEIN PANEL", "REFUSED: PORT SWITCHES NOT FITTED"; of a
 *        refused OFF: "S3 OFF REFUSED: PORTS OFF", "OFF REFUSED: ALL OFF".
 * @param v    The view: the refusal's target, board 4's REASON.
 * @param lang RCNODE_LANG_*.
 * @param buf  Receives the text; "" when the ON was taken.
 * @param n    Its size, 48 or more.
 * @return The length.
 */
size_t nsr_note_text(const node_srv_view_t *v, uint8_t lang, char *buf, size_t n);

#ifdef __cplusplus
}
#endif
