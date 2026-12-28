/**
 * @file
 * @brief What the SERVO NODE screen reads from the servo node's view
 *        (srv_node.h): the node's state, the rail's, each channel's, the
 *        gates of the screen's controls with their reasons, and the texts
 *        of the node's refusals.  Pure C, under the host suite
 *        (test_srvn_model).
 *
 * Freshness: a channel's figures show while the stream's last window
 * packet is younger than SRV_WIN_STALE_MS (300ms, srvn_win()); else every
 * figure reads "--".  The pass counts (RCNODE_T_SRV_PASS, every 500ms)
 * show while the last is younger than SRVN_PASS_STALE_MS.  The rail's
 * page (RCNODE_T_SRV_PW) and the node's frame each count for SRV_STALE_MS
 * (500ms).
 *
 * A gate names why a control takes no press now (srvn_why_t); the
 * screen draws the control grey and a tap on it shows the reason as a
 * notice.  The node judges each request again (node_srv_win.h); its
 * refusals come back in the window packet's op fields and in the rail
 * packet (srvn_op_text(), srvn_pw_text()).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gfx.h"
#include "srv_node.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The pass counts older than this read "--", ms: 3 packets. */
#define SRVN_PASS_STALE_MS 1500u
/** @brief A port's critical limit by default, and its highest, mA. */
#define SRVN_CRIT_MA 4000
/** @brief A set point step of the keys, mV. */
#define SRVN_MV_STEP 100u
/** @brief A written set point stands over the node's read-back this long
 *         at most, ms. */
#define SRVN_MV_PEND_MS 1500u
/** @brief After an OFF pressed on the node no hold of the panel begins for this
 *         long, ms: NSG_OFF_MS of node_srv_grant.h less the 2000ms hold. */
#define SRVN_OFF_HOLD_MS 500u

/** @brief The rail as the screen shows it. */
typedef enum {
    SRVN_RAIL_OFF = 0,   /**< off, nothing asked */
    SRVN_RAIL_STARTING,  /**< a start or the start-up tests run */
    SRVN_RAIL_ON,        /**< at its set point */
    SRVN_RAIL_FAULT,     /**< stopped with a reason or a trip */
} srvn_rail_t;

/** @brief Why a control takes no press now. */
typedef enum {
    SRVN_WHY_OK = 0,     /**< it takes one */
    SRVN_WHY_NO_NODE,    /**< no node bound, or SERVO NODE OFF */
    SRVN_WHY_NO_STATE,   /**< no current frame of the node */
    SRVN_WHY_NO_STREAM,  /**< the node sends no channels (built before) */
    SRVN_WHY_STOPPED,    /**< the panel stands stopped */
    SRVN_WHY_ARM_FIRST,  /**< no ARM held on the node on this link */
    SRVN_WHY_ARMED,      /**< a source changes while SAFE only */
    SRVN_WHY_NO_SWITCH,  /**< the port has no switch */
    SRVN_WHY_BEC,        /**< the port has its own source (BEC) */
    SRVN_WHY_NO_SET,     /**< the set point is not read yet */
    SRVN_WHY_RANGE,      /**< the set point is at its end */
    SRVN_WHY_NONE_ACTIVE, /**< no active port to switch on */
    SRVN_WHY_USER_LOGS,  /**< START LOG while USER LOGS is off */
    SRVN_WHY_NO_LOG,     /**< GRAPH with no log written */
    SRVN_WHY_TEST,       /**< START LOG while TEST runs: its NTEST files hold it */
    SRVN_WHY_NO_LINK,    /**< an OFF with no link to the node: it cannot go */
    SRVN_WHY_OFF_LATE,   /**< the node has not taken an OFF (srv_node_off_late()) */
} srvn_why_t;

/**
 * @brief Whether port @p k has voltage on it: its switch on, not tripped, and
 *        the rail on.  Its word is red and takes a bolt.
 * @param v The view; NULL reads as none.
 * @param k The port, 0 for S1.
 * @return true while it has.
 */
bool srvn_port_live(const srv_view_t *v, unsigned k);

/**
 * @brief Port @p k's power tag, as CHANNELS and OUTPUTS' node grid show
 *        it: CRIT and the port's critical limit, CRIT 4.0A by default
 *        (UI_DANGER), after a trip, ON (UI_DANGER with the rail on, else
 *        UI_TEXT: srvn_port_live()), NO SWITCH
 *        (dim) without a switch fitted, BEC (UI_WARN) where the port check
 *        found one, else PWR OFF (UI_WARN); `--` (dim) without a current
 *        frame.
 * @param v   The view; NULL reads as none.
 * @param k   The port, 0 for S1.
 * @param ink Receives the colour; may be NULL.
 * @return The tag, in the language in force.
 */
