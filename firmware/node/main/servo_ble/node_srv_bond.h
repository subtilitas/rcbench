/**
 * @file
 * @brief The servo node's Bluetooth LE bond: which CONTROL writes a
 *        central may send by its link's security and APP MODE, and the
 *        pairing window the node's own screen opens.  Pure C, under the
 *        host suite (test_node_srv_bond); node_srv_bsec.c runs it on
 *        NimBLE's security manager.
 *
 * Pairing is LE Secure Connections with Numeric Comparison: both ends
 * show the same 6-digit number and the operator confirms it on both.  The
 * node takes a Pairing Request only while its window is open: a 2s hold
 * on PAIR on its BOND screen opens it for NBD_OPEN_MS.  Outside the
 * window nbd_sec_lvl() is 1, and NimBLE refuses every Pairing Request
 * before a key exists.  A link that was encrypted without MITM
 * protection or with a key under 16 bytes is no bond: the caller deletes
 * its keys and ends the link (NBD_R_DROP).
 *
 * A link is bonded (nbd_bonded()) when it is encrypted, authenticated,
 * bonded and its key has 16 bytes.  The CONTROL ops by class
 * (nbd_class()):
 *
 * | Class | Ops | Unbonded, APP MODE ON | Unbonded, APP MODE OFF | Bonded |
 * | --- | --- | --- | --- | --- |
 * | NBD_ALWAYS | SRV_KA, SRV_KAT, SRV_STOP, SRV_SAFE, SRV_POWER OFF, SRV_SOURCE OFF, SRV_PWREP, SRV_WINREP, SRV_TRIP report, LANG | yes | yes | yes |
 * | NBD_APP | SRV_ARM, SRV_POWER ON, SRV_SETMV, SRV_TRIP, SRV_PEAKS | yes | no | yes |
 * | NBD_PANEL | SRV_ACCEPT, SRV_SOURCE PASS or BENCH, SRV_CMD, SRV_TUN, SRV_THR, SRV_SUB, SRV_STALL, SRV_RUN, SRV_GRANT, SRV_WHO | no | no | yes |
 * | NBD_NONE | every other op | no | no | no |
 *
 * STOP and every write that only switches off pass from every central.
 * A refusal is ATT application error RCNODE_ATT_BOND (0x80).
 *
 * A central whose identity address has keys in the store gets a Security
 * Request at its connection (nbd_should_secure()): the link encrypts with
 * the stored key.  A failed encryption keeps the keys and leaves the link
 * unbonded.  A central that lost its key answers with a Pairing Request:
 * outside the window the node keeps the old keys and refuses it
 * (nbd_repeat()), inside it the old keys go and the pairing runs.
 *
 * The window:
 *
 * | State | Event | Next |
 * | --- | --- | --- |
 * | CLOSED, PAIRED, FAILED, FULL | 2s hold on PAIR | OPEN for NBD_OPEN_MS |
 * | OPEN | the number (BLE_SM_IOACT_NUMCMP) | COMPARE, for NBD_CMP_MS |
 * | OPEN | NBD_OPEN_MS | CLOSED |
 * | COMPARE | 2s hold on SAME NUMBER | WAIT: the node answers yes |
 * | COMPARE | a tap on NO, NBD_CMP_MS, the link's end | FAILED: the node answers no |
 * | WAIT | the encryption with a bond | PAIRED |
 * | WAIT | a failure, the link's end, NBD_CMP_MS | FAILED |
 * | any | the store is full | FULL |
 * | PAIRED, FAILED, FULL | NBD_NOTE_MS | CLOSED |
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "ncore_store.h"
#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief How long the pairing window stays open after its hold, ms. */
#define NBD_OPEN_MS 30000u
/** @brief How long the comparison waits for the operator, ms: the
 *         security manager's own limit is 30s. */
#define NBD_CMP_MS 30000u
/** @brief How long PAIRED, FAILED and FULL show, ms. */
#define NBD_NOTE_MS 3000u
/** @brief A bond's key size, bytes: the full 128 bits. */
#define NBD_KEY_BYTES 16u
/** @brief Bonds the node keeps (CONFIG_BT_NIMBLE_MAX_BONDS). */
#define NBD_BONDS_MAX 3u

/** @brief Who may send an op. */
typedef enum {
    NBD_ALWAYS = RCNODE_BOND_ALWAYS, /**< every central */
    NBD_APP = RCNODE_BOND_APP,       /**< a bonded central; an unbonded one while APP MODE is on */
    NBD_PANEL = RCNODE_BOND_PANEL,   /**< a bonded central only */
    NBD_NONE = RCNODE_BOND_NONE,     /**< nobody: not a servo op */
} nbd_class_t;

/** @brief A link's security as the host reports it. */
typedef struct {
    bool    encrypted;     /**< the link is encrypted */
    bool    authenticated; /**< its keys came from a MITM-protected pairing */
    bool    bonded;        /**< its keys are stored */
    uint8_t key_size;      /**< the key's size, bytes */
} nbd_sec_t;

