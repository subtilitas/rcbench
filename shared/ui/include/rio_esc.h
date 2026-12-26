/**
 * @file
 * @brief The ESC programmers on the servo node's ports: a second ESC wire
 *        link module (esc_link.h) and a second YGE link module
 *        (yge_link.h) that run on the remote IOmcu context (rio.h), so
 *        MOTOR & ESC > PROGRAM programs an ESC (electronic speed
 *        controller) on `NODE S1` to `S9`.  The local modules on the
 *        control task stay as they are.
 *
 * The node's IOmcu runs the session, as the local one does
 * (docs/LinkEsc.md); this module names the operation and follows it
 * through the page tunnel.  Its targets:
 *
 * - ESC wire on `NODE S<k>`: the node's OUTPUTS slot whose PIN is S<k>'s
 *   GPIO (port_ref_node_gpio()) and that renders a throttle channel, else
 *   the node's programming port on that pin with a DShot function
 *   (LINK_EW_TARGET_PORT), as the snapshot reads OUTPUTS(_HI),
 *   CHAN_CFG(_HI) and PROG.  A pin with neither has no ESC to program.
 * - YGE on `NODE S<k>`: the node's programming port on that pin.
 *
 * The screens name a node port in the command's own field:
 * ESC_PROG_TARGET_NODE + k in an OPEN's target, YGE_PROG_PORT_NODE + k in
 * an OPEN's port.  A local target never carries those bits; this module
 * takes no other.
 *
 * Rules, as rio_prog.h's:
 *
 * - An OPEN goes only with the tunnel up, no other session holding a
 *   node port (KST, HITEC, or the other of these two), a snapshot younger
 *   than RIO_SNAP_STALE_MS (2500ms), board 4, a target on S<k>'s pin, no
 *   BEC on S<k>, no STOP latched, and the panel's bench and the node
 *   SAFE, judged in that order.  Otherwise it is answered BUSY and nothing
 *   is sent (rio_esc_why() says why).  Every later command goes to the page as
 *   on the local IOmcu, whose rules judge it.
 * - While a session holds a node port, or a request is on its way, the
 *   tunnel is held (rio_hold()) once a snapshot completed on the link: a
 *   tunnel job that times out (1000ms), goes unanswered, ends with the
 *   link or stays BUSY counts an error of the context (rio_errors()),
 *   which the panel takes as every error: its STOP latched, both IOmcus
 *   SAFE, every output off.  The node's page then gets the STOP
 *   operation, and the node's own all-off writes cut the line and the
 *   supply.
 * - The tunnel going down while a session holds a node port is an error
 *   of this module (rio_esc_errors()), once per loss, unless the panel's
 *   STOP is latched already.
 * - Every new stop (the panel's stop count moving) is the page's STOP
 *   operation (esc_link_stop_follow(), yge_link_stop_follow()).
 * - A rising FAULT and a pin that did not come back count as errors
 *   (esc_link_faults(), yge_link_faults()); the pin that did not come back
 *   is handed out once (rio_esc_pub_t.esc_not_back) for the alert.
 * - A module is served only while its screen names a node port or it
 *   holds one: no tunnel traffic otherwise.
 *
 * Every function is called on the `rio` task, the feeds excepted, which
 * any task may call on a copy of the publication.  Pure C, under the host
 * suite (test_rio_esc, test_rio_esc_yge).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esc_link.h"
#include "esc_prog.h"
#include "rio.h"
#include "rio_prog.h"
#include "yge_link.h"
#include "yge_prog.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief No ESC target of the node on the pin. */
#define RIO_ESC_NO_TARGET 0xFFFFu
/** @brief No YGE port of the node on the pin. */
#define RIO_ESC_NO_PORT 0xFFu
/** @brief Exchanges a module makes in a pass at most: each is a tunnel job
 *         of 30 to 100ms. */
#define RIO_ESC_PASS_MAX 2u

