/**
 * @file
 * @brief The panel's security manager on NimBLE: the bond with the servo
 *        node.  LE Secure Connections only, bonding, MITM, IO capability
 *        DisplayYesNo (Numeric Comparison with the node), the keys in
 *        NimBLE's NVS store.  The other peripherals never start security.
 *
 * The host task's GAP events (ENC_CHANGE, PASSKEY_ACTION) go into a queue
 * of PANEL_BLE_SEC_QUEUE; the `blec` task takes them
 * (panel_ble_sec_get()) and runs the actions of shared/ui/include/node_link/srv_bond.h.
 *
 * A key stored or deleted is a write to the panel's flash, which stalls
 * both cores (flash_gate.h).  A pairing claims the store on a quiet bench
 * and holds it to its last write (panel_ble_sec_hold()); the control task
 * takes no ARM and no supply's ON meanwhile (panel_ble_sec_writing()).
 * Every other write of the host, whoever starts it, is refused while
 * flash_gate_open() does not hold.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "bleuart.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Security events waiting for `blec`. */
#define PANEL_BLE_SEC_QUEUE 8

/** @brief A security event's kind. */
typedef enum {
    PANEL_SEC_ENC = 1, /**< the encryption ended: status, bond */
    PANEL_SEC_NUM,     /**< the number to compare: num */
} panel_sec_kind_t;

/** @brief A security event. */
typedef struct {
    uint8_t  kind;   /**< panel_sec_kind_t */
    bool     bond;   /**< PANEL_SEC_ENC: encrypted, authenticated, bonded, 16-byte key */
    uint16_t conn;   /**< the connection */
    int      status; /**< PANEL_SEC_ENC: 0 or the host's error */
    uint32_t num;    /**< PANEL_SEC_NUM: the number */
} panel_sec_evt_t;

/** @brief Set the security manager up: after nimble_port_init(), before
 *         the host task starts. */
void panel_ble_sec_init(void);

/**
 * @brief A GAP event of the security manager, from the connections' GAP
 *        callback (panel_ble.c), in the host task.
 * @param ev NimBLE's event (struct ble_gap_event *).
 * @return The callback's value: for a repeat BLE_GAP_REPEAT_PAIRING_RETRY
 *         with the old key deleted, BLE_GAP_REPEAT_PAIRING_IGNORE with it
 *         kept; else 0.
 */
int panel_ble_sec_gap(void *ev);

/**
 * @brief Claim the key store, or let it go; `blec` task.  Set first, the
 *        bench read after it: an ARM or an ON the control task takes sees
 *        the claim, or the reader sees it coming (flash_gate_arm()).
 * @param on true to claim it.
 */
void panel_ble_sec_hold(bool on);

/**
 * @brief Whether the bench stands still for a write of the key store:
 *        flash_gate_open(), no ARM under way or standing on the servo node,
 *        which can ARM the bench beside it (panel_pair.h), and no
 *        programmer session held or starting, whose supply the IOmcu
 *        switches on (s_prog_open).  Any task but the control task.
 * @return true when the bench stands still for a write of the key store.
 */
bool panel_ble_sec_quiet(void);

/**
 * @brief Whether the key store is claimed or written now: no ARM and no
 *        supply's ON is taken.
 * @return true when the key store is claimed or written now.
 */
bool panel_ble_sec_writing(void);

/**
 * @brief The next security event.
 * @param out Receives it.
 * @return false when none waits.
 */
bool panel_ble_sec_get(panel_sec_evt_t *out);

/**
 * @brief Whether a key is stored for @p a.
 * @param a The peer's identity address.
 * @return true when one is.
 */
bool panel_ble_sec_has_key(const bleu_addr_t *a);

/**
 * @brief Start security on @p conn: encryption with a stored key, else a
 *        pairing.
 * @param conn The connection.
 * @return NimBLE's status.
 */
int panel_ble_sec_start(uint16_t conn);

/**
 * @brief Answer the number on @p conn.
 * @param conn The connection.
 * @param yes  The numbers match.
 * @return NimBLE's status.
 */
int panel_ble_sec_answer(uint16_t conn, bool yes);

/**
 * @brief Delete the keys of @p a; the link stays.
 * @param a The peer's identity address.
 */
void panel_ble_sec_forget(const bleu_addr_t *a);

/**
 * @brief Delete every key but @p keep's.
 * @param keep The peer whose keys stay.
 */
void panel_ble_sec_forget_others(const bleu_addr_t *keep);

#ifdef __cplusplus
}
#endif
