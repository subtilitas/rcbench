/**
 * @file
 * @brief The servo node's safety decisions: the panel's keep-alive, STOP,
 *        the throttle's age, the IOmcu's silence, the switch to ARMED and
 *        whether the heartbeat on IO21 edges.  Pure C, under the host
 *        suite (test_node_srv_policy).
 *
 * The node stands between the panel (Bluetooth LE, BLE) and the Core2350B
 * (the IOmcu of board 3, on a UART at 1Mbaud).  The panel's liveness
 * reaches the Core2350B as the heartbeat; the node's decisions about it are
 * here, the pins and the UART are the caller's.
 *
 * | Event | Result |
 * | --- | --- |
 * | no panel since the start (STANDALONE) | no heartbeat, ARM 0, every ARM refused |
 * | KEEPALIVE without the STOP flag, the IOmcu answering, the link accepted | heartbeat edges |
 * | KEEPALIVE on a link not accepted | LINKED, no heartbeat, every screen ON refused |
 * | no KEEPALIVE for NODE_SRV_KA_MS (300ms) | latched PANEL LOST: no heartbeat, ARM 0, the all-off writes |
 * | BLE disconnect | the same at once |
 * | STOP op or a KEEPALIVE with the STOP flag | the same at once, latched as STOP |
 * | a stall stop (node_srv_stall.h) | the same, latched as STOP, the all-off writes owed anew, NODE_SRV_EV_STALL |
 * | no THROTTLE for NODE_SRV_THR_MS (150ms) while armed | THROTTLE 0 written and latched (thr_aged): a later THROTTLE is written only after one of 0; ARMED stays |
 * | no answer from the IOmcu for NODE_SRV_IOMCU_MS (1000ms) | IOMCU LOST: SAFE, no heartbeat, the all-off writes owed |
 * | no answer for NODE_SRV_RUN_MS (3000ms) | one 10ms pulse of RUN low, once per silence |
 *
 * The all-off writes are ARM 0 and THROTTLE 0 on CONTROL, RAIL 0 and
 * PORT_WANT 0 on POWER, and OUTPUT 0 on SUPPLY.  They are owed from the
 * start, so the first exchanges after every link-up are these.
 *
 * A link is accepted once an ARM is taken on it (node_srv_pol_arm(), after
 * the 2s hold on the node's ARM card, node_srv_ask.h, or at once for a
 * bonded central while APP MODE is on, nsg_arm()), once the ACCEPT
 * card's 2s hold is taken on it (node_srv_pol_accept_card()), or by the
 * console's source (node_srv_pol_accept()); a disconnect ends the
 * acceptance.  The heartbeat and the screen's ON need an accepted link: a
 * central that only sends KEEPALIVEs raises neither.  A latch (PANEL LOST
 * or STOP) ends only with an ARM or an ACCEPT the node takes.  While it
 * stands the heartbeat stays withheld.
 *
 * The switch to ARMED follows the panel's (docs/Safety.md, "The first switch
 * to ARMED after a stop"): the heartbeat resumes, the IOmcu needs
 * HEARTBEAT_SETTLE_MS (100ms) of edges before it trusts the line, so the
 * node waits that long and then until STATUS shows no heartbeat fault; it
 * then writes CLEAR (0x5AFE) and the frame that arms.  A line not trusted
 * NODE_SRV_ARM_WAIT_MS (300ms) after the ARM gives the switch up.
 *
 * The node's screen switches the servo rail and the port switches
 * (node_srv_view.h): an ON (RAIL 1, a new PORT_WANT bit) only after its
 * 2s hold and only while node_srv_pol_power_on() takes it, which asks what
 * the heartbeat asks: a linked panel without a latch or the STOP flag, the
 * IOmcu taken, the all-off writes answered.  An OFF from the screen is
 * owed at once (node_srv_pol_pw_off()) and every read gives way to it.
 *
 * Every time is a 32-bit ms clock; every comparison holds across its wrap.
 * A stamp up to NODE_SRV_AHEAD_MS (100ms) after the clock it is compared
 * with counts as age 0: a THROTTLE or a KEEPALIVE the BLE callback posts
 * after the pump read its clock is fresh, never aged out at once.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Timeouts, ms. @{ */
