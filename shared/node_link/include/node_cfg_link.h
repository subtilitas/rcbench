/**
 * @file
 * @brief A node's own settings over the link, on the panel: the ask for
 *        RCNODE_T_CONFIG, the packets taken, the NAME, I228, RANGE, FRONT
 *        and ROLE writes, and the ask for a power node's voltage factor and
 *        current direction (RCNODE_T_PWR_FRONT).
 *        The power node's controller (pnode_ctl.h) and the balance node's
 *        (bal_ctl.h) each run one beside their central.  Pure C, under the
 *        host suite (test_wireless_pnode_cfg).
 *
 * After INFO is taken on each link, CONTROL gets RCNODE_OP_CONFIG.  A node
 * built before CONFIG refuses it (ATT error 0x13): the settings are not
 * known on that link (NCL_NONE), and the controller works as it does for
 * such a node.  A node that takes it sends RCNODE_T_CONFIG on STREAM.  When
 * none comes within NCL_WAIT_MS (2000ms) of the write's answer, CONFIG is
 * asked once more (NCL_ASKS asks in all); without a CONFIG NCL_WAIT_MS
 * after the last, the link counts as NCL_NONE (an MTU under 33, say).  A
 * later CONFIG, which the node sends after each change, is taken in any
 * state and counted (taken), so the controller decides the shunt again.
 *
 * NAME, I228, RANGE and ROLE are written only with the settings known
 * (NCL_HAVE), RANGE only to a node whose CONFIG sets RCNODE_CF_RANGE, ROLE
 * only to a node whose CONFIG names its image kind and only a role that
 * image runs (devimg_node_roles()); never
 * while the bench is ARMED or a switch to ARMED waits, one write at a
 * time, each after any write the controller owes first.  A write the node
 * refuses is counted for the band (refused), and so is a request refused
 * here (req_no, with its reason in req_why).  A NAME, I228, RANGE or ROLE
 * that waits, or a NAME or I228 in flight, when the link drops is not sent again on the next link: it
 * is counted for the band (dropped).  The three counts last across links.
 * The node answers a change with CONFIG, and a ROLE with a restart about
 * 200ms after its write's answer.
 *
 * FRONT, a power node alone (RCNODE_CF_SHUNT): once CONFIG came and while
 * SAFE, CONTROL gets RCNODE_OP_FRONT as a read, asked and awaited as CONFIG
 * is.  A node built before it refuses (ATT error 0x13): NCL_NONE, the node
 * sends uncorrected values, SETUP says it needs the update, and nothing on
 * the panel corrects them.  A node that takes it answers with
 * RCNODE_T_PWR_FRONT, then and after each change.  ncl_set_front() writes the
 * factor and the direction together, only with NCL_HAVE.
 *
 * CONFIG's flag bits 4-7 name the node's image kind (rcnode_cfg_kind(),
 * BLEOTA_KIND_*), which picks the image UPDATES sends it
 * (devimg_node_image()).  The kind outlasts a link's end, so the update's
 * hold on the link does not move the image: every CONFIG sets it (0 from a
 * node built before the kind), a node that takes no CONFIG (NCL_NONE)
 * clears it, and so does ncl_forget() for another address.
 *
 * Times are unsigned differences of a free-running 32-bit ms clock.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "bleuart.h"
#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The longest wait for CONFIG after its ask was taken, ms. */
#define NCL_WAIT_MS 2000u
/** @brief CONFIG asks on a link before the node counts as one without it. */
#define NCL_ASKS 2u

/** @brief Where the settings stand on this link. */
typedef enum {
    NCL_UNKNOWN = 0,  /**< not asked yet */
    NCL_ASKING,       /**< the CONFIG write is in flight */
    NCL_WAIT,         /**< taken; CONFIG not come yet */
    NCL_HAVE,         /**< a CONFIG was taken */
    NCL_NONE,         /**< the node takes no CONFIG: one built before it */
} ncl_state_t;

/** @brief What a write request got. */
typedef enum {
    NCL_REQ_OK = 0,   /**< queued */
    NCL_REQ_ARMED,    /**< refused: the bench is ARMED or an arm waits */
    NCL_REQ_UNKNOWN,  /**< refused: no CONFIG on this link (no link, or an
                           older node) */
    NCL_REQ_BAD,      /**< refused: a value rcnode_uname_ok() or
                           rcnode_i228_ok() refuses, or I228 on a node
                           without a shunt */
} ncl_req_t;