/** @brief The window's state. */
typedef enum {
    NBD_P_CLOSED = 0, /**< no pairing taken */
    NBD_P_OPEN,       /**< a Pairing Request is taken */
    NBD_P_COMPARE,    /**< the number shows; the operator decides */
    NBD_P_WAIT,       /**< confirmed; the encryption ends it */
    NBD_P_PAIRED,     /**< a bond was made: the note */
    NBD_P_FAILED,     /**< the pairing failed: the note */
    NBD_P_FULL,       /**< the store holds NBD_BONDS_MAX: the note */
} nbd_pst_t;

/** @brief The answer the node gives to the number. */
typedef enum {
    NBD_ANS_NONE = 0, /**< none now */
    NBD_ANS_YES,      /**< the numbers match */
    NBD_ANS_NO,       /**< refuse the pairing */
} nbd_ans_t;

/** @brief What the caller does with a link after its encryption. */
typedef enum {
    NBD_R_KEEP = 0, /**< keep it */
    NBD_R_DROP,     /**< delete the peer's keys and end the link */
} nbd_res_t;

/** @brief The window. */
typedef struct {
    uint8_t  st;  /**< nbd_pst_t */
    uint32_t t;   /**< when the state began, ms */
    uint32_t num; /**< the number in COMPARE, 0 to 999,999 */
} nbd_pair_t;

/** @brief The link as the BOND screen names it. */
typedef enum {
    NODE_BOND_LINK_NONE = 0, /**< no central */
    NODE_BOND_LINK_OPEN,     /**< a central without a bond */
    NODE_BOND_LINK_BONDED,   /**< a bonded central */
} node_bond_link_t;

/** @brief How APP MODE stands to what the node has stored. */
typedef enum {
    NBD_APP_KEPT = 0, /**< as stored, or none stored */
    NBD_APP_UNREAD,   /**< the read failed at the start: OFF */
    NBD_APP_UNSAVED,  /**< the last switch is not stored yet: a restart may
                           bring the other mode */
} nbd_app_note_t;

/** @brief The waits between the writes of an APP MODE the store did not take,
 *         ms: the first, then twice the one before, up to the last.  The
 *         longest gives 24 writes a day, 8,760 a year, of 126 entries a page:
 *         70 page erases a year of the flash's 100,000. @{ */
#define NBD_APP_AGAIN_MS     10000u    /**< after the switch */
#define NBD_APP_AGAIN_MAX_MS 3600000u  /**< at most */
/** @} */

/** @brief An APP MODE on its way to the store. */
typedef struct {
    uint8_t  note;    /**< nbd_app_note_t */
    uint32_t wait_ms; /**< UNSAVED: the wait under way */
    uint32_t from_ms; /**< UNSAVED: since when */
} nbd_app_t;

/** @brief What the screen shows of the bond. */
typedef struct {
    uint8_t  st;       /**< nbd_pst_t */
    uint32_t num;      /**< the number in COMPARE */
    uint8_t  secs;     /**< the window's or the comparison's seconds left */
    uint8_t  bonds;    /**< bonds stored */
    uint8_t  link;     /**< node_bond_link_t */
    bool     app_mode; /**< APP MODE is on */
    uint8_t  app_note; /**< nbd_app_note_t */
} node_bond_view_t;

/**
 * @brief The class of a CONTROL op (rcnode_srv_bond_class()).
 * @param op  The op, RCNODE_OP_*.
 * @param arg SRV_POWER's on byte (1 ON), SRV_SOURCE's RCNODE_SSRC_*;
 *            ignored for every other op.
 * @return Its class.
 */
nbd_class_t nbd_class(uint8_t op, uint8_t arg);

/**
 * @brief Whether the node sends a Security Request on a new link: the
 *        central's identity address has keys in the store and the link is
 *        not yet encrypted.  A central that bonded and reconnects encrypts
 *        only when the peripheral asks or an attribute needs it, and no
 *        attribute of the node needs it: an unbonded central still reads.
 * @param stored    The store holds keys for the central's identity address
 *                  (ble_store_read_peer_sec()).
 * @param encrypted The link is already encrypted.
 * @return true when the node asks.
 */
bool nbd_should_secure(bool stored, bool encrypted);

/**
 * @brief Whether a link is a bond: encrypted, authenticated, bonded and
 *        a key of NBD_KEY_BYTES.
 * @param s The link's security; NULL is none.
 * @return true when a link is a bond.
 */
bool nbd_bonded(const nbd_sec_t *s);

/**
 * @brief Whether the node takes a CONTROL write.
 * @param op       The op.
 * @param arg      SRV_POWER's on byte, SRV_SOURCE's RCNODE_SSRC_*.
 * @param bonded   The link is a bond (nbd_bonded()).
 * @param app_mode APP MODE is on.
 * @return true when the node takes it.
 */
bool nbd_allows(uint8_t op, uint8_t arg, bool bonded, bool app_mode);

