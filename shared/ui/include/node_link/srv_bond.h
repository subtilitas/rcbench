/**
 * @file
 * @brief The panel's bond with the servo node: whether the link is
 *        bonded, and the pairing SETUP > WIRELESS > SERVO NODE runs.
 *        Pure C, under the host suite (test_srv_bond); the panel's glue
 *        (panel_srv.c, panel_ble_sec.c) runs its actions on NimBLE.
 *
 * LE Secure Connections with Numeric Comparison: the panel and the node
 * show the same 6-digit number, and the operator confirms on both.  The
 * node takes a pairing only while its own window is open
 * (firmware/node/main/servo_ble/node_srv_bond.h).
 *
 * | State | Event | Next, action |
 * | --- | --- | --- |
 * | NONE | a link, a key stored for the node | CHECKING, SECURE (encrypt with the key) |
 * | NONE | a link, no key | UNBONDED |
 * | CHECKING | encrypted as a bond | BONDED |
 * | CHECKING | a failure, or encrypted without a bond | LOST |
 * | UNBONDED, LOST, BONDED | PAIR NODE's 2s hold | PAIRING, FORGET (the node's old key), SECURE |
 * | PAIRING | the number | COMPARE |
 * | PAIRING | SRVB_CMP_MS | FAILED |
 * | COMPARE | SAME NUMBER's 2s hold | WAIT, YES |
 * | COMPARE | NOT SAME's tap, SRVB_CMP_MS | FAILED, NO |
 * | WAIT | encrypted as a bond | BONDED, FORGET_OTHERS |
 * | PAIRING, WAIT | a failure, SRVB_CMP_MS | FAILED |
 * | FAILED | SRVB_NOTE_MS | UNBONDED with a link, else NONE |
 * | any linked state | FORGET BOND's 2s hold (not in COMPARE or WAIT) | UNBONDED, FORGET |
 * | any | the link's end | NONE; a pairing under way FAILED first (its note) |
 *
 * A number that comes in any state but PAIRING is answered NO.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief How long the comparison and the pairing wait, ms: the security
 *         manager's 30s. */
#define SRVB_CMP_MS 30000u
/** @brief How long PAIRING FAILED shows, ms. */
#define SRVB_NOTE_MS 3000u

/** @brief Where the bond stands. */
typedef enum {
    SRVB_NONE = 0,  /**< no link */
    SRVB_UNBONDED,  /**< a link without a bond */
    SRVB_CHECKING,  /**< a link encrypting with the stored key */
    SRVB_BONDED,    /**< a bonded link */
    SRVB_LOST,      /**< the node refused the key: pair again */
    SRVB_PAIRING,   /**< pairing asked; the number has not come */
    SRVB_COMPARE,   /**< the number shows; the operator decides */
    SRVB_WAIT,      /**< confirmed; the encryption ends it */
    SRVB_FAILED,    /**< the pairing failed: the note */
} srvb_st_t;

/** @brief What the glue does on NimBLE, srvb_take()'s order. */
typedef enum {
    SRVB_ACT_NONE = 0,       /**< nothing */
    SRVB_ACT_FORGET,         /**< delete the node's keys (the link stays) */
    SRVB_ACT_SECURE,         /**< start security: encrypt with a key, else pair */
    SRVB_ACT_YES,            /**< answer the number: the same */
    SRVB_ACT_NO,             /**< answer the number: not the same */
    SRVB_ACT_FORGET_OTHERS,  /**< delete every key but the node's */
} srvb_act_t;

/** @brief The bond. */
typedef struct {
    uint8_t  st;      /**< srvb_st_t */
    uint32_t t;       /**< when the state began, ms */
    uint32_t num;     /**< the number in COMPARE, 0 to 999,999 */
    uint8_t  due;     /**< bits (1 << srvb_act_t) of the actions owed */
    bool     up;      /**< the link stands */
} srvb_t;

/** @brief No link, nothing owed.  @param b The bond. */
void srvb_init(srvb_t *b);

/**
 * @brief The link came up or went down.
 * @param b      The bond.
 * @param up     It came up.
 * @param key    A key is stored for the node (with up).
 * @param now_ms The clock, ms.
 */
void srvb_link(srvb_t *b, bool up, bool key, uint32_t now_ms);

