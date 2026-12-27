/**
 * @file
 * @brief The servo node's controller (srv_node.h) seen by the bench's one
 *        state (bench_pair.h): its frame as a pair_node_t, the ARM, SAFE
 *        and ACCEPT other callers asked of it, and the band's texts for
 *        the pair's refusals and errors.
 *
 * Every ARM and ACCEPT of the node goes through the pair.  A caller that
 * asks the controller directly (srv_node_arm(), srv_node_accept(): SETUP >
 * WIRELESS, the SERVO NODE screen) has its write dropped here before it
 * goes (srv_pair_take()) and handed to the pair as a request, which sends
 * it or refuses it.  A SAFE asked directly goes to the node as asked and
 * is handed to the pair too, which switches the local bench to SAFE with
 * it.  The pair's own calls (srv_pair_own()) are counted apart.
 *
 * Pure C, called from the task that runs the controller.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "bench_pair.h"
#include "srv_node.h"
#include "ui_text.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The controller's ask counts the pair has accounted for. */
typedef struct {
    bool     init;    /**< the counts were taken once */
    uint32_t arm;     /**< srv_node_t's arm_asks */
    uint32_t safe;    /**< its safe_asks */
    uint32_t accept;  /**< its accept_asks */
} srv_pair_seen_t;

/** @brief What other callers asked since the last srv_pair_take(). */
typedef struct {
    bool     arm;       /**< an ARM: dropped, for the pair to judge */
    bool     safe;      /**< a SAFE: sent, and the local bench to SAFE with it */
    bool     accept;    /**< an ACCEPT: dropped, for the pair to judge */
    uint16_t arm_roles; /**< the ARM's roles (LINK_ARM_*), 0 for none */
    bool     board4;    /**< the ARM's run needs board 4 */
} srv_pair_asks_t;

/**
 * @brief The node as the pair reads it, with the events since the last
 *        call taken from the controller (srv_node_take_events()).  The set
 *        point and board 4's STATE come from the rail packet
 *        (RCNODE_T_SRV_PW) while it is younger than SRV_STALE_MS (500ms):
 *        0 and PAIR_PW_STATE_NONE without one.
 * @param c      The controller; NULL gives a node that is not up.
 * @param now_ms The clock, ms.
 * @param out    Receives it; NULL does nothing.
 */
void srv_pair_node(srv_node_t *c, uint32_t now_ms, pair_node_t *out);

/**
 * @brief The asks of other callers since the last call: an ARM or ACCEPT
 *        owed is dropped from the controller; a SAFE stays owed.  The
 *        first call takes the counts and reports nothing.
 * @param c    The controller; NULL reports nothing.
 * @param seen The counts accounted for, updated.
 * @param out  Receives the asks.
 */
void srv_pair_take(srv_node_t *c, srv_pair_seen_t *seen,
                   srv_pair_asks_t *out);

/**
 * @brief What an ARM other callers asked needs of the pair: its roles and
 *        board as asked.  The SERVO screen's run on a node port asks
 *        LINK_ARM_SURFACE on board 4, so no THROTTLE role (a PASS-through
 *        channel included) is armed by it; ARM NODE (srv_node_arm()) asks
 *        LINK_ARM_ALL on board 3 or 4.  No local arm, no power.
 * @param asks The asks; NULL, or no roles, gives LINK_ARM_ALL.
 * @param out  Receives the need; NULL does nothing.
 */
void srv_pair_ask_need(const srv_pair_asks_t *asks, pair_need_t *out);

/**
 * @brief The pair's own writes to the controller, counted as its own:
 *        SRV_SAFE, the power OFFs, SRV_ARM with its roles or SRV_ACCEPT
 *        (srv_node_pair_card(), apart from other callers' asks), the ONs
 *        (rail and ports, PAIR_PW_RAIL and port bits).
 * @param c          The controller; NULL does nothing.
 * @param seen       The counts accounted for, updated.
 * @param act        The pair's actions; only the node's are taken.
 * @param safe_asked Another caller asked SAFE since the batch was made:
 *                   its ARM, ACCEPT and ON are dropped.
 * @param now_ms     The clock, ms.
 */
void srv_pair_own(srv_node_t *c, srv_pair_seen_t *seen, const pair_act_t *act,
                  bool safe_asked, uint32_t now_ms);

/**
 * @brief Whether the servo node counts as armed for the panel's watches
 *        (the render loop's watchdog, the Dial's loss): its frame reads
 *        ARMED, ARM ASK or switching, or the pair holds or waits for an ARM
 *        of it (PAIR_CARD, PAIR_LOCAL, PAIR_POWER, PAIR_ARMED), whatever
 *        started it: ARM NODE, a run of a screen, or none of the panel's.
 *        An ACCEPT card arms nothing and does not count.
 * @param node    The node as the pair reads it; NULL gives false.
 * @param pair_st The pair's pair_state_t.
 * @return true while a watch's trip is to STOP the node.
 */