/**
 * @brief APP MODE at the start.  ON when none is stored; OFF, which an unbonded
 *        central only reads and stops with, when the store cannot be read or
 *        holds neither mode.
 * @param s    The store.
 * @param note Receives NBD_APP_UNREAD for such a read, else NBD_APP_KEPT.
 * @return true for ON.
 */
bool nbd_app_load(const ncore_store_t *s, uint8_t *note);

/**
 * @brief APP MODE switched: written at once.
 * @param a      The way to the store.
 * @param s      The store.
 * @param on     The mode switched to, in force already.
 * @param now_ms The clock, ms.
 * @return true when the store took it; else nbd_app_step() writes it again.
 */
bool nbd_app_switch(nbd_app_t *a, const ncore_store_t *s, bool on,
                    uint32_t now_ms);

/**
 * @brief The clock: a mode the store did not take is written again after each
 *        wait.  The mode in force is written and never changed.
 * @param a      The way to the store.
 * @param s      The store.
 * @param on     The mode in force.
 * @param quiet  Nothing is on: a flash write stalls the node, so a wait that
 *               ends while an output runs lasts until none does.
 * @param now_ms The clock, ms.
 * @return true at the write that the store took.
 */
bool nbd_app_step(nbd_app_t *a, const ncore_store_t *s, bool on, bool quiet,
                  uint32_t now_ms);

/**
 * @brief The window closed.
 * @param p The window.
 */
void nbd_init(nbd_pair_t *p);

/**
 * @brief The 2s hold on PAIR: the window opens, or opens again for its
 *        full time.  Refused while a comparison runs.
 * @param p      The window.
 * @param now_ms The clock, ms.
 * @return true when it opened.
 */
bool nbd_open(nbd_pair_t *p, uint32_t now_ms);

/**
 * @brief Whether a Pairing Request is taken now: OPEN, COMPARE or WAIT.
 * @param p The window.
 * @return true when a Pairing Request is taken now.
 */
bool nbd_takes(const nbd_pair_t *p);

/**
 * @brief The security level for NimBLE (ble_hs_cfg.sm_sec_lvl): 0 while a
 *        pairing is taken, 1 (every Pairing Request refused) otherwise.
 * @param p The window.
 * @return 0 or 1.
 */
uint8_t nbd_sec_lvl(const nbd_pair_t *p);

/**
 * @brief The number to compare arrived.
 * @param p      The window.
 * @param num    The number, 0 to 999,999.
 * @param now_ms The clock, ms.
 * @return NBD_ANS_NONE when it shows and the operator decides;
 *         NBD_ANS_NO when the window is not open.
 */
nbd_ans_t nbd_number(nbd_pair_t *p, uint32_t num, uint32_t now_ms);

/**
 * @brief The 2s hold on SAME NUMBER.
 * @param p      The window.
 * @param now_ms The clock, ms.
 * @return NBD_ANS_YES in COMPARE, else NBD_ANS_NONE.
 */
nbd_ans_t nbd_confirm(nbd_pair_t *p, uint32_t now_ms);

/**
 * @brief The tap on NO.
 * @param p      The window.
 * @param now_ms The clock, ms.
 * @return NBD_ANS_NO in COMPARE, else NBD_ANS_NONE.
 */
nbd_ans_t nbd_refuse(nbd_pair_t *p, uint32_t now_ms);

/**
 * @brief The clock: the window's, the comparison's and the notes' ends.
 * @param p      The window.
 * @param now_ms The clock, ms.
 * @return NBD_ANS_NO when the comparison ran out, else NBD_ANS_NONE.
 */
nbd_ans_t nbd_step(nbd_pair_t *p, uint32_t now_ms);

/**
 * @brief A link's encryption ended (NimBLE's ENC_CHANGE).
 * @param p      The window.
 * @param status 0 for success, else the host's error.
 * @param s      The link's security after it.
 * @param now_ms The clock, ms.
 * @return NBD_R_DROP for a link encrypted without a bond; NBD_R_KEEP
 *         otherwise.
 */
nbd_res_t nbd_result(nbd_pair_t *p, int status, const nbd_sec_t *s,
                     uint32_t now_ms);

/**
 * @brief The link ended: a comparison or a wait fails.
 * @param p      The window.
 * @param now_ms The clock, ms.
 */
void nbd_link_end(nbd_pair_t *p, uint32_t now_ms);

/**
 * @brief A pairing was refused because the store is full.
 * @param p      The window.
 * @param now_ms The clock, ms.
 */
void nbd_full(nbd_pair_t *p, uint32_t now_ms);

/**
 * @brief A central with a bond asks to pair again
 *        (BLE_GAP_EVENT_REPEAT_PAIRING).
 * @param p The window.
 * @return true: delete the old keys and retry (the window takes a
 *         pairing); false: keep them and refuse.
 */
bool nbd_repeat(const nbd_pair_t *p);

/**
 * @brief The seconds the window or the comparison has left, rounded up.
 * @param p      The window.
 * @param now_ms The clock, ms.
 * @return 0 to 30; 0 in the other states.
 */
uint8_t nbd_secs_left(const nbd_pair_t *p, uint32_t now_ms);

#ifdef __cplusplus
}
#endif
