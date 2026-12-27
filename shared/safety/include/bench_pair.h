/**
 * @file
 * @brief One bench state across the panel's own IOmcu (LOCAL) and the
 *        servo node's IOmcu (NODE): who may ARM what, in which order, and
 *        which of the node's reports is an error of the bench.
 *
 * Pure C: the caller hands in, once a pass of the control task, the local
 * arming state (pair_local_t) and the node as its frames last showed it
 * (pair_node_t), and performs the actions it gets back (pair_act_t).  The
 * local arm itself stays arming.h's: this module asks it for an arm and
 * reads what became of it.  Nothing here writes to either IOmcu.
 *
 * States (bench_pair_state()):
 *
 *     IDLE    the pair holds no ARM of the node; the local bench arms and
 *             switches to SAFE as it always does
 *     CARD    SRV_ARM sent, the node's card waits for its 2s hold
 *     LOCAL   the node ARMED; the run's local arm asked, not taken yet
 *     POWER   both ARMED; the run's rail and ports asked on, RUN not read
 *     ARMED   every IOmcu the run uses ARMED, the run's power on
 *     ACCEPT  SRV_ACCEPT sent, the node's accept card waits
 *
 * The rules (docs/Safety.md, "Two IOmcus"):
 *
 * - ARM (bench_pair_arm()) is taken only with every IOmcu the run uses
 *   ready: the node up (a frame within SRV_STALE_MS), its channel
 *   stream running with a packet within PAIR_WIN_STALE_MS, its IOmcu taken
 *   and present, its board 3 or 4 (board 4 for a run of a merged screen),
 *   no panel STOP.  A run that switches the node's rail or a port on
 *   needs the set point the node reports (pair_node_t's set_mv) read,
 *   PAIR_RAIL_MAX_MV or less, and equal to the run's.  A refusal writes
 *   nothing.
 * - The node arms first.  One SRV_ARM a hold; none while its card waits,
 *   none when the node is held ARMED for the roles the run needs.  The
 *   local arm follows the node's ARMED; the run's rail and ports follow
 *   both.
 * - A run that needs the node while the local bench is ARMED is refused:
 *   DISARM first.  A local run while the node is held ARMED adds the local
 *   arm and leaves the node ARMED.  A run that needs other node roles takes
 *   the node to SAFE and opens the card again with the union of the roles.
 * - Every switch to SAFE takes both (bench_pair_disarm()): SRV_SAFE, the
 *   local DISARM and an OFF of the power the ARM switched on, in one call.
 *   A local arm refused after the node's ARMED is SRV_SAFE and that OFF.
 * - The card is given up PAIR_CARD_MS (11000ms) after the SRV_ARM: the node
 *   closes it at 10000ms, checked before an ARMED is taken.  ASK END,
 *   ARM FAILED, a STOP or PANEL LOST on the node, the node going stale or a
 *   panel stop during the wait end it too; every end writes SRV_SAFE.
 * - The rail must read RUN with the run's ports on within PAIR_RUN_MS
 *   (3000ms) of the acknowledged POWER ON write: 3000ms or more is an
 *   error, and so is an ON not acknowledged within PAIR_PW_ACK_MS.
 * - While the node is involved (held ARMED by the pair, or its last frame
 *   showed an output live), each of these is one error: a STOP, KEEPALIVE
 *   or IOmcu loss on the node, ARM FAILED, ARMED left without the panel's
 *   SAFE, a new TRIPPED bit, a new FAULTS bit while ARMED, STATE FAULT, the
 *   run's rail or port switched off, a THROTTLE aged out (the frame's
 *   flag set where the last frame had it clear).  A STOP taken on the node
 *   while the local bench is ARMED is one error as well.  A STOP the panel
 *   caused is none.  A stall stop on the node (PAIR_EV_STALL) is one error
 *   while the node is involved or the local bench is ARMED, whatever the
 *   panel's own stops: the panel never causes one.
 * - A frame that reads ARMED while the pair holds no ARM of the node is
 *   SRV_SAFE and one error; frames within PAIR_SAFE_SETTLE_MS of the
 *   panel's own SAFE or stop are the node catching up and no error.
 * - A measuring run's channel stream may be late (a gap of 2 periods plus
 *   PAIR_WIN_LATE_ADD_MS) once in PAIR_LATE_WINDOW_MS; a second late gap
 *   within it is an error.  A stream stale for PAIR_WIN_STALE_MS while the
 *   node is ARMED is the node controller's error (srv_node.h), not this
 *   module's.
 *
 * Times are unsigned differences of a free-running 32-bit ms clock.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Times and limits. @{ */
