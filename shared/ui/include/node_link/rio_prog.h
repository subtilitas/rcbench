/**
 * @file
 * @brief The servo programmers on the servo node's ports: a second KST
 *        link module (kst_link.h) and a second HITEC link module
 *        (hitec_link.h) that run on the remote IOmcu context (rio.h), so
 *        the KST and HITEC screens program a servo on `NODE S1` to `S9`.
 *        The local modules on the control task stay as they are.
 *
 * The node's IOmcu runs a session on one of its programming ports, as the
 * local one does; on board 4 (the rsn9 carrier) a port's PIN is one of S1
 * to S9 (docs/Link.md, The rsn9 carrier).  A session on `NODE S<k>` runs
 * on the node's programming port whose PIN is S<k>'s GPIO
 * (port_ref_node_gpio()), as the snapshot's PROG page reads it.  This
 * module never writes a PIN: a PIN is kept in the node IOmcu's flash and
 * written at the operator's request only, as on the local IOmcu.
 *
 * Rules:
 *
 * - A session starts (KST ENTER or REBOOT, HITEC OPEN) only with the
 *   tunnel up, a snapshot younger than RIO_SNAP_STALE_MS (2500ms), board
 *   4, a programming port on S<k>'s pin that is no DShot throttle, both
 *   benches SAFE: the panel's own and (not ARMED, no
 *   ARM card waiting), no STOP latched, and no other session holding a
 *   node port.  Otherwise the start is answered BUSY and nothing is sent
 *   (rio_prog_why() says why).
 * - While a session holds a node port, or a KST operation is on its way,
 *   the tunnel is held (rio_hold()) once a snapshot completed on this
 *   link: no snapshot pass, and a tunnel job
 *   that times out, goes unanswered, ends with the link or stays BUSY
 *   counts an error of the context (rio_errors()), which the panel takes
 *   as every error: its STOP latched, both IOmcus SAFE, every output off.
 * - The tunnel going down while a session holds a node port is an error
 *   of this module (rio_prog_errors()), once per loss, unless the panel's
 *   STOP is latched already.  Both modules take the loss: an operation
 *   on its way ends NO ANSWER.
 * - Every new stop (the panel's stop count moving) aborts both modules:
 *   a command not sent is dropped, an ABORT follows.  The node's own
 *   all-off writes switch the session's supply off (docs/Nodes.md).
 * - A KST outcome that is a fault (kst_link_outcome_fault()) counts in
 *   rio_prog_errors() as the local module's do in prog_faults().
 * - The node's modules are served only while the SERVO target is a node
 *   port or a session holds one: no tunnel traffic otherwise.
 *
 * Every function is called on the `rio` task, the feeds excepted, which
 * any task may call on a copy of the publication.  Pure C, under the host
 * suite (test_rio_prog).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "hitec_link.h"
#include "hitec_prog.h"
#include "hitec_rx_link.h"
#include "kst_link.h"
#include "kst_prog.h"
#include "link_pages_prog.h"
#include "rio.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief No programming port of the node on the target's pin. */
#define RIO_PROG_NO_PORT 0xFFu
/** @brief KST exchanges a pass makes at most: each is a tunnel job of 30
 *         to 100ms. */
#define RIO_PROG_PASS_MAX 2u

/** @brief Why a session on a node port does not start. */
typedef enum {
    RIO_PROG_OK = 0,        /**< it starts */
    RIO_PROG_NO_TARGET,     /**< the SERVO target is no node port */
    RIO_PROG_NO_TUNNEL,     /**< no tunnel to the node's IOmcu */
    RIO_PROG_NO_SNAP,       /**< its pages not read in RIO_SNAP_STALE_MS */
    RIO_PROG_NOT_BOARD,     /**< the node's IOmcu is not board 4 */
    RIO_PROG_NO_PORT_PIN,   /**< no programming port of the node on S<k> */
    RIO_PROG_PORT_DSHOT,    /**< that port is a DShot throttle */
    RIO_PROG_LOCAL_ARMED,   /**< the panel's own bench is ARMED */
    RIO_PROG_NODE_ARMED,    /**< the node is ARMED, arming, or its card waits */
    RIO_PROG_STOPPED,       /**< the panel's STOP is latched */
    RIO_PROG_OTHER_HELD,    /**< another programmer holds a node port */
    RIO_PROG_OFF_LATE,       /**< the node has not taken an OFF: no power there */
    RIO_PROG_WHY_COUNT,
} rio_prog_why_t;