/** @brief Why a session on a node port does not start. */
typedef enum {
    RIO_ESC_OK = 0,         /**< it starts */
    RIO_ESC_NO_NODE,        /**< the screen names no node port */
    RIO_ESC_NO_TUNNEL,      /**< no tunnel to the node's IOmcu */
    RIO_ESC_OTHER_HELD,     /**< another programmer holds a node port */
    RIO_ESC_NO_SNAP,        /**< its pages not read in RIO_SNAP_STALE_MS */
    RIO_ESC_NOT_BOARD,      /**< the node's IOmcu is not board 4 */
    RIO_ESC_NO_PIN,         /**< no ESC target (YGE: no programming port)
                                 of the node on S<k>'s pin */
    RIO_ESC_BEC,            /**< a BEC feeds S<k> */
    RIO_ESC_STOPPED,        /**< the panel's STOP is latched */
    RIO_ESC_LOCAL_ARMED,    /**< the panel's own bench is ARMED */
    RIO_ESC_NODE_ARMED,     /**< the node is ARMED, arming, or its card waits */
    RIO_ESC_OFF_LATE,        /**< the node has not taken an OFF: no power there */
    RIO_ESC_WHY_COUNT,
} rio_esc_why_t;

/** @brief What the other tasks say, every pass. */
typedef struct {
    uint8_t  esc_k;      /**< ESC wire's node port 1 to 9; 0 none */
    uint8_t  yge_k;      /**< YGE's node port 1 to 9; 0 none */
    uint8_t  board;      /**< the node IOmcu's board from its frame; 0 none */
    uint16_t bec;        /**< node ports a BEC feeds, bit k - 1 for S<k> */
    bool     node_armed; /**< the node's frame reads other than SAFE */
    bool     local_armed; /**< the panel's own outputs are ARMED */
    bool     stopped;    /**< the panel's STOP latched or touch dead */
    bool     off_late;   /**< the node has not taken an OFF
                              (srv_node_off_late()) */
    bool     ext_held;   /**< KST or HITEC holds a node port (rio_prog.h) */
    uint32_t stops;      /**< the panel's stops, counted */
    uint32_t errors;     /**< the panel's errors, counted */
    uint32_t offs;       /**< the supplies asked off at the panel, counted */
    uint32_t now;        /**< the clock, ms */
} rio_esc_in_t;

/** @brief The module.  Its members are private but for the tests. */
typedef struct {
    rio_prog_claim_fn claim; /**< rio_esc_on_claim(); NULL none */
    void        *claim_ctx; /**< its context */
    esc_link_t   esc;       /**< the node's ESC_WIRE page */
    yge_link_t   yge;       /**< the node's YGE_PROG page */
    bool         came;      /**< both modules came up on this link */
    uint32_t     gen;       /**< the link they came up on */
    bool         held;      /**< a session held a node port last pass */
    uint32_t     errors;    /**< losses while held, counted */
    uint32_t     errors_in; /**< the panel's error count last seen */
    uint32_t     offs_in;   /**< the supplies asked off last seen */
    uint32_t     esc_answer_id;   /**< the last ESC wire command carried out */
    uint8_t      esc_answer;      /**< esc_link_start_t of it */
    uint32_t     esc_outcomes;    /**< ESC wire outcomes handed out */
    esc_link_outcome_t esc_outcome; /**< the last */
    uint32_t     esc_not_back;    /**< pins not given back, counted */
    uint8_t      esc_nb_k;        /**< the node port of the last, 0 none */
    uint8_t      esc_k;           /**< the node port of the last OPEN */
    uint32_t     yge_answer_id;   /**< the last YGE command carried out */
    uint8_t      yge_answer;      /**< yge_link_start_t of it */
    uint32_t     yge_outcomes;    /**< YGE outcomes handed out */
    yge_link_outcome_t yge_outcome; /**< the last */
    uint32_t     yge_not_back;    /**< pins not given back, counted */
    uint8_t      yge_nb_k;        /**< the node port of the last, 0 none */
    uint8_t      yge_k;           /**< the node port of the last OPEN */
} rio_esc_t;