#define PAIR_CARD_MS        11000u /**< card given up: the node's 10000ms plus 1000ms */
#define PAIR_RUN_MS          3000u /**< rail RUN and ports on after the acknowledged ON */
#define PAIR_PW_ACK_MS       1000u /**< a POWER ON write acknowledged within this */
#define PAIR_WIN_STALE_MS     300u /**< a channel packet older than this: the stream is stale */
#define PAIR_WIN_PERIOD_MS     50u /**< the stream's period at 1 step */
#define PAIR_WIN_LATE_ADD_MS   50u /**< late at 2 periods plus this */
#define PAIR_LATE_WINDOW_MS 10000u /**< one late gap rides in this window */
#define PAIR_SAFE_SETTLE_MS  1000u /**< the node's ARMED after the panel's SAFE or stop */
#define PAIR_RAIL_MAX_MV     6000u /**< the highest rail set point ARM switches on */
/** @} */

/** @brief pair_act_t's power target: the rail, beside the ports' bits 0 to
 *         8. */
#define PAIR_PW_RAIL  0x8000u
/** @brief The node's ports, S1 to S9. */
#define PAIR_PW_PORTS 0x01FFu

/** @brief The node's frame's arm field, as the pair reads it. */
typedef enum {
    PAIR_NARM_SAFE = 0,  /**< SAFE */
    PAIR_NARM_ASK,       /**< SAFE; the ARM card waits */
    PAIR_NARM_SWITCHING, /**< switching to ARMED: its pass-through may drive */
    PAIR_NARM_ARMED,     /**< ARMED */
} pair_narm_t;

/** @brief The node's frame's panel field: the node's view of the panel. */
typedef enum {
    PAIR_NPANEL_NONE = 0, /**< no KEEPALIVE since the node started */
    PAIR_NPANEL_LINKED,   /**< a KEEPALIVE, no latch */
    PAIR_NPANEL_LOST,     /**< latched: PANEL LOST */
    PAIR_NPANEL_STOPPED,  /**< latched: STOP */
} pair_npanel_t;

/** @brief The node's events, as RCNODE_T_SRV carries them. @{ */
#define PAIR_EV_STOP       0x01u /**< a STOP taken */
#define PAIR_EV_KA_LOST    0x02u /**< KEEPALIVE older than 300ms */
#define PAIR_EV_BLE_LOST   0x04u /**< the link ended */
#define PAIR_EV_IOMCU_LOST 0x08u /**< its IOmcu silent 1000ms */
#define PAIR_EV_ARM_FAILED 0x10u /**< a switch to ARMED given up or refused */
#define PAIR_EV_ARMED      0x20u /**< the IOmcu took the arming frame */
#define PAIR_EV_ASK_END    0x40u /**< a card closed without its hold */
#define PAIR_EV_STALL      0x80u /**< a stall stop: STOP latched, every output off */
/** @} */

/** @brief board 4's POWER STATE as the pair reads it. @{ */
#define PAIR_PW_STATE_NONE  0xFFu /**< not read */
#define PAIR_PW_STATE_RUN   8u    /**< the rail at its set point */
#define PAIR_PW_STATE_FAULT 10u   /**< stopped with a reason */
/** @} */