/**
 * @brief The link's encryption ended (NimBLE's ENC_CHANGE).
 * @param b      The bond.
 * @param status 0 for success, else the host's error.
 * @param bond   The link reads encrypted, authenticated, bonded and a
 *               16-byte key.
 * @param now_ms The clock, ms.
 */
void srvb_enc(srvb_t *b, int status, bool bond, uint32_t now_ms);

/**
 * @brief The number to compare came.
 * @param b      The bond.
 * @param num    The number.
 * @param now_ms The clock, ms.
 */
void srvb_number(srvb_t *b, uint32_t num, uint32_t now_ms);

/**
 * @brief PAIR NODE's 2s hold.
 * @param b      The bond.
 * @param now_ms The clock, ms.
 * @return true when the pairing started: a link, no pairing under way.
 */
bool srvb_pair(srvb_t *b, uint32_t now_ms);

/**
 * @brief SAME NUMBER's 2s hold.
 * @param b      The bond.
 * @param now_ms The clock, ms.
 * @return true in COMPARE.
 */
bool srvb_confirm(srvb_t *b, uint32_t now_ms);

/**
 * @brief NOT SAME's tap.
 * @param b      The bond.
 * @param now_ms The clock, ms.
 * @return true in COMPARE.
 */
bool srvb_refuse(srvb_t *b, uint32_t now_ms);

/**
 * @brief FORGET BOND's 2s hold, or the node's UNBIND: the keys go.
 * @param b      The bond.
 * @param now_ms The clock, ms.
 * @return true when taken: not in COMPARE or WAIT.
 */
bool srvb_forget(srvb_t *b, uint32_t now_ms);

/**
 * @brief The clock: the comparison's, the pairing's and the note's ends.
 * @param b      The bond.
 * @param now_ms The clock, ms.
 */
void srvb_step(srvb_t *b, uint32_t now_ms);

/**
 * @brief The next action owed, taken.
 * @param b The bond.
 * @return It; SRVB_ACT_NONE when none is owed.
 */
srvb_act_t srvb_take(srvb_t *b);

/** @brief What became of a command of SETUP's bond rows. */
typedef enum {
    SRVB_ASK_TAKEN = 0, /**< taken */
    SRVB_ASK_REFUSED,   /**< the bond's state takes it not */
    SRVB_ASK_HELD,      /**< the node is not SAFE and off: its bond stays */
    SRVB_ASK_LIVE,      /**< the panel's flash may not be written now */
} srvb_ask_t;

/**
 * @brief Whether a command of SETUP writes the panel's key store, a write
 *        to its flash that stalls STOP and the supplies' trips
 *        (flash_gate.h): PAIR, FORGET and UNBIND.
 * @param kind srv_cmd_kind_t.
 * @return true for those three.
 */
bool srvb_writes_keys(uint8_t kind);

/**
 * @brief A command of SETUP's bond rows, or UNBIND, which is judged here and
 *        done by the caller.  SAME and NOT SAME belong to a
 *        pairing that holds the key store already (srvb_holds_keys()), so
 *        neither @p held nor @p quiet refuses them.
 * @param b      The bond.
 * @param kind   SRV_CMD_PAIR, _SAME, _NOT_SAME, _FORGET or _UNBIND.
 * @param held   The node is not SAFE and off (srv_node_bond_held()).
 * @param quiet  The key store may be written: the bench SAFE, no supply on
 *               and none of them coming.
 * @param now_ms The clock, ms.
 * @return What became of it; SRVB_ASK_REFUSED for another command.
 */
srvb_ask_t srvb_ask(srvb_t *b, uint8_t kind, bool held, bool quiet,
                    uint32_t now_ms);

/**
 * @brief Whether the bond holds the key store: a pairing runs, whose keys
 *        the host stores when the node answers, or a deletion is owed.  No
 *        ARM and no supply's ON is taken meanwhile.
 * @param b The bond.
 * @return true when the bond holds the key store.
 */
bool srvb_holds_keys(const srvb_t *b);

/**
 * @brief Whether the link is bonded: the panel's own writes may go.
 * @param b The bond.
 * @return true in BONDED.
 */
bool srvb_bonded(const srvb_t *b);

/**
 * @brief The seconds the comparison has left, rounded up.
 * @param b      The bond.
 * @param now_ms The clock, ms.
 * @return 0 to 30; 0 outside COMPARE.
 */
uint8_t srvb_secs_left(const srvb_t *b, uint32_t now_ms);

#ifdef __cplusplus
}
#endif
