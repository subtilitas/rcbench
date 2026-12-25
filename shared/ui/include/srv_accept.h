/**
 * @file
 * @brief When the panel asks the servo node for ACCEPT and for its rail
 *        packets: the screens that need the node's page tunnel, the gate
 *        an ACCEPT passes, and the screens that need the rail's set point.
 *
 * The node takes page tunnel reads and writes only on a link a card hold
 * accepted (an ARM or an ACCEPT); before that every tunnel job of the link
 * answers CLOSED.  The panel asks for the ACCEPT card itself where a
 * screen needs the tunnel:
 *
 * - OUTPUTS while the servo node is on and linked (its board switch and
 *   the node's bindings read through the tunnel);
 * - every SERVO function screen with SERVO's target on a node port: LIVE,
 *   SWEEP and RUDDER (their ARM checks the node's OUTPUTS and CHAN_CFG),
 *   TEST, LIMIT RUN and RUDDER AUTO, KST and HITEC;
 * - SERVO NODE's TEST and BUS tabs (START and READ ALL 9 check the node's
 *   pages);
 * - MOTOR's ESC wire and YGE programmers while open with the node on: the
 *   node ports they offer come from the node's pages read through the
 *   tunnel, so the need does not wait for a port to be picked.
 *
 * The rules (srv_accept_step()):
 *
 * - One ACCEPT for each time a screen comes to need it.  While the need
 *   stands no other goes, whether the card is held, refused or given up
 *   (PAIR_CARD_MS, 11000ms): leaving the screen and coming back asks again,
 *   and so does a person's ASK AGAIN (srv_accept_again()).
 * - A node that accepts a paired panel without its card (RCNODE_SF_RUN_FREE)
 *   takes this ACCEPT without a person there.  It is no answer to a STOP:
 *   while the node reads STOPPED none goes until the panel's own STOP, which
 *   bench_pair.h latches for it, was latched and reset by a person after it.
 *   PANEL LOST under a link that stands is latched and reset the same way.
 * - Not on a link that already holds a card, not while the pair holds or
 *   waits for anything (PAIR_IDLE only), not while the node reads other
 *   than SAFE, not while the local bench is ARMED or arming, not while the
 *   panel's STOP is latched.  A need that finds one of them waits for it
 *   to end.  An ACCEPT arms nothing.
 * - A link's end forgets the ask: the next link asks again.
 * - Only on a bonded link (srv_bond.h): a need that finds the stored key
 *   still being checked waits for the bond and asks once it stands; a
 *   bond that ends forgets the ask, so the next bond asks again; a bond
 *   that fails asks none.
 *
 * The rail packets (RCNODE_OP_SRV_PWREP) carry the set point the pair
 * checks an ARM that switches node power against, and the programmers'
 * voltage ask: they are asked while SERVO NODE is open, while a screen
 * needs the tunnel, and while SERVO's target is a node port
 * (srv_pwrep_need()).
 *
 * Pure C.  The frame task computes the needs; the control task steps the
 * ask.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "bench_pair.h"
#include "ui_screen.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What the frame task knows for the needs. */
typedef struct {
    ui_screen_id_t screen;  /**< the screen shown */
    bool           node_on; /**< the servo node is enabled and linked */
    unsigned       servo_k; /**< SERVO's target: 0 local, else NODE S1 to S9;
                                 on PLANE also a port that waits to go back as
                                 it was (servo_run_node_need()) */
    unsigned       esc_k;   /**< the ESC wire programmer's node port, 0 none */
    unsigned       yge_k;   /**< the YGE programmer's node port, 0 none */
    bool           esc_open; /**< MOTOR's ESC wire programmer is open */
    bool           yge_open; /**< MOTOR's YGE programmer is open */
    uint8_t        srvn_tab; /**< SERVO NODE's tab (srvn_tab_t) */
} srv_need_in_t;

/** @brief The ask, the control task's own. */
typedef struct {
    bool asked;   /**< an ACCEPT went for the need standing */
    bool stopped; /**< the panel's STOP stood at the last step */
    bool freed;   /**< a person reset it, and none stood since */
} srv_accept_t;

/**
 * @brief Whether the screen shown needs the node's page tunnel.
 * @param in The frame's view; NULL gives false.
 * @return true for OUTPUTS with the node on, a SERVO function screen on a
 *         node port, PLANE with a batch on one or a port to go back,
 *         SERVO NODE's TEST or BUS tab, MOTOR with the ESC wire
 *         or YGE programmer open or a node port of theirs picked.
 */
bool srv_accept_need(const srv_need_in_t *in);

/**
 * @brief Whether the node's rail packets are to be asked.
 * @param in        The frame's view; NULL gives false.
 * @param srvn_open SERVO NODE is open.
 * @return true while the node is on and SERVO NODE is open, a screen needs
 *         the tunnel, or SERVO's target is a node port.
 */
bool srv_pwrep_need(const srv_need_in_t *in, bool srvn_open);

/**
 * @brief Whether an ACCEPT may go now, the need left out: the node up on a
 *        bonded link with its IOmcu, its link holding no card, the node
 *        SAFE, the pair idle,
 *        the local bench neither ARMED nor arming, no STOP latched here and
 *        none in the node's last KEEPALIVE.
 * @param node      The node as the pair reads it.
 * @param local     The local bench.
 * @param pair_idle The pair is PAIR_IDLE.
 * @return true when it may; false for a NULL argument.
 */
bool srv_accept_due(const pair_node_t *node, const pair_local_t *local,
                    bool pair_idle);

/** @brief The ask at its start: nothing asked.  @param a NULL does nothing. */
void srv_accept_init(srv_accept_t *a);

/**
 * @brief A person asks for the card once more while the need stands (PLANE's
 *        ASK AGAIN): the next step that may asks again.
 * @param a The ask; NULL does nothing.
 */
void srv_accept_again(srv_accept_t *a);

/**
 * @brief One step of the ask, every control task pass.
 * @param a         The ask.
 * @param need      A screen needs the tunnel now (srv_accept_need()).
 * @param node      The node as the pair reads it.
 * @param local     The local bench.
 * @param pair_idle The pair is PAIR_IDLE.
 * @return true when an ACCEPT is to be asked now (bench_pair_accept()).
 */
bool srv_accept_step(srv_accept_t *a, bool need, const pair_node_t *node,
                     const pair_local_t *local, bool pair_idle);

#ifdef __cplusplus
}
#endif
