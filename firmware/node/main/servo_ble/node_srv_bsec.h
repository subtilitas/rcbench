/**
 * @file
 * @brief The servo node's bond on NimBLE's security manager: its set-up,
 *        its GAP events, the CONTROL gate, APP MODE and the BOND screen's
 *        actions.  The rules are node_srv_bond.h's.
 *
 * LE Secure Connections only, bonding, MITM, IO capability DisplayYesNo:
 * with the panel's DisplayYesNo the method is Numeric Comparison.  Up to
 * NBD_BONDS_MAX bonds in NimBLE's NVS store; a full store refuses a new
 * pairing (no bond is pushed out).  APP MODE is kept in NVS (namespace
 * `srvbond`, key `app`): on when none is stored, off when it cannot be
 * read (nbd_app_load()).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "node_srv_bond.h"

/** @brief NimBLE's GAP event; host/ble_gap.h is not included here, so
 *         the display task compiles without NimBLE's headers. */
struct ble_gap_event;

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Set the security manager up and read APP MODE: after
 *         nc_ble_start(), before nc_ble_run(). */
void node_srv_bsec_start(void);

/**
 * @brief The security manager's GAP events (nc_ble_proto_t's security).
 * @param ev The event.
 * @return BLE_GAP_REPEAT_PAIRING_RETRY or _IGNORE for a repeat; else 0.
 */
int node_srv_bsec_gap(struct ble_gap_event *ev);

/**
 * @brief Whether the node takes a CONTROL write on @p conn.
 * @param conn  The connection.
 * @param op    The op.
 * @param arg   SRV_POWER's on byte, SRV_SOURCE's RCNODE_SSRC_*, else 0.
 * @return true when the node takes a CONTROL write on @p conn.
 */
bool node_srv_bsec_allows(uint16_t conn, uint8_t op, uint8_t arg);

/**
 * @brief Whether the link @p conn is a bond.
 * @param conn The connection.
 * @return true when the link @p conn is a bond.
 */
bool node_srv_bsec_bonded(uint16_t conn);

/**
 * @brief The identity address of the central on @p conn.
 * @param conn The connection.
 * @param addr Receives it, as NimBLE has it; left alone without the link.
 * @return true when the link stands.
 */
bool node_srv_bsec_peer(uint16_t conn, uint8_t addr[6]);

/**
 * @brief A central connected (nc_ble_proto_t's connected): with keys
 *        stored for its identity address (the controller resolves a
 *        private address with the stored IRK) the node sends a Security
 *        Request, so the link encrypts with the stored key.
 * @param conn The connection.
 */
void node_srv_bsec_connected(uint16_t conn);

/** @brief The link ended: a comparison under way fails. */
void node_srv_bsec_link_end(void);

/**
 * @brief The clock, each frame of the screen: the window's ends, the
 *        comparison's timeout, the security level, and the next write of an
 *        APP MODE that NVS did not take (nbd_app_step()).
 * @param now_ms The clock, ms.
 * @param quiet  The node is SAFE with its rail and ports off.
 */
void node_srv_bsec_step(uint32_t now_ms, bool quiet);

/**
 * @brief The bond for the screen.
 * @param out    Receives it.
 * @param now_ms The clock, ms.
 */
void node_srv_bsec_view(node_bond_view_t *out, uint32_t now_ms);

/** @brief PAIR's 2s hold: the window opens.  @param now_ms The clock, ms. */
void node_srv_bsec_pair(uint32_t now_ms);

/** @brief SAME NUMBER's 2s hold.  @param now_ms The clock, ms. */
void node_srv_bsec_confirm(uint32_t now_ms);

/** @brief NO's tap.  @param now_ms The clock, ms. */
void node_srv_bsec_refuse(uint32_t now_ms);

/** @brief FORGET ALL's 2s hold: every bond goes, the link ends. */
void node_srv_bsec_forget(void);

/**
 * @brief The bond flags for the link the servo frame goes on.
 * @param bonded   Receives whether the node counts the link as bonded;
 *                 false with no link.
 * @param app_mode Receives whether APP MODE is on.
 */
void node_srv_bsec_flags(bool *bonded, bool *app_mode);

/** @brief APP MODE's 2s hold: on becomes off and off on, kept; one that NVS
 *         does not take is in force and written again.
 *  @param now_ms The clock, ms. */
void node_srv_bsec_app_toggle(uint32_t now_ms);

#ifdef __cplusplus
}
#endif