/** @brief What the other tasks say, every pass. */
typedef struct {
    uint8_t  k;          /**< the SERVO target's node port 1 to 9; 0 none */
    uint8_t  board;      /**< the node IOmcu's board from its frame; 0 none */
    bool     node_armed; /**< the node's frame reads other than SAFE */
    bool     local_armed; /**< the panel's own outputs are ARMED */
    bool     port_on;    /**< the target's node port reads on (the node's
                              frame, PORT_ON bit k - 1) */
    bool     stopped;    /**< the panel's STOP latched or touch dead */
    bool     off_late;   /**< the node has not taken an OFF
                              (srv_node_off_late()) */
    bool     ext_held;   /**< the ESC wire or YGE programmer holds a node
                              port (rio_esc.h): no start here, and the
                              tunnel stays held through this module's
                              exchanges */
    uint32_t stops;      /**< the panel's stops, counted */
    uint32_t errors;     /**< the panel's errors, counted */
    uint32_t offs;       /**< the supplies asked off at the panel, counted */
    uint8_t  rx_mode;    /**< SET_HITEC_RX, link_hitec_rx_t: how the
                              node's Hitec D line receives */
    uint32_t now;        /**< the clock, ms */
} rio_prog_in_t;

/**
 * @brief Where a pass publishes whether a session holds or starts on a node
 *        port, before its first blocking exchange (rio_prog_on_claim()).
 * @param ctx  The caller's context.
 * @param held A session holds a node port or has an operation started.
 */
typedef void (*rio_prog_claim_fn)(void *ctx, bool held);

/** @brief CONNECT's power cycle and its ENTER are one step: the snapshot the
 *         REBOOT was judged on, which it paused, counts for the ENTER on the
 *         same port this long after it, ms.  At 140ms an exchange the REBOOT
 *         takes about 2000ms. */
#define RIO_PROG_CYCLE_MS 10000u

/** @brief The module.  Its members are private but for the tests. */
typedef struct {
    rio_prog_claim_fn claim; /**< rio_prog_on_claim(); NULL none */
    void        *claim_ctx; /**< its context */
    kst_link_t   kst;       /**< the node's KST page */
    hitec_link_t hitec;     /**< the node's HITEC page */
    hitec_rx_link_t rx;     /**< its register 23, the receive mode */
    bool         came;      /**< both modules came up on this link */
    uint32_t     gen;       /**< the link they came up on */
    bool         stops_any; /**< stops holds a count */
    uint32_t     stops;     /**< the stop count last seen */
    uint32_t     errors_in; /**< the panel's error count last seen */
    uint32_t     offs_in;   /**< the supplies asked off last seen */
    bool         held;      /**< a session held a node port last pass */
    uint32_t     errors;    /**< losses while held, counted */
    uint32_t     kst_answer_id;   /**< the last KST start carried out */
    uint8_t      kst_answer;      /**< kst_link_start_t of it */
    bool         cycle;           /**< the last one was a CONNECT's REBOOT */
    uint8_t      cycle_port;      /**< its port */
    uint32_t     cycle_ms;        /**< when it was taken */
    uint32_t     cycle_gen;       /**< on which link */
    uint32_t     kst_outcomes;    /**< KST outcomes handed out */
    kst_link_outcome_t kst_outcome; /**< the last */
    uint32_t     ht_answer_id;    /**< the last HITEC command carried out */
    uint8_t      ht_answer;       /**< hitec_link_start_t of it */
    uint32_t     ht_outcomes;     /**< HITEC outcomes handed out */
    hitec_link_outcome_t ht_outcome; /**< the last */
} rio_prog_t;

/** @brief What the module publishes for the control task's feeds. */
typedef struct {
    uint8_t  k;          /**< the node port it was judged for, 0 none */
    uint8_t  pport;      /**< the node's programming port on S<k>, or
                              RIO_PROG_NO_PORT */
    uint8_t  why;        /**< rio_prog_why_t of a start now */
    bool     held;       /**< a session holds a node port */
    bool     port_on;    /**< the target's node port reads on */
    uint8_t  pins[LINK_PG_PORTS_MAX]; /**< the node's PROG pins, 0xFF none */
    kst_link_readout_t kst_rd;  /**< the node's KST page */
    bool     have_image;        /**< image holds the servo's image */
    kst_image_t image;          /**< the servo's image */
    bool     have_backup;       /**< backup holds a backup */
    kst_image_t backup;         /**< the backup */
    uint32_t kst_answer_id;     /**< the last KST start carried out */
    uint8_t  kst_answer;        /**< kst_link_start_t of it */
    uint32_t kst_outcomes;      /**< KST outcomes handed out */
    kst_link_outcome_t kst_outcome; /**< the last */
    hitec_link_readout_t ht_rd; /**< the node's HITEC page */
    uint32_t ht_answer_id;      /**< the last HITEC command carried out */
    uint8_t  ht_answer;         /**< hitec_link_start_t of it */
    uint32_t ht_outcomes;       /**< HITEC outcomes handed out */
    hitec_link_outcome_t ht_outcome; /**< the last */
    uint32_t errors;            /**< rio_prog_errors() */
} rio_prog_pub_t;