const char *srvn_port_tag(const srv_view_t *v, unsigned k, gfx_color_t *ink);

/**
 * @brief Whether the node is linked with a current frame.
 * @param v The view; NULL is not.
 * @return true while it is.
 */
bool srvn_up(const srv_view_t *v);

/**
 * @brief Whether an OFF reaches the node: linked with its INFO read, with or
 *        without a current frame.
 * @param v The view; NULL is not.
 * @return true while it does.
 */
bool srvn_takes_off(const srv_view_t *v);

/**
 * @brief Why an OFF cannot go to the node now.
 * @param v The view.
 * @return SRVN_WHY_OK while srvn_takes_off(); no node, no state (linked,
 *         INFO not read or not a servo node's) or no link.
 */
srvn_why_t srvn_off_why(const srv_view_t *v);

/**
 * @brief Whether the node stands STOPPED by a STOP that is not this panel's:
 *        pressed there, or its stall stop.
 * @param v The view; NULL is not.
 * @return true while a current frame reads STOPPED without the STOP flag of
 *         the panel's KEEPALIVE.
 */
bool srvn_stopped_there(const srv_view_t *v);

/**
 * @brief Whether the channels' figures are current: srvn_up() and a
 *        window packet within SRV_WIN_STALE_MS.
 * @param v The view; NULL is not.
 * @return true while they are.
 */
bool srvn_win(const srv_view_t *v);

/**
 * @brief Whether the pass counts are current.
 * @param v      The view; NULL is not.
 * @param now_ms The clock, ms.
 * @return true while srvn_win() and the last pass packet is younger than
 *         SRVN_PASS_STALE_MS.
 */
bool srvn_pass(const srv_view_t *v, uint32_t now_ms);

/**
 * @brief Whether the node's frame shows it ARMED or arming.
 * @param v The view; NULL is not.
 * @return true for ARM WAIT, ARM WRITE and ARMED of a current frame.
 */
bool srvn_armed(const srv_view_t *v);

/**
 * @brief Whether the node's ARM card waits for its 2s hold.
 * @param v The view; NULL is not.
 * @return true for ARM ASK of a current frame.
 */
bool srvn_asking(const srv_view_t *v);

/**
 * @brief The rail's state.
 * @param v The view; NULL reads OFF.
 * @return The state: board 4's STATE from the rail packet where it came,
 *         else the frame's RAIL, the node's RAIL ON under way and TRIPPED.
 */
srvn_rail_t srvn_rail(const srv_view_t *v);

/**
 * @brief The rail's set point.
 * @param v The view; NULL reads 0.
 * @return mV from a current rail packet; 0 while not read.
 */
uint16_t srvn_set_mv(const srv_view_t *v);

/**
 * @brief Channel @p k's source.
 * @param v The view.  @param k The channel, 0 to 8.
 * @return RCNODE_SSRC_*; 0xFF while not known (no current window with
 *         PASS).
 */
uint8_t srvn_src(const srv_view_t *v, unsigned k);

/**
 * @brief The ports with power: POWER's PORT_ON, and every port without a
 *        switch while the rail is on (it follows the rail).
 * @param v The view; NULL reads 0.
 * @return Bit k port k.
 */
uint16_t srvn_powered(const srv_view_t *v);

/**
 * @brief The ports whose switch a HOLD 2s: ACTIVE PORTS ON asks for: active
 *        by the IOmcu's rule, with a switch, without a BEC, off now.
 * @param v The view; NULL reads 0.
 * @return Bit k port k.
 */
uint16_t srvn_active_off(const srv_view_t *v);

/**
 * @brief Why an ON (the rail, a port, a raise of the set point) takes no
 *        hold now.
 * @param v The view.
 * @return SRVN_WHY_OK or the first reason.
 */
srvn_why_t srvn_on_why(const srv_view_t *v);

/**
 * @brief Why port @p k's ON takes no hold now: srvn_on_why(), then no
 *        switch, then a BEC.
 * @param v The view.  @param k The port, 0 to 8.
 * @return SRVN_WHY_OK or the first reason.
 */
srvn_why_t srvn_port_why(const srv_view_t *v, unsigned k);

/**
 * @brief Why a source change takes no tap now.
 * @param v The view.
 * @return SRVN_WHY_OK or the first reason: no node, no state, no stream,
 *         stopped, ARMED.  OFF takes the same gate: the list opens while
 *         SAFE only.
 */