/** @brief The node as its frames last showed it. */
typedef struct {
    bool     up;          /**< linked, INFO taken, a frame within SRV_STALE_MS, srv_node.h */
    bool     win_on;      /**< the channel stream runs */
    uint8_t  win_steps;   /**< its period in steps of PAIR_WIN_PERIOD_MS: 1 or 2 */
    uint32_t win_age_ms;  /**< the last channel packet's age; UINT32_MAX none */
    uint32_t frames;      /**< frames taken, counted: a change is a new frame */
    uint8_t  panel;       /**< pair_npanel_t */
    uint8_t  arm;         /**< pair_narm_t */
    bool     iomcu;       /**< its IOmcu taken and answering */
    bool     accepted;    /**< this link was accepted on the node */
    bool     accept_ask;  /**< the accept card waits */
    bool     accept_free; /**< it accepts this link without its card */
    bool     ka_stop;     /**< the last KEEPALIVE it took carried STOP */
    bool     rail;        /**< POWER RAIL reads 1 */
    uint8_t  board;       /**< its IOmcu's board: 3 or 4, 0 none */
    uint16_t faults;      /**< its IOmcu's STATUS FAULTS */
    bool     hb_known;    /**< the node read its IOmcu's STATUS and the IOmcu
                               answers (RCNODE_SF_HB_KNOWN): hb_seen is valid;
                               false from an older node */
    bool     hb_seen;     /**< with hb_known: the IOmcu sees the heartbeat
                               alive (STATUS FAULTS bit 4 clear) */
    uint16_t tripped;     /**< POWER TRIPPED */
    uint16_t port_on;     /**< POWER PORT_ON, bit k port k */
    uint8_t  pw_state;    /**< board 4's STATE; PAIR_PW_STATE_NONE unread */
    uint8_t  events;      /**< PAIR_EV_* since the last pass */
    uint8_t  arm_why;     /**< the frame's arm_why, RCNODE_ARMWHY_*: why the
                               node's last ARM failed; 0 none or an older node */
    uint32_t pw_acks;     /**< POWER ON writes the node acknowledged, counted */
    uint16_t set_mv;      /**< the rail's set point as the node reports it,
                               mV; 0 unread */
    bool     thr_aged;    /**< a THROTTLE aged out on the node and was
                               written as 0; latched there until a THROTTLE
                               of 0, the next ARM or the link's end */
    bool     off_late;    /**< the node has not taken an OFF for 1000ms
                               (srv_node_off_late()), also while not up: no
                               ARM and no ACCEPT */
    bool     bonded;      /**< the link is bonded (srv_node_bonded()): the
                               panel's own writes, ACCEPT among them, go */
} pair_node_t;

/** @brief The local bench. */
typedef struct {
    bool     armed;    /**< the local bank is ARMED */
    bool     arming;   /**< a local arm waits */
    bool     stopped;  /**< a STOP latched, or touch dead */
    uint32_t stops;    /**< stops and errors counted (the node's stop_seq) */
    bool     latched;  /**< a STOP latched: it ends by a person's hold */
} pair_local_t;

/** @brief What a run asks of the two IOmcus. */
typedef struct {
    uint8_t  local_roles; /**< the local arm's roles; 0: no local arm */
    uint16_t node_roles;  /**< the SRV_ARM value (LINK_ARM_*); 0: no node */
    bool     board4;      /**< a run of a merged screen: board 4 only */
    bool     measure;     /**< the run judges the channel stream's gaps */
    uint16_t rail_mv;     /**< the rail's set point the ARM switches on, mV;
                               0: the ARM switches no rail */
    uint16_t ports;       /**< the node ports the ARM switches on, bit k
                               port k */
} pair_need_t;

/** @brief Why an ARM or an ACCEPT was not taken, or how a wait ended. */
typedef enum {
    PAIR_OK = 0,        /**< taken */
    PAIR_WAITING,       /**< a wait for this runs already: nothing written */
    PAIR_BUSY,          /**< the other card waits */
    PAIR_NO_NODE,       /**< the node is not up */
    PAIR_NO_STREAM,     /**< no channel stream, or its packet is stale */
    PAIR_NO_IOMCU,      /**< the node's IOmcu is not taken or is lost */
    PAIR_BOARD,         /**< the node's board does not take this run */
    PAIR_STOPPED,       /**< the panel stands stopped */
    PAIR_LOCAL_FIRST,   /**< the local bench is ARMED: DISARM first */
    PAIR_RAIL_MV,       /**< the rail's set point is over PAIR_RAIL_MAX_MV */
    PAIR_NONE,          /**< the run names no IOmcu */
    PAIR_CARD_END,      /**< the card closed without its hold */
    PAIR_CARD_TIMEOUT,  /**< no answer within PAIR_CARD_MS */
    PAIR_CARD_LOST,     /**< the node went stale or its link ended */
    PAIR_CARD_STOP,     /**< a panel stop or DISARM ended the wait */
    PAIR_LOCAL_REFUSED, /**< the local arm was refused after the node's ARMED */
    PAIR_OFF_LATE,      /**< the node has not taken an OFF: an output of it can
                             be on */
} pair_why_t;