#define NODE_SRV_KA_MS       300u  /**< T_ka: the panel's KEEPALIVE age that latches PANEL LOST */
#define NODE_SRV_THR_MS      150u  /**< a THROTTLE this old is written as 0 */
#define NODE_SRV_IOMCU_MS   1000u  /**< no answer this long: IOMCU LOST */
#define NODE_SRV_RUN_MS     3000u  /**< no answer this long: one RUN pulse */
#define NODE_SRV_RUN_PULSE_MS 10u  /**< RUN held low this long */
#define NODE_SRV_ARM_WAIT_MS 300u  /**< an ARM whose line is not trusted by then is given up */
#define NODE_SRV_AHEAD_MS    100u  /**< a stamp up to this far after the clock it is compared with is age 0 */
/** @} */

/** @brief The IOmcu board the node takes: 3, the servo node's
 *         Core2350B (OUTBIND_BOARD_RSN in shared/outputs/out_bind.h). */
#define NODE_SRV_IOMCU_BOARD 3u
/** @brief The other IOmcu board the node takes: 4, the servo node(9x)'s
 *         RP2354B (OUTBIND_BOARD_RSN9). */
#define NODE_SRV_IOMCU_BOARD_RSN9 4u
/** @brief The lowest protocol the node takes: 4.41, the first with board
 *         3's pages. @{ */
#define NODE_SRV_PROTO_MAJOR 4u   /**< the major, exactly */
#define NODE_SRV_PROTO_MINOR 41u  /**< the minor, at least */
/** @} */

/** @brief What the band shows of the panel. */
typedef enum {
    NODE_SRV_STANDALONE = 0, /**< no KEEPALIVE since the start */
    NODE_SRV_LINKED,         /**< a panel, no latch */
    NODE_SRV_PANEL_LOST,     /**< latched: KEEPALIVE age or BLE disconnect */
    NODE_SRV_STOPPED,        /**< latched: STOP */
} node_srv_panel_t;

/** @brief The switch to ARMED. */
typedef enum {
    NODE_SRV_SAFE = 0,  /**< ARM 0 */
    NODE_SRV_ARM_WAIT,  /**< an ARM taken; the line is not yet trusted */
    NODE_SRV_ARM_WRITE, /**< CLEAR and the arming frame are due */
    NODE_SRV_ARMED,     /**< the IOmcu took the arming frame */
} node_srv_arm_t;

/** @brief Why an ARM is refused or fails; NODE_SRV_ARM_OK takes it.  The
 *         values from NODE_SRV_ARM_NO_PANEL on are the frame's
 *         RCNODE_ARMWHY_* (node_srv_frame.c asserts it). */
typedef enum {
    NODE_SRV_ARM_OK = 0,   /**< taken, or the same roles already armed */
    NODE_SRV_ARM_NO_PANEL, /**< no BLE link or no KEEPALIVE within NODE_SRV_KA_MS */
    NODE_SRV_ARM_STOP,     /**< the last KEEPALIVE carries the STOP flag */
    NODE_SRV_ARM_NO_IOMCU, /**< the IOmcu lost or not board 3 at 4.41 or later */
    NODE_SRV_ARM_ROLES,    /**< not LINK_ARM_ALL and not a non-empty set of
                                LINK_ARM_THROTTLE and LINK_ARM_SURFACE */
    NODE_SRV_ARM_OFF_OWED, /**< the all-off writes have not all been answered */
    NODE_SRV_ARM_BUSY,     /**< a switch to ARMED waits, or other roles are armed */
    NODE_SRV_ARM_WAIT_OUT, /**< not returned by a check: the switch waited
                                NODE_SRV_ARM_WAIT_MS for a trusted line and
                                gave up (node_srv_pol_step()) */
    NODE_SRV_ARM_NACK,     /**< not returned by a check: the IOmcu refused the
                                arming frame or did not take it
                                (node_srv_pol_arm_done(), node_srv_pol_refused()) */
    NODE_SRV_ARM_NO_GRANT, /**< not returned by a check: a run's ARM without
                                its grant (nsg_run_go()) */
} node_srv_arm_why_t;