/** @brief The state.  Members are private but for the tests. */
typedef struct {
    uint8_t         st;        /**< ncl_state_t */
    bool            wr;        /**< one of its writes is in flight */
    uint32_t        asked_ms;  /**< when the ask's answer came */
    rcnode_config_t cfg;       /**< the last CONFIG */
    uint32_t        cfg_ms;    /**< when it came */
    bool            name_owed; /**< NAME waits */
    char            name[RCNODE_UNAME_MAX + 1u]; /**< its value */
    bool            i228_owed; /**< I228 waits */
    uint8_t         i228;      /**< its value */
    bool            range_owed; /**< RANGE waits */
    bool            range_wr;  /**< the write in flight is RANGE */
    bool            reread;    /**< a RANGE write ended, not by the link's
                                    drop: INFO is owed (ncl_take_reread()) */
    uint8_t         range;     /**< its value */
    bool            role_owed; /**< ROLE waits */
    uint8_t         role;      /**< its value, RCNODE_ROLE_* */
    uint32_t        refused;   /**< settings writes the node refused */
    uint32_t        taken;     /**< CONFIG packets taken on this link */
    uint8_t         asks;      /**< CONFIG asks on this link */
    bool            wr_set;    /**< the write in flight is NAME or I228 */
    uint8_t         front_st;  /**< ncl_state_t of the factor and direction */
    uint8_t         front_asks; /**< FRONT reads on this link */
    bool            front_rd;  /**< the write in flight is FRONT's read */
    uint32_t        front_ms;  /**< when the read's answer came */
    rcnode_pwr_front_t front;  /**< the last RCNODE_T_PWR_FRONT */
    bool            front_owed; /**< FRONT waits */
    uint16_t        front_to;  /**< its factor, 0.001 steps */
    bool            front_rev; /**< its direction: reversed */
    uint32_t        req_no;    /**< settings requests refused here */
    uint8_t         req_why;   /**< the last one's ncl_req_t */
    uint32_t        dropped;   /**< settings writes a link's drop ended */
    uint8_t         kind;      /**< the image kind the last CONFIG named,
                                    kept over links (ncl_kind()) */
} ncl_t;

/**
 * @brief A new link: nothing known, nothing owed.  A NAME or I228 still
 *        owed or in flight counts in dropped; refused, req_no, req_why,
 *        dropped and the image kind are kept.
 * @param n The state; NULL does nothing.
 */
void ncl_link(ncl_t *n);

/**
 * @brief One STREAM notification: a CONFIG or an RCNODE_T_PWR_FRONT is
 *        taken, in any state.
 * @param n      The state.
 * @param data   The bytes.
 * @param len    Their count.
 * @param now_ms The clock, ms.
 * @return true when it was one of the two (taken, or one that would not
 *         decode): not the meter's.
 */
bool ncl_packet(ncl_t *n, const uint8_t *data, size_t len, uint32_t now_ms);

/**
 * @brief Follow the central: the answer to its own write in flight, the
 *        wait for CONFIG.
 * @param n      The state.
 * @param b      The central.
 * @param now_ms The clock, ms.
 */
void ncl_follow(ncl_t *n, const bleu_t *b, uint32_t now_ms);

/**
 * @brief The write owed, when @p ready and the central can send: the
 *        CONFIG ask once a link, else FRONT's read, else NAME, else I228,
 *        else RANGE, else FRONT, else ROLE; those never while @p armed.
 * @param n      The state.
 * @param b      The central.
 * @param ready  INFO taken and no write of the controller's owed first.
 * @param armed  The bench is ARMED, or a switch to ARMED waits.
 * @param now_ms The clock, ms.
 * @return true when a write was handed to the central.
 */
bool ncl_send(ncl_t *n, bleu_t *b, bool ready, bool armed, uint32_t now_ms);

/**
 * @brief Ask for a NAME write.  A refusal counts in req_no.
 * @param n     The state.
 * @param name  The name; "" clears it.
 * @param armed The bench is ARMED, or a switch to ARMED waits.
 * @return NCL_REQ_OK, or the refusal.
 */
ncl_req_t ncl_set_name(ncl_t *n, const char *name, bool armed);