srvn_why_t srvn_src_why(const srv_view_t *v);

/**
 * @brief Why PASS or BENCH for channels takes no tap now: srvn_src_why(),
 *        then a SOURCE OFF of one of them that is late.
 * @param v    The view.
 * @param mask The channels, bit k channel k.
 * @return SRVN_WHY_OK or the first reason.
 */
srvn_why_t srvn_src_on_why(const srv_view_t *v, uint16_t mask);

/**
 * @brief Why the footer's ARM takes no hold now.
 * @param v The view.
 * @return SRVN_WHY_OK, or no node, no state, stopped.
 */
srvn_why_t srvn_arm_why(const srv_view_t *v);

/**
 * @brief A gate's reason in words, in the language showing.
 * @param why The reason.
 * @param k   The port it names, 0 to 8, where it names one.
 * @param v   The view, for a BEC's voltage; may be NULL.
 * @param buf Receives the words.  @param n Its size.
 * @return buf; "" for SRVN_WHY_OK.
 */
const char *srvn_why_text(srvn_why_t why, unsigned k, const srv_view_t *v,
                          char *buf, size_t n);

/**
 * @brief The last channel operation's refusal (SETMV, SOURCE, PEAKS, CMD)
 *        in words: SERVO NODE REFUSED, the operation and the reason.
 * @param w   The window packet.
 * @param buf Receives the words.  @param n Its size.
 * @return The length; 0 for an operation taken or none.
 */
size_t srvn_op_text(const rcnode_srv_win_t *w, char *buf, size_t n);

/**
 * @brief The last ON's end, or a refused OFF, of the rail packet in words.
 * @param p   The rail packet.
 * @param buf Receives the words.  @param n Its size.
 * @return The length; 0 for an ON taken or none.
 */
size_t srvn_pw_text(const rcnode_srv_pw_t *p, char *buf, size_t n);

/**
 * @brief Why the rail stopped: board 4's REASON with the port it names
 *        (CRIT S4), else the TRIPPED words.
 * @param v   The view.
 * @param buf Receives the words.  @param n Its size, 32 or more.
 * @return The length; 0 with no reason.
 */
size_t srvn_fault_text(const srv_view_t *v, char *buf, size_t n);

/**
 * @brief Channels as ranges: S1-S3,S5.
 * @param mask Bit k channel k.
 * @param buf  Receives the text.  @param n Its size.
 * @return buf; "" for no channel.
 */
const char *srvn_ranges(uint16_t mask, char *buf, size_t n);

/**
 * @brief The footer's line: the node's live outputs (red while ARMED),
 *        else the rail and its ports (amber), else no output live (dim).
 * @param v   The view.
 * @param buf Receives the line.  @param n Its size.
 * @param ink Receives its colour; may be NULL.
 * @return buf.
 */
const char *srvn_live_text(const srv_view_t *v, char *buf, size_t n,
                           gfx_color_t *ink);

/**
 * @brief Volts: 6.02V.  @param mv mV.  @param buf The text.  @param n Its
 *        size.  @return buf.
 */
const char *srvn_fmt_v(uint32_t mv, char *buf, size_t n);

/**
 * @brief Amperes: 0.21A, -0.01A.  @param ma mA.  @param buf The text.
 *        @param n Its size.  @return buf.
 */
const char *srvn_fmt_a(int32_t ma, char *buf, size_t n);

/**
 * @brief Port @p k's critical limit as the node last reported it
 *        (RCNODE_T_SRV_LIM, POWER CRIT_MA), else SRVN_CRIT_MA, the default.
 * @param v The view.  @param k The port, 0 to 8.
 * @return mA, RCNODE_TRIP_MA_MIN to SRVN_CRIT_MA.
 */
int32_t srvn_crit_ma(const srv_view_t *v, unsigned k);

/**
 * @brief Whether every port's critical limit is the same, srvn_crit_ma().
 * @param v The view.
 * @return true when every port's critical limit is the same, srvn_crit_ma().
 */
bool srvn_crit_same(const srv_view_t *v);

/**
 * @brief The rail controller's STATE as a word: OFF, ACK, RAMP, F7, F8,
 *        F9A, F9B, PORTS, RUN, HOLD, FAULT.
 * @param state STATE.
 * @return The word; "--" for RCNODE_SPS_NONE and any other value.
 */
const char *srvn_state_name(uint8_t state);

#ifdef __cplusplus
}
#endif