/** @brief Why the screen's ON is refused; NODE_SRV_PW_OK takes it. */
typedef enum {
    NODE_SRV_PW_OK = 0,      /**< taken */
    NODE_SRV_PW_NO_PANEL,    /**< STANDALONE, PANEL LOST, no BLE link, a link not accepted or no KEEPALIVE within NODE_SRV_KA_MS */
    NODE_SRV_PW_STOP,        /**< a STOP latched, or the last KEEPALIVE carries the STOP flag */
    NODE_SRV_PW_NO_IOMCU,    /**< the IOmcu lost or not taken */
    NODE_SRV_PW_OFF_OWED,    /**< the all-off writes have not all been answered */
    NODE_SRV_PW_NO_SUPPLY,   /**< board 3: the SUPPLY page not enabled or the PD mini silent */
    NODE_SRV_PW_SUPPLY_UNSET, /**< board 3: SUPPLY's SET_MV or SET_MA is 0 */
    NODE_SRV_PW_ON_BUSY,     /**< another ON is on its way (nsp_post_on()) */
    NODE_SRV_PW_GRANT,       /**< a central's ON past the standing grant's port or set points (nsg_on_ok()) */
} node_srv_pw_why_t;

/** @brief Events for the panel (RCNODE_SEV_* of RCNODE_T_SRV), collected until taken. @{ */
#define NODE_SRV_EV_STOP        0x01u /**< a STOP taken */
#define NODE_SRV_EV_KA_LOST     0x02u /**< KEEPALIVE older than NODE_SRV_KA_MS */
#define NODE_SRV_EV_BLE_LOST    0x04u /**< the BLE link ended */
#define NODE_SRV_EV_IOMCU_LOST  0x08u /**< no answer for NODE_SRV_IOMCU_MS */
#define NODE_SRV_EV_ARM_FAILED  0x10u /**< a switch to ARMED given up or refused */
#define NODE_SRV_EV_ARMED       0x20u /**< the IOmcu took the arming frame */
#define NODE_SRV_EV_STALL       0x80u /**< a stall stop taken (node_srv_pol_stall()) */
/** @} */

/** @brief The policy's state.  The caller writes no field. */
typedef struct {
    node_srv_panel_t panel;   /**< the panel as the band shows it */
    node_srv_arm_t   arm;     /**< the switch to ARMED */
    uint16_t roles;           /**< the ARM value asked for or in force */
    bool     ble;             /**< a BLE central is connected */
    bool     accepted;        /**< this link took an ARM (the node's 2s hold), or the console's source stands */
    bool     card;            /**< the BLE link took an ARM held on the node's card, or a bonded
                                   central's ARM in APP MODE (nsg_arm()); never the console's
                                   source: a central's ON needs it (node_srv_ble_on_why()) */
    bool     ka_seen;         /**< a KEEPALIVE since the last latch or start */
    bool     ka_stop;         /**< the last KEEPALIVE carried the STOP flag */
    uint32_t ka_ms;           /**< when the last KEEPALIVE came */
    bool     thr_seen;        /**< a THROTTLE since the switch to ARMED */
    uint16_t thr;             /**< the last THROTTLE, 0 to 10000 */
    uint32_t thr_ms;          /**< when it came */
    bool     thr_aged;        /**< a THROTTLE aged out at NODE_SRV_THR_MS: 0 is written, and a
                                   THROTTLE other than 0 is not taken until one of 0 is; ends
                                   with a THROTTLE of 0, the next ARM taken and the link's end */
    bool     thr_shut;        /**< an OFF pressed on the node: the THROTTLE stays 0
                                   (node_srv_pol_thr_shut()) */
    bool     answered;        /**< the IOmcu answered since the start */
    uint32_t answer_ms;       /**< the last answer, or the start */
    bool     iomcu_lost;      /**< no answer for NODE_SRV_IOMCU_MS */
    bool     identity_ok;     /**< IDENTITY read since the last link-up: board 3, 4.41 or later */
    bool     run_done;        /**< the RUN pulse of this silence is out */
    uint32_t arm_ms;          /**< when the ARM was taken */
    uint16_t faults;          /**< STATUS FAULTS as last read */
    uint32_t faults_ms;       /**< when */
    bool     off_owed;        /**< the all-off writes are owed */
    uint8_t  off_gen;         /**< counts each time they are owed anew */
    uint16_t force_arm;       /**< the ARM the Core2350B may hold: the last one acknowledged, or a higher one sent since */
    uint16_t force_thr;       /**< the THROTTLE it may hold, as force_arm */
    uint8_t  events;          /**< NODE_SRV_EV_*, not yet taken */
    uint8_t  arm_why;         /**< node_srv_arm_why_t, the frame's RCNODE_ARMWHY_*: why the last switch to ARMED failed,
                                   0 none; set where NODE_SRV_EV_ARM_FAILED is raised,
                                   cleared by node_srv_pol_arm_asked() and kept
                                   until then (the frame's arm_why) */
    bool     pw_off;          /**< an OFF from the screen is owed */
    bool     stop_here;       /**< STOPPED by the node itself (its STOP, the stall stop) and the
                                   panel has not latched its own STOP since: an ACCEPT without
                                   a hold on the node does not end it (nsg_accept()) */
} node_srv_pol_t;