/**
 * @brief Ask for an I228 write.  A refusal counts in req_no.
 * @param n     The state.
 * @param a     RCNODE_I228_AUTO or 0x40 to 0x4F.
 * @param armed The bench is ARMED, or a switch to ARMED waits.
 * @return NCL_REQ_OK, or the refusal.
 */
ncl_req_t ncl_set_i228(ncl_t *n, uint8_t a, bool armed);

/**
 * @brief Ask for a RANGE write.  A refusal counts in req_no: NCL_REQ_UNKNOWN
 *        also for a node whose CONFIG lacks RCNODE_CF_RANGE (one built
 *        before RANGE).
 * @param n      The state.
 * @param choice RCNODE_RANGE_*.
 * @param armed  The bench is ARMED, or a switch to ARMED waits.
 * @return NCL_REQ_OK, or the refusal.
 */
ncl_req_t ncl_set_range(ncl_t *n, uint8_t choice, bool armed);

/**
 * @brief Ask for a FRONT write: the voltage factor and the current direction
 *        of the node's INA228 board.  A refusal counts in req_no:
 *        NCL_REQ_UNKNOWN also for a node built before FRONT.
 * @param n        The state.
 * @param factor   The factor, 0.001 steps (rcnode_factor_ok()).
 * @param reversed The board measures a discharge as a negative current.
 * @param armed    The bench is ARMED, or a switch to ARMED waits.
 * @return NCL_REQ_OK, or the refusal.
 */
ncl_req_t ncl_set_front(ncl_t *n, uint16_t factor, bool reversed, bool armed);

/**
 * @brief Where the node's voltage factor and direction stand on this link.
 * @param n The state.
 * @return NCL_HAVE once they came; NCL_NONE for a node built before FRONT;
 *         NCL_UNKNOWN, NCL_ASKING and NCL_WAIT before either, and for NULL
 *         NCL_UNKNOWN.
 */
ncl_state_t ncl_front_state(const ncl_t *n);

/**
 * @brief Ask for a ROLE write: the node keeps @p role and restarts in it.
 *        A refusal counts in req_no: NCL_REQ_UNKNOWN also for a node whose
 *        CONFIG names no image kind (one built before ROLE), NCL_REQ_BAD
 *        for a role outside @p offered.
 * @param n       The state.
 * @param role    RCNODE_ROLE_*.
 * @param offered devimg_node_roles() of the node's board and kind.
 * @param armed   The bench is ARMED, or a switch to ARMED waits.
 * @return NCL_REQ_OK, or the refusal.
 */
ncl_req_t ncl_set_role(ncl_t *n, uint8_t role, uint8_t offered, bool armed);

/**
 * @brief Whether a RANGE write ended since the last call, taken or not
 *        known to be refused, so INFO's ADCRANGE may have changed: the
 *        controller reads INFO again without waiting for CONFIG's echo,
 *        which the node sends once and may lose.
 * @param n The state.
 * @return true once after each such end.
 */
bool ncl_take_reread(ncl_t *n);

/**
 * @brief Whether the node's settings are known on this link.
 * @param n The state.
 * @return true after a CONFIG.
 */
bool ncl_have(const ncl_t *n);

/**
 * @brief Whether the settings are still to come: the controller holds
 *        the SHUNT write until CONFIG or its refusal decides it.
 * @param n The state.
 * @return true before CONFIG is asked, while it is, and while it is
 *         awaited.
 */
bool ncl_pending(const ncl_t *n);

/**
 * @brief The node's shunt change's age now: CONFIG's age plus the time
 *        since it came.
 * @param n      The state.
 * @param now_ms The clock, ms.
 * @return s, RCNODE_AGE_NONE when the node named none, 65,534 at most.
 */
uint16_t ncl_node_age_s(const ncl_t *n, uint32_t now_ms);

/**
 * @brief The image kind the node's last CONFIG named (rcnode_cfg_kind()),
 *        kept over a link's end and the update's hold.
 * @param n The state.
 * @return BLEOTA_KIND_*; 0 before any CONFIG, from a node built before the
 *         kind, from one that takes no CONFIG, after ncl_forget(), and for
 *         a NULL @p n
 */
uint8_t ncl_kind(const ncl_t *n);

/**
 * @brief Another node: the image kind is no longer known.
 * @param n The state; NULL does nothing.
 */
void ncl_forget(ncl_t *n);

#ifdef __cplusplus
}
#endif