/** @brief What the module publishes for the control task's feeds. */
typedef struct {
    uint8_t  esc_k;      /**< ESC wire's node port judged, 0 none */
    uint8_t  yge_k;      /**< YGE's, 0 none */
    uint8_t  esc_why;    /**< rio_esc_why_t of an ESC wire OPEN now */
    uint8_t  yge_why;    /**< rio_esc_why_t of a YGE OPEN now */
    bool     esc_held;   /**< ESC wire holds a node port */
    bool     yge_held;   /**< YGE holds a node port */
    uint16_t esc_pins;   /**< node ports with an ESC target, bit k - 1 */
    uint16_t yge_pins;   /**< node ports with a programming port, bit k - 1 */
    esc_link_readout_t esc_rd;  /**< the node's ESC_WIRE page */
    esc_link_image_t esc_image; /**< its read copy */
    uint32_t esc_answer_id;     /**< the last ESC wire command carried out */
    uint8_t  esc_answer;        /**< esc_link_start_t of it */
    uint32_t esc_outcomes;      /**< ESC wire outcomes handed out */
    esc_link_outcome_t esc_outcome; /**< the last */
    uint32_t esc_not_back;      /**< pins not given back, counted */
    uint8_t  esc_nb_k;          /**< the node port of the last */
    yge_link_readout_t yge_rd;  /**< the node's YGE_PROG page */
    yge_link_image_t yge_image; /**< its read copy */
    uint32_t yge_answer_id;     /**< the last YGE command carried out */
    uint8_t  yge_answer;        /**< yge_link_start_t of it */
    uint32_t yge_outcomes;      /**< YGE outcomes handed out */
    yge_link_outcome_t yge_outcome; /**< the last */
    uint32_t yge_not_back;      /**< pins not given back, counted */
    uint8_t  yge_nb_k;          /**< the node port of the last */
    uint32_t errors;            /**< rio_esc_errors() */
} rio_esc_pub_t;

/**
 * @brief Set up: no link, nothing owed, a CLOSE owed for a pin the first
 *        read of each page finds held (as after a panel restart).
 * @param p The module; NULL does nothing.
 */
void rio_esc_init(rio_esc_t *p);

/**
 * @brief The claim each pass publishes before its first exchange, after the
 *        commands it took, as rio_prog_on_claim() does for KST and HITEC:
 *        an ARM judged while an ESC wire or YGE exchange blocks the pass
 *        sees the hold.  rio_esc_init() clears it.
 * @param p   The module; NULL does nothing.
 * @param fn  The function; NULL none.
 * @param ctx Its context.
 */
void rio_esc_on_claim(rio_esc_t *p, rio_prog_claim_fn fn, void *ctx);

/**
 * @brief The node's ESC wire target on S @p k: its OUTPUTS slot that
 *        renders a throttle on S<k>'s GPIO, else its DShot programming port
 *        on that GPIO (LINK_EW_TARGET_PORT and the port).
 * @param s     The snapshot; OUTPUTS, CHAN_CFG and PROG read.
 * @param board The node IOmcu's board.
 * @param k     1 to 9.
 * @return LINK_EW_W_TARGET's value; RIO_ESC_NO_TARGET for none, a page not
 *         read, a board or @p k without a GPIO, or NULL.
 */
uint16_t rio_esc_target_of(const rio_snap_t *s, uint8_t board, unsigned k);

/**
 * @brief The node's YGE port on S @p k: its programming port on S<k>'s
 *        GPIO (rio_prog_port_of()).
 * @param s     The snapshot; PROG read.
 * @param board The node IOmcu's board.
 * @param k     1 to 9.
 * @return 0 to LINK_PG_PORTS_MAX - 1; RIO_ESC_NO_PORT for none.
 */
uint8_t rio_esc_yge_port_of(const rio_snap_t *s, uint8_t board, unsigned k);

/**
 * @brief Why an OPEN on a page's node port does not go now.
 * @param p   The module.
 * @param r   The context.
 * @param in  What the other tasks say.
 * @param yge The YGE page's, else ESC wire's.
 * @return rio_esc_why_t; RIO_ESC_NO_NODE for a NULL argument.
 */
uint8_t rio_esc_why(const rio_esc_t *p, const rio_t *r,
                    const rio_esc_in_t *in, bool yge);

/**
 * @brief Whether ESC wire or YGE holds a node port, or a request of either
 *        is on its way.
 * @param p The module.  @return true then; false for NULL.
 */
bool rio_esc_held(const rio_esc_t *p);

/**
 * @brief Carry out one command of the ESC wire model on the node's page.
 *        An OPEN is answered BUSY unless rio_esc_why() reads OK, and ARG
 *        for a target other than ESC_PROG_TARGET_NODE + in->esc_k; nothing
 *        is sent then.
 * @param p  The module.
 * @param r  The context.
 * @param in What the other tasks say.
 * @param c  The command; NULL does nothing.
 */