/** @brief What the caller does after node_srv_pol_step(). */
typedef struct {
    bool     beat;      /**< the heartbeat edges (heartbeat_gen_step()'s alive) */
    bool     off;       /**< the all-off writes are owed: before anything else */
    uint8_t  off_gen;   /**< their generation, for node_srv_pol_off_done() */
    bool     arm_write; /**< write CLEAR, then the arming frame */
    bool     ctl_now;   /**< write CONTROL now, not at its next 50ms: arm or
                             throttle is 0 while the Core2350B may hold a
                             non-zero one (force_arm, force_thr) */
    uint16_t arm;       /**< ARM for CONTROL's write: 0, or the roles while ARMED */
    uint16_t throttle;  /**< THROTTLE for it: 0 unless ARMED with a fresh THROTTLE */
    bool     run_pulse; /**< pulse RUN low for NODE_SRV_RUN_PULSE_MS now */
    bool     status_fast; /**< read STATUS every 50ms: a fault bit or an ARM waits */
} node_srv_out_t;

/**
 * @brief Start: STANDALONE, SAFE, the IOmcu not yet answered, the all-off
 *        writes owed.
 * @param p      The state.
 * @param now_ms The clock, ms; the IOmcu's silence counts from here.
 */
void node_srv_pol_init(node_srv_pol_t *p, uint32_t now_ms);

/**
 * @brief A KEEPALIVE from the panel.
 * @param p      The state.
 * @param now_ms The clock, ms.
 * @param stop   Its STOP flag: a STOP as node_srv_pol_stop().
 */
void node_srv_pol_keepalive(node_srv_pol_t *p, uint32_t now_ms, bool stop);

/**
 * @brief Accept the link without an ARM: the console's `srv ka on`, typed
 *        on the node's USB port.  Ends with the next disconnect.
 * @param p The state.
 */
void node_srv_pol_accept(node_srv_pol_t *p);

/**
 * @brief The BLE link itself ended (the console's source may still stand
 *        in for it): the card's acceptance of that link ends.
 * @param p The policy.
 */
void node_srv_pol_card_lost(node_srv_pol_t *p);

/**
 * @brief STOP: SAFE, the all-off writes, no heartbeat, latched until an ARM
 *        is taken.  Taken in every state, STANDALONE included.
 * @param p      The state.
 * @param now_ms The clock, ms.
 */
void node_srv_pol_stop(node_srv_pol_t *p, uint32_t now_ms);

/**
 * @brief The STOP just taken was the node's own (node_srv_post_stop_here()):
 *        a person on the panel has to answer it.  The panel latches its own
 *        STOP, whose SRV_STOP or KEEPALIVE flag clears this, and only the end
 *        of that latch, a person's, lets its ACCEPT without a hold through.
 * @param p The state.
 */
void node_srv_pol_stop_here(node_srv_pol_t *p);

/**
 * @brief A stall stop (node_srv_stall.h): STOP latched, SAFE, the all-off
 *        writes owed anew whatever the state, and NODE_SRV_EV_STALL.
 * @param p The state.
 */