/** @brief The last error's kind. */
typedef enum {
    PAIR_ERR_NONE = 0,   /**< no error yet */
    PAIR_ERR_NODE_STOP,  /**< a STOP taken on the node */
    PAIR_ERR_NODE_LOST,  /**< the node latched PANEL LOST */
    PAIR_ERR_IOMCU,      /**< the node's IOmcu went silent */
    PAIR_ERR_ARM_FAILED, /**< the node gave a switch to ARMED up */
    PAIR_ERR_LEFT,       /**< the node left ARMED without the panel's SAFE */
    PAIR_ERR_UNASKED,    /**< the node ARMED without the pair's ARM */
    PAIR_ERR_TRIP,       /**< a new TRIPPED bit */
    PAIR_ERR_FAULT,      /**< a new FAULTS bit, or STATE FAULT */
    PAIR_ERR_POWER_OFF,  /**< the run's rail or port went off */
    PAIR_ERR_RUN_LATE,   /**< no RUN within PAIR_RUN_MS, or the ON unacknowledged */
    PAIR_ERR_WIN_LATE,   /**< a second late gap within PAIR_LATE_WINDOW_MS */
    PAIR_ERR_STALL,      /**< a stall stop on the node */
    PAIR_ERR_THR_AGED,   /**< a THROTTLE aged out on the node */
} pair_err_t;

/** @brief The pair's state. */
typedef enum {
    PAIR_IDLE = 0, /**< no ARM of the node held */
    PAIR_CARD,     /**< the node's ARM card waits */
    PAIR_LOCAL,    /**< the node ARMED, the local arm asked */
    PAIR_POWER,    /**< both ARMED, the run's power asked on */
    PAIR_ARMED,    /**< every IOmcu the run uses ARMED */
    PAIR_ACCEPT,   /**< the node's accept card waits */
} pair_state_t;

/** @brief What the band's arm chip adds for the node (ui_band.h). */
typedef enum {
    PAIR_CHIP_NONE = 0, /**< nothing: the local chip as it is */
    PAIR_CHIP_CONFIRM,  /**< CONFIRM ON NODE: a card waits */
    PAIR_CHIP_NODE,     /**< + NODE, or ARMED NODE: the node drives */
    PAIR_CHIP_LOST,     /**< NODE LOST: the latched STOP is a node's error */
    PAIR_CHIP_RAIL,     /**< NODE RAIL ON: SAFE, the node's rail on */
    PAIR_CHIP_PORT,     /**< NODE PORT ON: SAFE, a node port on, the rail off */
} pair_chip_t;

/** @brief What the caller does, this pass, in this order. */
typedef struct {
    bool     srv_safe;     /**< write SRV_SAFE (closes an open card) */
    bool     power_off;    /**< switch pw_off off on the node */
    uint16_t pw_off;       /**< PAIR_PW_RAIL and port bits */
    bool     local_disarm; /**< ask the local DISARM */
    bool     srv_arm;      /**< write SRV_ARM with arm_roles */
    uint16_t arm_roles;    /**< LINK_ARM_* */
    bool     srv_accept;   /**< write SRV_ACCEPT */
    bool     local_arm;    /**< ask the local arm for local_roles */
    uint8_t  local_roles;  /**< its roles */
    bool     power_on;     /**< switch pw_on on: after the ARM's hold */
    uint16_t pw_on;        /**< PAIR_PW_RAIL and port bits */
    bool     error;        /**< an error counted this pass */
    bool     refused;      /**< a wait ended without its ARM or ACCEPT */
} pair_act_t;