void rio_esc_esc_cmd(rio_esc_t *p, const rio_t *r, const rio_esc_in_t *in,
                     const esc_prog_cmd_t *c);

/**
 * @brief Carry out one command of the YGE model on the node's page, as
 *        rio_esc_esc_cmd() with YGE_PROG_PORT_NODE + in->yge_k.
 * @param p  The module.
 * @param r  The context.
 * @param in What the other tasks say.
 * @param c  The command; NULL does nothing.
 */
void rio_esc_yge_cmd(rio_esc_t *p, const rio_t *r, const rio_esc_in_t *in,
                     const yge_prog_cmd_t *c);

/**
 * @brief Answer a command BUSY without carrying it out: the caller refused
 *        it (a stop latched, an update under way).
 * @param p   The module; NULL does nothing.
 * @param yge The YGE model's, else ESC wire's.
 * @param id  The command's id.
 */
void rio_esc_busy(rio_esc_t *p, bool yge, uint32_t id);

/**
 * @brief One pass: the link's state, the stops, then up to
 *        RIO_ESC_PASS_MAX exchanges of each module served, and the tunnel
 *        held while a session holds a node port.  Called after
 *        rio_prog_pass(): the tunnel stays held while @p in ext_held.
 * @param p  The module; NULL does nothing.
 * @param r  The context.
 * @param in What the other tasks say.
 */
void rio_esc_pass(rio_esc_t *p, rio_t *r, const rio_esc_in_t *in);

/**
 * @brief The module's errors: losses while held, FAULTs and pins not given
 *        back, counted; each new one is an error of the panel.
 * @param p The module.  @return The count; 0 for NULL.
 */
uint32_t rio_esc_errors(const rio_esc_t *p);

/**
 * @brief The publication: the outcomes handed out here, once each.
 * @param p   The module.
 * @param r   The context.
 * @param in  What the other tasks say.
 * @param out Receives it; NULL does nothing.
 */
void rio_esc_publish(rio_esc_t *p, const rio_t *r, const rio_esc_in_t *in,
                     rio_esc_pub_t *out);

/**
 * @brief The ESC wire model's link fields from a publication: the readout,
 *        the read copy, the answer and the outcome.  The time and the bench
 *        fields are the caller's.
 * @param pub The publication.
 * @param f   The feed; NULL does nothing.
 */
void rio_esc_esc_feed(const rio_esc_pub_t *pub, esc_prog_feed_t *f);

/**
 * @brief Answer a command the control task's full queue to the node half
 *        lost: BUSY in the feed, when it is newer than the node's last
 *        answer, so the model ends its wait with the refusal.
 * @param f  The feed, after rio_esc_esc_feed(); NULL does nothing.
 * @param id The lost command's id; 0 none.
 */
void rio_esc_esc_refusal(esc_prog_feed_t *f, uint32_t id);

/**
 * @brief rio_esc_esc_refusal() for the YGE model.
 * @param f  The feed, after rio_esc_yge_feed(); NULL does nothing.
 * @param id The lost command's id; 0 none.
 */
void rio_esc_yge_refusal(yge_prog_feed_t *f, uint32_t id);

/**
 * @brief An answer from beside the feed's own: the control task's refusal of
 *        an OPEN whose port moved.  It counts while its command is newer
 *        than the feed's.
 * @param f      The feed, filled; NULL does nothing.
 * @param id     The command's id; 0 none.
 * @param answer esc_link_start_t.
 */
void rio_esc_esc_answer(esc_prog_feed_t *f, uint32_t id, uint8_t answer);

/**
 * @brief rio_esc_esc_answer() for the YGE model.
 * @param f      The feed, filled; NULL does nothing.
 * @param id     The command's id; 0 none.
 * @param answer yge_link_start_t.
 */
void rio_esc_yge_answer(yge_prog_feed_t *f, uint32_t id, uint8_t answer);

/**
 * @brief The YGE model's link fields from a publication, as
 *        rio_esc_esc_feed().
 * @param pub The publication.
 * @param f   The feed; NULL does nothing.
 */
void rio_esc_yge_feed(const rio_esc_pub_t *pub, yge_prog_feed_t *f);

#ifdef __cplusplus
}
#endif