void node_srv_pol_stall(node_srv_pol_t *p);

/**
 * @brief The BLE link: a disconnect is a panel loss at once.
 * @param p      The state.
 * @param now_ms The clock, ms.
 * @param up     Whether a central is connected.
 */
void node_srv_pol_ble(node_srv_pol_t *p, uint32_t now_ms, bool up);

/**
 * @brief The throttle's age at @p now_ms: a THROTTLE NODE_SRV_THR_MS old
 *        while ARMED latches thr_aged.  node_srv_pol_step() calls it; the
 *        caller calls it with a new THROTTLE's arrival before judging it,
 *        so a value that arrives at the age-out cannot take the old one's
 *        place unlatched.
 * @param p      The state.
 * @param now_ms The clock, ms.
 */
void node_srv_pol_thr_age(node_srv_pol_t *p, uint32_t now_ms);

/**
 * @brief A THROTTLE from the panel, taken only while ARMED.  The first
 *        after an ARM is taken only when it is 0; so is the first after an
 *        age-out (thr_aged), and it ends the latch.
 * @param p      The state.
 * @param now_ms The clock, ms.
 * @param value  0 to 10000; above is taken as 10000.
 */
void node_srv_pol_throttle(node_srv_pol_t *p, uint32_t now_ms, uint16_t value);

/**
 * @brief An OFF pressed on the node takes the THROTTLE to 0 at once and holds
 *        it there: each one is taken and written as 0, over an ARM too.  Freed,
 *        the first one taken is a 0, so a value asked all along starts
 *        nothing.
 * @param p    The state.
 * @param shut false: a person held anew (node_srv_grant.h).
 */
void node_srv_pol_thr_shut(node_srv_pol_t *p, bool shut);

/**
 * @brief An ARM confirmed by the 2s hold on the node's ARM card
 *        (node_srv_ask_confirm()), or a bonded central's ARM while APP
 *        MODE is on (nsg_arm()): checks the preconditions and, when they
 *        hold, accepts the link, ends a latch and starts the switch to
 *        ARMED.  Over an ARM already in force with the same roles it
 *        accepts the link and records the card, and the ARM runs on.
 * @param p      The state.
 * @param now_ms The clock, ms.
 * @param roles  The ARM value: LINK_ARM_ALL or LINK_ARM_THROTTLE and
 *               LINK_ARM_SURFACE.
 * @return NODE_SRV_ARM_OK, or why it is refused.
 */
node_srv_arm_why_t node_srv_pol_arm(node_srv_pol_t *p, uint32_t now_ms,
                                    uint16_t roles);

/**
 * @brief SAFE and the all-off writes, without a latch: a run whose grant
 *        ended under it (nsg_take_off()).
 * @param p The state.
 */
void node_srv_pol_off(node_srv_pol_t *p);

/**
 * @brief The words for a frame's arm_why, for the node's console.
 * @param why RCNODE_ARMWHY_* (node_srv_arm_why_t).
 * @return A static string; "none" for 0, "unknown" past the last code.
 */
const char *node_srv_arm_why_name(uint8_t why);

/**
 * @brief An ARM attempt begins: the last failure's reason is cleared.
 *        node_srv_pol_arm() and node_srv_pol_accept_card() call it; the
 *        link calls it for an ARM or RUN request that opens a card and
 *        never reaches them.
 * @param p The state.
 */
void node_srv_pol_arm_asked(node_srv_pol_t *p);

/**
 * @brief A switch to ARMED failed before the policy's own checks ended
 *        it, in the caller (a stale card, the grant's refusal): record
 *        why for the frame's arm_why.
 * @param p   The state.
 * @param why The refusal; NODE_SRV_ARM_OK is ignored.
 */
void node_srv_pol_arm_failed(node_srv_pol_t *p, node_srv_arm_why_t why);

/**
 * @brief The ACCEPT card's 2s hold on the node's screen
 *        (node_srv_ask_confirm() for an ACCEPT card): checks what an ARM
 *        checks but the roles and the switch to ARMED, then accepts the
 *        link (accepted and card) and ends a latch.  Arms nothing: ARM
 *        and the throttle stay as they are.
 * @param p      The state.
 * @param now_ms The clock, ms.
 * @return NODE_SRV_ARM_OK, or why it is refused: NO_PANEL, STOP (the STOP
 *         flag on the last KEEPALIVE), NO_IOMCU, OFF_OWED.
 */