/**
 * @brief Set up: no link, nothing owed.
 * @param p The module; NULL does nothing.
 */
void rio_prog_init(rio_prog_t *p);

/**
 * @brief The claim each pass publishes before its first exchange, after the
 *        commands it took: an ARM judged while an operation's exchange
 *        blocks the pass sees the hold.  rio_prog_init() clears it.
 * @param p   The module; NULL does nothing.
 * @param fn  The function; NULL none.
 * @param ctx Its context.
 */
void rio_prog_on_claim(rio_prog_t *p, rio_prog_claim_fn fn, void *ctx);

/**
 * @brief The node's programming port whose PIN is S @p k's GPIO.
 * @param s     The snapshot; its PROG page read.
 * @param board The node IOmcu's board.
 * @param k     1 to 9.
 * @return 0 to LINK_PG_PORTS_MAX - 1; RIO_PROG_NO_PORT for none, a PROG
 *         page not read, a board or @p k without a GPIO, or NULL.
 */
uint8_t rio_prog_port_of(const rio_snap_t *s, uint8_t board, unsigned k);

/**
 * @brief Why a session on the target's node port does not start now.
 * @param p  The module.
 * @param r  The context.
 * @param in What the other tasks say.
 * @return rio_prog_why_t; RIO_PROG_NO_TARGET for a NULL argument.
 */
uint8_t rio_prog_why(const rio_prog_t *p, const rio_t *r,
                     const rio_prog_in_t *in);

/**
 * @brief Whether a session holds a node port, or a KST operation or a
 *        HITEC request is on its way.
 * @param p The module.  @return true then; false for NULL.
 */
bool rio_prog_held(const rio_prog_t *p);

/**
 * @brief Whether the node's HITEC page runs a classic entry: its IOmcu
 *        reported LINK_MINOR_HITEC_ENTRY (4.47) or later on this link, so
 *        the page takes both `+` in one step.  Below it a classic OPEN is
 *        refused (prog_node_classic_why()).
 * @param p The module.  @return true then; false for NULL or a link down.
 */
bool rio_prog_classic_ok(const rio_prog_t *p);

/**
 * @brief Carry out one command of the KST model on the node's page.  A
 *        START that takes a port (ENTER, REBOOT) is answered BUSY unless
 *        rio_prog_why() reads OK, a session's start pressed for another port
 *        than the target's of now MOVED, and any other one on another port
 *        ARG; nothing is sent then.
 * @param p  The module.
 * @param r  The context.
 * @param in What the other tasks say.
 * @param c  The command; NULL does nothing.
 */
void rio_prog_kst_cmd(rio_prog_t *p, const rio_t *r, const rio_prog_in_t *in,
                      const kst_prog_cmd_t *c);

/**
 * @brief Carry out one command of the HITEC model on the node's page.  An
 *        OPEN pressed for another port than the target's of now is answered
 *        MOVED, one while rio_prog_why() does not read OK BUSY, and any other
 *        command for another port ARG.
 * @param p  The module.
 * @param r  The context.
 * @param in What the other tasks say.
 * @param c  The command; NULL does nothing.
 */
void rio_prog_hitec_cmd(rio_prog_t *p, const rio_t *r,
                        const rio_prog_in_t *in, const hitec_prog_cmd_t *c);

/**
 * @brief Answer a start BUSY without carrying it out: the caller refused
 *        it (an update under way).
 * @param p     The module; NULL does nothing.
 * @param hitec The HITEC model's, else the KST model's.
 * @param id    The command's id.
 */
void rio_prog_busy(rio_prog_t *p, bool hitec, uint32_t id);

/**
 * @brief One pass: the link's state, the stops, then up to
 *        RIO_PROG_PASS_MAX KST exchanges and one HITEC pass through the
 *        tunnel, and the tunnel held while a session holds a node port.
 * @param p  The module; NULL does nothing.
 * @param r  The context.
 * @param in What the other tasks say.
 */
void rio_prog_pass(rio_prog_t *p, rio_t *r, const rio_prog_in_t *in);

