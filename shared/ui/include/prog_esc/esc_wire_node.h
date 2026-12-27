/**
 * @file
 * @brief MOTOR & ESC > PROGRAM's ESC wire and YGE pages on a servo node
 *        port: the node ports their PORT row lists, the one chosen, its
 *        name, and why CONNECT on it is refused.
 *
 * The PORT row lists the local targets first, then `NODE S<k>` (`MODUL
 * S<k>`) for every node port the node half finds a target on
 * (rio_esc.h): a throttle output or a DShot programming port for ESC
 * wire, a programming port for YGE.  A pick of a node port is kept by
 * this module; a pick of a local target clears it.  A node port stays
 * chosen while the node is away, and its name then shows in the warning
 * colour.
 *
 * CONNECT on a node port is refused, with nothing sent, for the first
 * reason that holds: the node half's (esc_wire_node_set(): no tunnel, the
 * node's IOmcu not read, not board 4, no target on the pin, a BEC, the
 * STOP, the bench ARMED, the node not SAFE, another programmer on a node
 * port), then a SWITCHED supply at a voltage that switches the node's
 * other ports off (prog_node_ask_at()): board 4 feeds the session from the
 * rail, and a voltage other than its set point switches every other port
 * off until the session ends (rsn9_prog.h).  BY HAND, or the rail's own
 * set point, or the other ports off, lets it go.  A session that holds
 * the port is never refused here.
 *
 * State: the node half's judgment, set by the frame task, and the picks.
 * The UI task's alone.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "supply.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A PORT row's choice value for node port k: this plus k. */
#define ESC_WIRE_NODE_CHOICE 0x100

/** @brief The node half's judgment of one page, from its publication. */
typedef struct {
    uint8_t  why;   /**< rio_esc_why_t of an OPEN now */
    bool     held;  /**< the page's session holds a node port */
    uint16_t pins;  /**< node ports with a target, bit k - 1 for S<k> */
} esc_wire_node_judge_t;

/**
 * @brief Frame task: the node half's judgment of both pages and the node's
 *        board.
 * @param esc   ESC wire's.
 * @param yge   YGE's.
 * @param board The node IOmcu's board from its frame; 0 none.
 */
void esc_wire_node_set(const esc_wire_node_judge_t *esc,
                       const esc_wire_node_judge_t *yge, uint8_t board);

/**
 * @brief The node port a page names.
 * @param yge YGE's page, else ESC wire's.
 * @return 1 to 9; 0 for a local target.
 */
unsigned esc_wire_node_k(bool yge);

/**
 * @brief A page's pick: node port @p k, or a local target for 0.
 * @param yge YGE's page, else ESC wire's.
 * @param k   0 to 9; another value picks 0.
 */
void esc_wire_node_pick(bool yge, unsigned k);

/**
 * @brief The node ports a page's PORT row lists.
 * @param yge YGE's page, else ESC wire's.
 * @return Bit k - 1 for S<k>.
 */
uint16_t esc_wire_node_offered(bool yge);

/**
 * @brief Whether a page's session holds a node port.
 * @param yge YGE's page, else ESC wire's.
 * @return true when a page's session holds a node port.
 */
bool esc_wire_node_held(bool yge);

/**
 * @brief Node port @p k's compact name, `NODE S3` (`MODUL S3`).
 * @param k    1 to 9.
 * @param out  Receives it; "" for another @p k.
 * @param size Its size.
 * @return out.
 */
const char *esc_wire_node_name(unsigned k, char *out, size_t size);

/**
 * @brief Why CONNECT on a page's node port is refused, the supply left
 *        out.
 * @param yge YGE's page, else ESC wire's.
 * @return The line, valid until the next call; NULL while it is taken,
 *         for a local target, and while the page's session holds the port.
 */
const char *esc_wire_node_why(bool yge);

/**
 * @brief Why CONNECT on a page's node port is refused, the supply
 *        included: esc_wire_node_why(), then a SWITCHED supply at @p mv
 *        that switches other node ports off.
 * @param yge      YGE's page, else ESC wire's.
 * @param switched The supply is SWITCHED, not BY HAND.
 * @param mv       Its voltage, mV.
 * @return As esc_wire_node_why().
 */
const char *esc_wire_node_refusal(bool yge, bool switched, uint16_t mv);

/**
 * @brief The supply limits a page's VOLTAGE and CURRENT LIMIT rows take:
 *        the SUPPLY screen's (supply_screen_caps()) for a local target; for
 *        a node port the node rail's set point range, LINK_PW_MV_MIN to
 *        LINK_PW_MV_MAX (0.80V to 8.40V), and the current limit's own range
 *        (the rail applies no current limit of the panel).
 * @param yge YGE's page, else ESC wire's.
 * @return The limits.
 */
supply_caps_t esc_wire_node_caps(bool yge);

/**
 * @brief The model's upper limits for a page (prog_slot_limits()):
 *        the SUPPLY screen's for a local target; for a node port
 *        LINK_PW_MV_MAX and no current limit.
 * @param yge YGE's page, else ESC wire's.
 * @param mv  Receives the voltage, mV; 0 none.
 * @param ma  Receives the current limit, mA; 0 none.
 */
void esc_wire_node_limits(bool yge, uint16_t *mv, uint16_t *ma);

/**
 * @brief A page's session values the operator has not typed: the SUPPLY
 *        screen's set point on a local target; on a node port the values
 *        held, kept inside the node rail's range (esc_wire_node_caps()).
 *        A node port runs from the node's rail: SUPPLY does not move it.
 * @param yge YGE's page, else ESC wire's.
 * @param mv  In: the session's voltage, mV.  Out: the value to show.
 * @param ma  In: its current limit, mA.  Out: the value to show.
 */
void esc_wire_node_untyped(bool yge, uint16_t *mv, uint16_t *ma);

/**
 * @brief The PORT row's text for a page's node port: its name, or with
 *        none picked nothing.
 * @param yge  YGE's page, else ESC wire's.
 * @param out  Receives `NODE S3`.
 * @param size Its size.
 * @param warn Receives true while CONNECT on it is refused.
 * @return true when a node port is picked and @p out holds its name.
 */
bool esc_wire_node_target_text(bool yge, char *out, size_t size, bool *warn);

#ifdef __cplusplus
}
#endif