node_srv_arm_why_t node_srv_pol_accept_card(node_srv_pol_t *p, uint32_t now_ms);

/**
 * @brief The panel's SAFE (DISARM): ARM 0 written at once.  No latch.
 * @param p The state.
 */
void node_srv_pol_safe(node_srv_pol_t *p);

/**
 * @brief An exchange with the IOmcu answered (a NACK included).
 * @param p      The state.
 * @param now_ms The clock, ms.
 */
void node_srv_pol_answer(node_srv_pol_t *p, uint32_t now_ms);

/**
 * @brief IDENTITY read after a link-up.
 * @param p        The state.
 * @param major    LINK_ID_PROTOCOL_MAJOR.
 * @param minor    LINK_ID_PROTOCOL_MINOR.
 * @param hardware LINK_ID_HARDWARE, the board.
 * @return Whether the node takes this IOmcu.
 */
bool node_srv_pol_identity(node_srv_pol_t *p, uint16_t major, uint16_t minor,
                           uint16_t hardware);

/**
 * @brief STATUS FAULTS as read.
 * @param p      The state.
 * @param now_ms The clock, ms.
 * @param faults The register.
 */
void node_srv_pol_status(node_srv_pol_t *p, uint32_t now_ms, uint16_t faults);

/**
 * @brief The all-off writes were all answered.  A generation other than the
 *        latest changes nothing: they were owed again while on their way.
 * @param p   The state.
 * @param gen node_srv_out_t's off_gen when they started.
 */
void node_srv_pol_off_done(node_srv_pol_t *p, uint8_t gen);

/**
 * @brief A CONTROL write of ARM and THROTTLE (the poll's, or the arming
 *        frame) is about to be sent: from now the Core2350B may hold them.
 * @param p        The state.
 * @param arm      The ARM it carries.
 * @param throttle The THROTTLE it carries.
 */
void node_srv_pol_ctl_sent(node_srv_pol_t *p, uint16_t arm, uint16_t throttle);

/**
 * @brief The Core2350B acknowledged a CONTROL write of ARM and THROTTLE,
 *        the all-off writes' ARM 0 and THROTTLE 0 included: they are in
 *        force.
 * @param p        The state.
 * @param arm      The ARM it carried.
 * @param throttle The THROTTLE it carried.
 */
void node_srv_pol_ctl_done(node_srv_pol_t *p, uint16_t arm, uint16_t throttle);

/**
 * @brief How CLEAR and the arming frame ended.
 * @param p      The state.
 * @param now_ms The clock, ms.
 * @param taken  Both acknowledged: ARMED.  Otherwise SAFE and
 *               NODE_SRV_EV_ARM_FAILED.
 */
void node_srv_pol_arm_done(node_srv_pol_t *p, uint32_t now_ms, bool taken);

/**
 * @brief The IOmcu refused CONTROL's ARM while ARMED (it restarted, or its
 *        heartbeat or silence latch fell): SAFE, the all-off writes and
 *        NODE_SRV_EV_ARM_FAILED.
 * @param p The state.
 */
void node_srv_pol_refused(node_srv_pol_t *p);

/**
 * @brief The IOmcu refused an OFF of the screen that has no safer write
 *        after it (RAIL 0, PORT_WANT 0, SUPPLY OUTPUT 0): SAFE and the
 *        all-off writes, which take a refusal as an answer.
 * @param p The state.
 */
void node_srv_pol_off_refused(node_srv_pol_t *p);

/** @brief What an exchange with the IOmcu writes, for node_srv_pol_keep(). */
typedef enum {
    NODE_SRV_X_READ = 0, /**< a read: writes nothing */
    NODE_SRV_X_OFF,      /**< one of the all-off writes */
    NODE_SRV_X_ARMING,   /**< CLEAR or the arming frame */
    NODE_SRV_X_CONTROL,  /**< CONTROL's ARM and THROTTLE at the poll */
    NODE_SRV_X_POWER,    /**< the screen's ON: RAIL 1, a new PORT_WANT bit, SUPPLY OUTPUT 1 */
    NODE_SRV_X_PW_OFF,   /**< the screen's OFF: RAIL 0, PORT_WANT, SUPPLY OUTPUT 0 */
    NODE_SRV_X_PW_READ,  /**< a read of the screen's switch outside an ON: as NODE_SRV_X_PW_OFF */
} node_srv_x_t;