/** @brief The pair.  Its members are private but for the tests. */
typedef struct {
    pair_state_t st;        /**< the state */
    uint32_t     t;         /**< when it was entered */
    pair_need_t  need;      /**< the run under way, as asked; roles holds
                                 the union of its node roles */
    uint16_t     roles;     /**< the node roles held, or asked in CARD */
    uint16_t     pw_mask;   /**< what the ARM switched on */
    uint16_t     pw_want;   /**< what POWER asked */
    bool         pw_acked;  /**< the ON was acknowledged */
    uint32_t     pw_ack_ms; /**< when */
    uint32_t     pw_acks;   /**< the node's count when it was asked */
    bool         init;      /**< the first pass took the counts */
    uint32_t     stops;     /**< the local count last seen */
    uint32_t     stop_ms;   /**< the last local stop's pass */
    bool         settle;    /**< a SAFE or stop of the panel is settling */
    uint32_t     settle_ms; /**< since when */
    bool         seen_safe; /**< the card's wait saw the node SAFE or asking */
    bool         card_linked; /**< the card's wait saw the node LINKED */
    bool         was_stopped; /**< the local bench stood stopped last pass */
    bool         stop_told; /**< the node's STOPPED was answered by a STOP
                                 latched here (accept_free) */
    uint32_t     frames;    /**< the node's count last seen */
    uint8_t      last_panel; /**< the last frame's panel field */
    uint8_t      last_arm;  /**< its arm field */
    bool         last_live; /**< it showed an output live */
    uint16_t     last_tripped; /**< its TRIPPED */
    uint16_t     last_faults;  /**< its FAULTS */
    uint8_t      last_pw;   /**< its STATE */
    bool         last_thr;  /**< its throttle age-out flag */
    bool         episode;   /**< an error was counted: no more until the
                                 node is uninvolved again */
    bool         late_any;  /**< a late gap rode */
    uint32_t     late_ms;   /**< when */
    bool         in_gap;    /**< the stream is late now */
    uint32_t     lates;     /**< late gaps that rode, counted */
    uint32_t     errors;    /**< errors, counted */
    pair_err_t   err;       /**< the last */
    uint8_t      err_why;   /**< the node's arm_why when err is PAIR_ERR_ARM_FAILED
                                 was raised; 0 for every other error */
    bool         lost;      /**< the last error was a loss of the node */
    uint32_t     refusals;  /**< ARMs and ACCEPTs not taken, counted */
    pair_why_t   why;       /**< the last refusal's reason */
    uint8_t      why_arm;   /**< the node's arm_why when why is PAIR_CARD_END and
                                 the node's events carried ARM failed; 0 for every
                                 other refusal */
    uint32_t     arms;      /**< SRV_ARM writes asked */
    uint32_t     accepts;   /**< SRV_ACCEPT writes asked */
} bench_pair_t;

/**
 * @brief Clear: IDLE, no error.
 * @param p The pair; NULL does nothing.
 */
void bench_pair_init(bench_pair_t *p);

/**
 * @brief The node's readiness for a run, step 1 of the ARM.
 * @param need  The run.
 * @param local The local bench.
 * @param node  The node.
 * @return PAIR_OK, or the first reason it is not ready.
 */
pair_why_t bench_pair_ready(const pair_need_t *need, const pair_local_t *local,
                            const pair_node_t *node);

/**
 * @brief ARM, after the screen's 2s hold.  A run without the node is the
 *        local arm alone: act's local_arm, nothing else.
 * @param p      The pair.
 * @param need   The run.
 * @param local  The local bench.
 * @param node   The node.
 * @param now_ms The clock, ms.
 * @param act    Receives the actions; cleared first.
 * @return PAIR_OK when taken; PAIR_WAITING with nothing written while the
 *         card for it waits; else why not, counted in refusals.
 */
pair_why_t bench_pair_arm(bench_pair_t *p, const pair_need_t *need,
                          const pair_local_t *local, const pair_node_t *node,
                          uint32_t now_ms, pair_act_t *act);

/**
 * @brief The accept card (SRV_ACCEPT): the node takes this link and ends
 *        its latch without arming.
 * @param p      The pair.
 * @param local  The local bench.
 * @param node   The node.
 * @param now_ms The clock, ms.
 * @param act    Receives the actions; cleared first.
 * @return PAIR_OK when SRV_ACCEPT goes, or when the link stands accepted
 *         and unlatched (nothing written); PAIR_WAITING while its card
 *         waits; else why not, counted in refusals.
 */
pair_why_t bench_pair_accept(bench_pair_t *p, const pair_local_t *local,
                             const pair_node_t *node, uint32_t now_ms,
                             pair_act_t *act);

/**
 * @brief Every switch to SAFE, from either side, on the press: SRV_SAFE
 *        when the node is or may be ARMED or a card is open, the local
 *        DISARM when the local bench is ARMED or arming, the OFF of what
 *        the ARM switched on; IDLE.
 * @param p      The pair.
 * @param local  The local bench.
 * @param node   The node.
 * @param now_ms The clock, ms.
 * @param act    Receives the actions; cleared first.
 */
void bench_pair_disarm(bench_pair_t *p, const pair_local_t *local,
                       const pair_node_t *node, uint32_t now_ms,
                       pair_act_t *act);