/**
 * @brief Whether the KST and HITEC models' commands go to this module.  A
 *        session keeps the board that took its start: its ABORT, CLOSE and
 *        steps reach it wherever SERVO's target is by then.  With no session
 *        the target decides.  An ESC wire or YGE session on the node
 *        (rio_esc.h) never routes them.
 * @param k          SERVO's target's node port, 0 a local target.
 * @param servo_held rio_prog_held() of this module, not the ESC half's.
 * @param local      A session of the model started on the bench's IOmcu and
 *                   holds its port.
 * @return true when the KST and HITEC models' commands go to this module.
 */
bool rio_prog_routes(uint8_t k, bool servo_held, bool local);

/**
 * @brief One exchange on the node's IOmcu through the tunnel: a write of
 *        @p n registers, or a read of @p n into @p regs.  The node's
 *        ESC wire and YGE modules (rio_esc.h) use it too.
 * @param r     The context.
 * @param write A write.
 * @param page  The page.
 * @param off   Its first register.
 * @param n     Registers.
 * @param wregs A write's registers.
 * @param regs  Receives a read's; NULL for a write.
 * @return KST_LINK_ACK (HITEC_LINK_ACK, PAGE_REQ_ACK), a
 *         NACK's reason, or KST_LINK_NO_ANSWER (the same for the others).
 */
int rio_prog_xchg(rio_t *r, bool write, uint8_t page, uint8_t off, uint8_t n,
                  const uint16_t *wregs, uint16_t *regs);

/**
 * @brief The module's errors: losses while held and KST faults, counted;
 *        each new one is an error of the panel.
 * @param p The module.  @return The count; 0 for NULL.
 */
uint32_t rio_prog_errors(const rio_prog_t *p);

/**
 * @brief The publication: the outcomes handed out here, once each.
 * @param p   The module.
 * @param r   The context.
 * @param in  What the other tasks say.
 * @param out Receives it; NULL does nothing.
 */
void rio_prog_publish(rio_prog_t *p, const rio_t *r, const rio_prog_in_t *in,
                      rio_prog_pub_t *out);

/**
 * @brief The KST model's link fields from a publication: the readout, the
 *        images, the answer and outcome, the target (1 + the node's
 *        programming port on S<k>, 0 without one), the port pins, and
 *        the port's power as fixed_on: the node's rail through the port's
 *        switch, on with no reading of its voltage or current, so the
 *        model cycles the supply for CONNECT and after a write.  The card
 *        and bench fields are the caller's.
 * @param pub The publication.
 * @param f   The feed.
 */
void rio_prog_kst_feed(const rio_prog_pub_t *pub, kst_prog_feed_t *f);

/**
 * @brief The start of a KST model's feed that lives on from pass to pass:
 *        nothing of the pass before stays in it, and a session on a servo
 *        node's port has rio_prog_kst_feed().  The caller fills the rest.
 * @param pub The node half's publication; NULL for a port of the bench.
 * @param f   The feed.
 */
void rio_prog_kst_begin(const rio_prog_pub_t *pub, kst_prog_feed_t *f);

/**
 * @brief A HITEC command the control task claimed but could not hand to the
 *        node half (its queue full): answered HITEC_LINK_START_BUSY in the
 *        feed while its id is newer than the node's last answer, so the
 *        model ends the wait with the refusal.
 * @param f  The feed, after rio_prog_hitec_feed().
 * @param id The refused command's id; 0 none.
 */
void rio_prog_hitec_refusal(hitec_prog_feed_t *f, uint32_t id);

/**
 * @brief An answer from beside the feed's own: the other board's half, or the
 *        control task's refusal of a session whose port moved.  It counts
 *        while its command is newer than the feed's.
 * @param f      The feed, filled.  @param id The command's id; 0 none.
 * @param answer kst_link_start_t.
 */
void rio_prog_kst_answer(kst_prog_feed_t *f, uint32_t id, uint8_t answer);

/**
 * @brief rio_prog_kst_answer() for the HITEC model.
 * @param f      The feed, filled.  @param id The command's id; 0 none.
 * @param answer hitec_link_start_t.
 */
void rio_prog_hitec_answer(hitec_prog_feed_t *f, uint32_t id, uint8_t answer);

/**
 * @brief The HITEC model's link fields from a publication, as
 *        rio_prog_kst_feed().
 * @param pub The publication.
 * @param f   The feed.
 */
void rio_prog_hitec_feed(const rio_prog_pub_t *pub, hitec_prog_feed_t *f);

#ifdef __cplusplus
}
#endif