/**
 * @brief Whether an exchange may go on, checked before it is sent and at
 *        every pump while it waits.  An exchange that may not is given up
 *        at once, unsent or unanswered, so a SAFE, a STOP or a loss taken
 *        while it waits never lets a write from before it reach the IOmcu
 *        later, and the writes that follow from it are not held up.
 *
 * | Exchange | Given up when |
 * | --- | --- |
 * | an all-off write | never |
 * | any other | the all-off writes are owed |
 * | CLEAR or the arming frame | the switch to ARMED is no longer at its writes (SAFE, STOP, a loss, the 300ms) |
 * | CONTROL with a non-zero ARM | the policy's ARM differs from that value |
 * | CONTROL with a non-zero THROTTLE | the policy's THROTTLE is 0 |
 * | the screen's ON | a latch, the STOP flag, the IOmcu lost or not taken, an OFF from the screen owed |
 * | the screen's OFF and its reads | the all-off writes are owed, or CONTROL is owed now: they go first, and the all-off writes include RAIL 0, PORT_WANT 0 and SUPPLY OUTPUT 0 |
 * | a read | CONTROL is owed now (node_srv_out_t's ctl_now), or an OFF from the screen |
 *
 * CONTROL is owed now while the policy wants ARM 0 or THROTTLE 0 and the
 * Core2350B may hold a non-zero one: derived at every step from force_arm
 * and force_thr, so a SAFE, a STOP, a loss and a throttle's 150ms each make
 * it owed without a flag of their own.  The all-off writes, which every
 * other exchange gives way to, write SUPPLY OUTPUT 0, RAIL 0 and
 * PORT_WANT 0; the screen writes them as its OFF (NODE_SRV_X_PW_OFF) and
 * SUPPLY OUTPUT 1, RAIL 1 and new PORT_WANT bits as its ON
 * (NODE_SRV_X_POWER).
 *
 * @param p    The state.
 * @param out  The last node_srv_pol_step().
 * @param kind What the exchange writes.
 * @param arm  The ARM value a CONTROL exchange carries; 0 otherwise.
 * @param throttle The THROTTLE a CONTROL exchange carries; 0 otherwise.
 * @return true while it may go on.
 */
bool node_srv_pol_keep(const node_srv_pol_t *p, const node_srv_out_t *out,
                       node_srv_x_t kind, uint16_t arm, uint16_t throttle);

/**
 * @brief Advance the clocks and say what to do now.
 * @param p      The state.
 * @param now_ms The clock, ms.
 * @param out    Receives what to do.
 */
void node_srv_pol_step(node_srv_pol_t *p, uint32_t now_ms, node_srv_out_t *out);

/**
 * @brief Whether the screen's ON may be sent now: RAIL 1 or a new
 *        PORT_WANT bit, after its 2s hold.
 * @param p      The state.
 * @param now_ms The clock, ms.
 * @return NODE_SRV_PW_OK, or why not.
 */
node_srv_pw_why_t node_srv_pol_power_on(const node_srv_pol_t *p, uint32_t now_ms);

/**
 * @brief An OFF from the screen (RAIL 0, PORT_WANT bits cleared) is owed:
 *        every read is given up for it until node_srv_pol_pw_off_done().
 * @param p The state.
 */
void node_srv_pol_pw_off(node_srv_pol_t *p);

/**
 * @brief The screen's OFF was answered.
 * @param p The state.
 */
void node_srv_pol_pw_off_done(node_srv_pol_t *p);

/**
 * @brief Take the events collected since the last call.
 * @param p The state.
 * @return NODE_SRV_EV_* bits.
 */
uint8_t node_srv_pol_events(node_srv_pol_t *p);

#ifdef __cplusplus
}
#endif