/**
 * @brief Whether a local switch to SAFE (a DISARM, a run's end, a leave)
 *        takes the node too: with the local bench ARMED or arming, or the
 *        pair in an ARM's sequence, or holding the node for a run that
 *        armed the local bench as well.  A node ARMED alone (ARM NODE)
 *        stays ARMED through a SAFE bench's leave.
 * @param p     The pair; NULL is false.
 * @param local The local bench; NULL is false.
 * @return true when the caller follows with bench_pair_disarm().
 */
bool bench_pair_local_safe(const bench_pair_t *p, const pair_local_t *local);

/**
 * @brief The node controller's own error (srv_node_errors(): the node
 *        lost with an output live, its stream stale while ARMED): IDLE,
 *        the band's NODE LOST until the stop is reset.
 * @param p      The pair; NULL does nothing.
 * @param now_ms The clock, ms.
 */
void bench_pair_lost(bench_pair_t *p, uint32_t now_ms);

/**
 * @brief One pass: the waits, the node's reports, the errors.
 * @param p      The pair.
 * @param local  The local bench.
 * @param node   The node.
 * @param now_ms The clock, ms.
 * @param act    Receives the actions; cleared first.
 */
void bench_pair_step(bench_pair_t *p, const pair_local_t *local,
                     const pair_node_t *node, uint32_t now_ms,
                     pair_act_t *act);

/**
 * @brief What the band's arm chip adds, from the two reported states.  A word
 *        for the band alone: one word hides another, so a screen takes its
 *        state from bench_pair_waits() or bench_pair_quiet().
 * @param p     The pair; NULL is PAIR_CHIP_NONE.
 * @param local The local bench.
 * @param node  The node.
 * @return The chip.
 */
pair_chip_t bench_pair_chip(const bench_pair_t *p, const pair_local_t *local,
                            const pair_node_t *node);

/** @brief The node's card and its ARM, as a screen that waits on them reads
 *         them. */
typedef enum {
    PAIR_WAITS_NONE = 0, /**< no card waits, the node does not drive */
    PAIR_WAITS_CARD,     /**< a card of the node waits */
    PAIR_WAITS_ARMED,    /**< the node drives */
} pair_waits_t;

/**
 * @brief Whether a card of the node waits, or the node drives: the state
 *        itself, whatever word the band shows (bench_pair_chip() names power
 *        that is on before a card).
 * @param p     The pair; NULL is PAIR_WAITS_NONE.
 * @param local The local bench.
 * @param node  The node.
 * @return It; PAIR_WAITS_NONE under the STOP of a node's error.
 */
pair_waits_t bench_pair_waits(const bench_pair_t *p,
                              const pair_local_t *local,
                              const pair_node_t *node);

/**
 * @brief Whether nothing of the node is on, waits or failed: no output, no
 *        rail, no port, no card and no STOP of its error.
 * @param p     The pair; NULL is quiet.
 * @param local The local bench.
 * @param node  The node.
 * @return true while nothing of it is.
 */
bool bench_pair_quiet(const bench_pair_t *p, const pair_local_t *local,
                      const pair_node_t *node);

/**
 * @brief Add the node's actions of @p next to @p into, for a caller that
 *        hands them to another task in batches and performs them in
 *        pair_act_t's order: SAFE, OFF, ARM, ACCEPT, ON.  A later SAFE
 *        drops an earlier ARM, ACCEPT and ON; a later OFF drops an earlier
 *        ON of the same targets.  The local actions, error and refused are
 *        not added.
 * @param into The batch; NULL does nothing.
 * @param next The actions after it; NULL does nothing.
 */
void bench_pair_merge(pair_act_t *into, const pair_act_t *next);

/** @brief The state.  @param p The pair; NULL is IDLE.
 *  @return A pair_state_t, PAIR_IDLE for NULL. */
pair_state_t bench_pair_state(const bench_pair_t *p);

/** @brief Errors counted.  @param p The pair; NULL reads 0.
 *  @return The errors since the start, 0 for NULL. */
uint32_t bench_pair_errors(const bench_pair_t *p);

/**
 * @brief The late gaps of the channel stream that rode, counted: the run's
 *        CSV and report mark them.
 * @param p The pair; NULL reads 0.
 * @return The count.
 */
uint32_t bench_pair_lates(const bench_pair_t *p);

#ifdef __cplusplus
}
#endif