bool srv_pair_node_live(const pair_node_t *node, uint8_t pair_st);

/**
 * @brief The band's line for a refused ARM or ACCEPT, or an ended wait.
 * @param why The reason.
 * @return Its text, or TX_COUNT for one that gets no line (PAIR_OK,
 *         PAIR_WAITING, a panel stop or DISARM during the wait).
 */
ui_text_id_t srv_pair_why_text(pair_why_t why);

/**
 * @brief The band's line for an error of the pair.
 * @param err The error.
 * @return Its text; ALERT_SRV_LOST for PAIR_ERR_NONE.
 */
ui_text_id_t srv_pair_err_text(pair_err_t err);

/**
 * @brief The band's line for an error of the pair, with the node's reason
 *        for a failed ARM.
 * @param err The error.
 * @param why The frame's arm_why when the error was raised
 *            (bench_pair_t's err_why).
 * @return For PAIR_ERR_ARM_FAILED and a why of RCNODE_ARMWHY_STOP,
 *         RCNODE_ARMWHY_NO_IOMCU, RCNODE_ARMWHY_ROLES or RCNODE_ARMWHY_NACK,
 *         the text of that reason; otherwise srv_pair_err_text(err).  The
 *         other reasons' texts ask for the next ARM, which an error refuses
 *         until its STOP is reset.
 */
ui_text_id_t srv_pair_err_text_why(pair_err_t err, uint8_t why);

/**
 * @brief The band's line for a refused ARM or ACCEPT, with the node's
 *        reason when the node ended the card with ARM failed.
 * @param why     The reason.
 * @param arm_why The frame's arm_why (bench_pair_t's why_arm).
 * @return For PAIR_CARD_END and an arm_why of RCNODE_ARMWHY_NO_PANEL to
 *         RCNODE_ARMWHY_GRANT, the text of that reason; otherwise
 *         srv_pair_why_text(why).
 */
ui_text_id_t srv_pair_why_text_arm(pair_why_t why, uint8_t arm_why);

/**
 * @brief The band's line for a stop the panel's own IOmcu made
 *        (arming_stop_from_far_end()).
 * @param node_live A servo node is ARMED or its card waits
 *                  (srv_pair_node_live()): bench_pair_arm() refuses while
 *                  that stop is latched, and STOP's reset lifts it.
 * @return The text; without a node the next local ARM lifts the latch.
 */
ui_text_id_t srv_pair_far_stop_text(bool node_live);

/** @brief The node errors the panel counts, by their source. */
typedef struct {
    uint32_t tunnel;   /**< the page tunnel's (rio_errors()) */
    uint32_t cmd_gaps; /**< commands an ARMED node did not take */
    uint32_t motor;    /**< a motor run's on the node */
    uint32_t runs;     /**< SERVO NODE's TEST and the SERVO runs' */
    uint32_t offs;     /**< refused OFFs with the output still on */
    uint32_t offs_late; /**< OFFs the node did not take in SRV_OFF_LATE_MS */
} srv_errs_t;

/** @brief Which one the band names. */
typedef enum {
    SRV_ERR_LOST = 0, /**< none of the six: the node lost */
    SRV_ERR_TUNNEL,   /**< srv_errs_t tunnel */
    SRV_ERR_CMD,      /**< srv_errs_t cmd_gaps */
    SRV_ERR_MOTOR,    /**< srv_errs_t motor */
    SRV_ERR_RUN,      /**< srv_errs_t runs */
    SRV_ERR_OFF,      /**< srv_errs_t offs */
    SRV_ERR_OFF_LATE, /**< srv_errs_t offs_late */
} srv_err_t;

/**
 * @brief The source of a new error: a late OFF, the one the operator has to
 *        act on, else the first of srv_errs_t's order that
 *        moved.  Every count is seen by it, so one that moved together
 *        with another is not named at a later error.
 * @param seen The counts as last seen, updated.
 * @param is   The counts now.
 * @return It; SRV_ERR_LOST for none, or NULL.
 */
srv_err_t srv_err_pick(srv_errs_t *seen, const srv_errs_t *is);

/** @brief Room for srv_off_late_line(): the band's 94 cells, in UTF-8. */
#define SRV_OFF_LATE_LINE 128u

/**
 * @brief The band's line for SRV_ERR_OFF_LATE in the language in force: the
 *        output that can still be on, and the node's supply to pull.
 * @param out  Receives the line; NULL does nothing.
 * @param n    Its size, SRV_OFF_LATE_LINE for the whole line.
 * @param what The outputs, srv_node_t's off_err: with RCNODE_SPT_RAIL the
 *             rail alone is named, else the ports (`S1 S4-S6`).
 */
void srv_off_late_line(char *out, size_t n, uint16_t what);

#ifdef __cplusplus
}
#endif
