/**
 * @file node_srv_evq.h
 * @brief The panel's operations on their way to the `srv` task's pump
 *        (node_srv_link.c): node_srv_post_*() of node_srv.h queue them,
 *        the pump takes them.  Internal to the servo role.
 *
 * A KEEPALIVE, an ARM, an ACCEPT, the card's hold and release and an ON
 * wait in a queue of NODE_SRV_EVQ_LEN (16); one that finds it full is
 * dropped and logged.  A STOP, a SAFE and the screen's OFF never wait in
 * it: a STOP and a SAFE are atomic counts, an OFF atomic bits, which the
 * next pump takes first, so a full queue never holds them back.  Each
 * queued operation carries the counts at its post, so the pump drops an
 * ARM or ON older than a STOP or SAFE (node_srv_pump.h).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "node_srv_grant.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The queue's length, operations. */
#define NODE_SRV_EVQ_LEN 16u

/** @brief The STOPs and the SAFEs posted since the start, modulo 2^32. */
typedef struct {
    uint32_t stop; /**< STOPs, the KEEPALIVEs with the STOP flag included */
    uint32_t safe; /**< SAFEs */
    uint32_t here; /**< of the STOPs, those pressed on the node */
    uint32_t off;  /**< OFFs pressed on the node */
} node_srv_mark_t;

/** @brief An operation from the panel. */
typedef struct {
    uint8_t  kind;    /**< EV_* */
    uint16_t value;   /**< the KEEPALIVE's STOP flag, the ARM's roles, the card's seq or EV_RUN_GO's run */
    uint32_t ms;      /**< when it was posted */
    uint8_t  addr[6]; /**< EV_ARM, EV_ACCEPT, EV_RUN, EV_RUN_GO, EV_GRANT: the central's address */
    bool     bonded;  /**< EV_ARM, EV_ACCEPT, EV_RUN_GO, EV_GRANT: the writing link was a bond at the write (nbd_bonded()) */
    nsg_go_t go;      /**< EV_GRANT: what it names */
    node_srv_mark_t mark; /**< the counts at its post */
} srv_ev_t;

/** @brief srv_ev_t's kinds. */
enum {
    EV_KA = 1,      /**< a KEEPALIVE */
    EV_ARM,         /**< SRV_ARM */
    EV_PW_ON,       /**< the screen's ON */
    EV_ASK_HOLD,    /**< the card held for 2s */
    EV_ASK_RELEASE, /**< the card let go before */
    EV_PW_ON_BLE,   /**< a central's ON */
    EV_ACCEPT,      /**< SRV_ACCEPT */
    EV_RUN,         /**< SRV_RUN begin, by the card */
    EV_RUN_END,     /**< SRV_RUN end */
    EV_RESTART,     /**< the screen's RESTART */
    EV_RUN_GO,      /**< SRV_RUN under a panel's grant */
    EV_GRANT,       /**< SRV_GRANT */
};

/**
 * @brief Create the queue; until then every post is dropped.
 * @return true when it exists.
 */
bool node_srv_evq_init(void);

/**
 * @brief The next operation waiting.
 * @param ev Receives it.
 * @return false when none waits.
 */
bool node_srv_evq_take(srv_ev_t *ev);

/**
 * @brief The STOPs and SAFEs posted.
 * @return The counts now.
 */
node_srv_mark_t node_srv_evq_marks(void);

/**
 * @brief Take the screen's OFFs.
 * @return NODE_SRV_PW_RAIL and port bits posted since the last call.
 */
unsigned node_srv_evq_off_take(void);

/**
 * @brief What the OFFs pressed on this screen named since the last call.
 * @param at_ms Receives when the last one was pressed.
 * @return NODE_SRV_PW_RAIL and port bits; 0 none.
 */
uint16_t node_srv_evq_off_here_take(uint32_t *at_ms);

/**
 * @brief The OFFs pressed on this screen (node_srv_post_off_here()).
 * @return Their count since the start, wrapping.
 */
uint8_t node_srv_evq_offs_here(void);

/**
 * @brief Whether RCNODE_OP_SRV_PWREP came on this link.
 * @return true when RCNODE_T_SRV_PW goes with the servo frame.
 */
bool node_srv_evq_pwrep(void);

/**
 * @brief The linked panel's name (RCNODE_OP_SRV_WHO).
 * @param out Receives it, "" while not told.
 */
void node_srv_evq_who(char out[RCNODE_UNAME_MAX + 1u]);

/** @brief The link ended: the next central asks for RCNODE_T_SRV_PW again,
 *         and says its name again. */
void node_srv_evq_pwrep_end(void);

#ifdef __cplusplus
}
#endif
