/**
 * @file
 * @brief The SERVO screen's LIVE, SWEEP and RUDDER on a servo node port
 *        (NODE S1 to S9): the screen's commands (servo_cmd.h) turned into
 *        the node's ARM, SAFE and BENCH commands (RCNODE_OP_SRV_CMD) on
 *        the servo node's controller (srv_node.h).  Pure C, run by the
 *        task that owns the controller (the panel's `blec` task,
 *        firmware/panel/main/panel_snode.c); under the host suite
 *        (test_servo_node_link).
 *
 * A run on a node port is a session:
 *
 *     IDLE   no run: no CMD goes
 *     ASKED  the screen's ARM hold fired: srv_node_arm_roles() with
 *            LINK_ARM_SURFACE, which the bench's one state takes over
 *            (bench_pair.h): it sends the node's card or refuses
 *     ARMED  the node's frame reads ARMED: the screen drives the port
 *
 * The rules:
 *
 * - No CMD goes before ARMED, and none after the session ends: its end
 *   also drops a CMD the controller still holds for its writer
 *   (srv_node_cmd_drop()).  It ends
 *   on the screen's DISARM (SAFE to the node), a STOP or an error of the
 *   panel (the controller stands stopped or its stop count moved), the
 *   node's link not UP (no frame for SRV_STALE_MS, 500ms), the channel
 *   stream SNL_WIN_STALE_MS (300ms) old or not running, and the node's
 *   frame leaving ARMED.  A DISARM while ASKED closes the card with SAFE.
 * - ASKED turns ARMED on a frame that reads ARMED after one that read
 *   otherwise since the ask; a node that reads ARMED all along (held by
 *   ARM NODE) counts after SNL_SETTLE_MS (1000ms) with no SAFE handed to
 *   the controller since the ask, so a frame from before a SAFE still on
 *   its way is never taken for the run's ARMED.
 * - ASKED ends as refused when the bench's one state sent no card
 *   (srv_node_t's arms did not move) within SNL_CARD_SENT_MS (1000ms) of
 *   the ask, when the node's frame went from ARM ASK back to SAFE (the
 *   card closed without its hold), or at SNL_CARD_MS (11000ms, the
 *   pair's PAIR_CARD_MS).  The screen takes the refusal by the ask's
 *   stamp (servo_screen_arm_refused()); the band's line is the pair's.
 * - The output: a position, CENTER (the pulse it names, the trim in it;
 *   the profile's middle when it names none), RELEASE (the profile's
 *   middle), a
 *   sweep (servo_sweep.h, computed here every step and sent as CMDs) and
 *   HOLD.  SPEED (servo_cmd_t's slew_per_s, command units of the
 *   profile's range a second) is applied here.  The pulse goes to the
 *   node as 0 to RCNODE_CMD_MAX of the node channel's own CHAN_CFG range
 *   (snl_us_to_cmd()); a pulse past that range is held to its end.  The
 *   other 8 ports get RCNODE_CMD_NONE.
 * - A CMD goes only when its value changed, at most every SRV_CMD_MS
 *   (50ms); the controller sends none older than RCNODE_CMD_STALE_MS
 *   (150ms).  One it dropped unsent for its age (a write in flight that
 *   long) counts as not delivered: the value goes again with a new age.
 *   An unchanged output goes again every SNL_REFRESH_MS (100ms), so the
 *   node's IOmcu never lets a held position go at its 500ms timeout.
 * - The node taking no CMD for SRV_CMD_GAP_MS (450ms) while ARMED, or the
 *   bond lost under commands, ends the session as an error the controller
 *   counts (srv_node.h): SAFE to the node, and the panel's STOP latches.
 *   A bond lost with no command yet, or under a programming port, ends the
 *   session with SAFE.
 * - LIMIT RUN and RUDDER AUTO drive the port through the programming port
 *   of the node's IOmcu that holds its pin (snl_range_t's pport): no CMD
 *   goes.  An ARM first asks the port set up (snl_pulse()), with the node
 *   SAFE, and goes to the bench's one state once it is READY; a port
 *   REFUSED, or none within SNL_PREP_MS (1000ms), refuses the ARM.  While
 *   ARMED the output is the port's command, which the panel's `rio` task
 *   writes (rio_pulse.h); a port REFUSED then ends the session, SAFE to
 *   the node.
 * - At 50ms steps a sweep is 20 commands a second, so a sweep whose curve
 *   is shorter than SNL_SWEEP_PERIOD_MIN_MS (1000ms) is refused.  A
 *   refused sweep stops a running one, held where it is.  The running
 *   curve restated (same shape, rate, amplitude and dwell) under a new
 *   SPEED or range carries on at its phase.
 *
 * Every function of one session is called from one task.  Times are
 * unsigned differences of a free-running 32-bit ms clock.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "rio_pulse.h"
#include "servo_cmd.h"
#include "servo_sweep.h"
#include "srv_node.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Times and limits. @{ */
#define SNL_CARD_SENT_MS        1000u  /**< the pair's card handed out within this of the ask */
#define SNL_CARD_MS            11000u  /**< the card's whole wait: PAIR_CARD_MS */
#define SNL_PREP_MS             1000u  /**< a programming port is set up within this of the ask */
#define SNL_WIN_STALE_MS         300u  /**< a channel stream this old ends the session */
#define SNL_SETTLE_MS           1000u  /**< a node ARMED at the ask counts after this: PAIR_SAFE_SETTLE_MS */
#define SNL_SWEEP_PERIOD_MIN_MS 1000u  /**< the shortest sweep curve on a node port */
#define SNL_SWEEP_MHZ_MAX       1000u  /**< its rate: 1 cycle a second, thousandths */
/** @brief An unchanged output goes again this often: the node's IOmcu lets
 *         a channel go to its rest OUT_DEFAULT_TIMEOUT_MS (500ms) after its
 *         last write, so a held position or a sweep's dwell is written
 *         again well inside that. */
#define SNL_REFRESH_MS          100u
/** @} */

/** @brief Where the session stands. */
typedef enum {
    SNL_IDLE = 0, /**< no run */
    SNL_ASKED,    /**< ARM asked, the node not ARMED yet */
    SNL_ARMED,    /**< the node ARMED: the screen drives */
} snl_state_t;

/** @brief How the last session ended. */
typedef enum {
    SNL_END_NONE = 0, /**< none ended yet */
    SNL_END_DISARM,   /**< the screen's DISARM: SAFE sent */
    SNL_END_STOP,     /**< a STOP or an error of the panel */
    SNL_END_LINK,     /**< the node's link not UP */
    SNL_END_STREAM,   /**< the channel stream stale or not running */
    SNL_END_LEFT,     /**< the node's frame left ARMED */
    SNL_END_REFUSED,  /**< the ARM was not taken: no card, card closed,
                           timed out, or the controller refused it */
    SNL_END_PORT,     /**< another port's ARM: SAFE sent first */
    SNL_END_PULSE,    /**< the programming port took no command: SAFE sent */
    SNL_END_CMD,      /**< the node took no commands: the controller's error */
    SNL_END_BOND,     /**< the bond lost before a command: SAFE sent */
} snl_end_t;

/** @brief What drives the output while ARMED. */
typedef enum {
    SNL_DRV_REST = 0, /**< nothing commanded yet: no CMD */
    SNL_DRV_POS,      /**< a position, CENTER or RELEASE */
    SNL_DRV_SWEEP,    /**< the sweep's curve */
    SNL_DRV_HOLD,     /**< held where it is */
} snl_drive_t;

/** @brief The node channel's pulse range: CHAN_CFG MIN_US and MAX_US. */
typedef struct {
    bool     ok;     /**< read */
    uint16_t min_us; /**< a command of 0 */
    uint16_t max_us; /**< a command of RCNODE_CMD_MAX */
    uint8_t  pport;  /**< 1 + the programming port that drives the pin; 0 a
                          slot, by SRV_CMD */
} snl_range_t;

/** @brief The session.  Its members are private but for the tests. */
typedef struct {
    uint8_t     st;         /**< snl_state_t */
    uint8_t     port;       /**< 1 to 9: the run's port; 0 none */
    uint8_t     end;        /**< snl_end_t of the last end */
    uint32_t    ask;        /**< the ARM's stamp (servo_cmd_t ask) */
    uint32_t    ask_ms;     /**< when it was asked */
    uint8_t     pport;      /**< snl_range_t's, as the ARM found it */
    bool        prep;       /**< ASKED: the port is being set up */
    uint32_t    pulse_seq;  /**< the port's asks, counted */
    uint8_t     pulse_st;   /**< rio_pulse_st_t of the last */
    uint32_t    arm_ms;     /**< when the bench's one state was asked */
    uint32_t    arms;       /**< the controller's arms at the ask */
    bool        card;       /**< a card went since the ask */
    bool        seen_ask;   /**< a frame read ARM ASK since the ask */
    bool        seen_off;   /**< a frame read other than ARMED since the ask */
    uint32_t    safes;      /**< the controller's safes at the ask */
    uint32_t    stop_seq;   /**< the controller's stop_seq at the ask */
    uint32_t    cmd_gaps;   /**< the controller's cmd_gaps at the ask */
    uint32_t    refused;    /**< the stamp of the last ARM refused */
    uint32_t    refusals;   /**< ARMs refused, counted */
    snl_range_t range;      /**< the node channel's range */
    uint8_t     drv;        /**< snl_drive_t */
    uint16_t    want_us;    /**< SNL_DRV_POS: the pulse asked */
    uint16_t    cmd_min_us; /**< the profile's range, from the command; */
    uint16_t    cmd_max_us; /**< 0 for none: the node channel's */
    uint16_t    slew_per_s; /**< SPEED: units of that range a second, 0 at once */
    int32_t     at_mu;      /**< the output, thousandths of a unit (0 to
                                 1,000,000 across the range) */
    bool        at_set;     /**< at_mu holds a value */
    uint32_t    at_ms;      /**< when it was last moved */
    sweep_t     sw;         /**< the sweep */
    uint16_t    start_seq;  /**< the sweep command acknowledged last */
    uint32_t    start_ms;   /**< its curve's phase 0 */
    uint8_t     start_from; /**< servo_sweep_from_t */
    uint32_t    starts;     /**< sweep starts acknowledged, counted */
    uint16_t    pause_seq;  /**< the HOLD acknowledged last */
    uint32_t    kept_ms;    /**< its curve's phase */
    uint32_t    helds;      /**< HOLDs acknowledged, counted */
    bool        sent_any;   /**< a CMD went in this session */
    uint16_t    sent;       /**< its value, 0 to RCNODE_CMD_MAX */
    uint32_t    sent_ms;    /**< when */
    uint32_t    cmds;       /**< CMDs handed to the controller, counted */
    uint32_t    resends;    /**< handed CMDs the controller dropped unsent
                                 (150ms old), handed again, counted */
    uint32_t    safes_sent; /**< SAFEs handed to the controller, counted */
} snl_t;

/**
 * @brief Clear: IDLE, nothing driven.
 * @param l The session; NULL does nothing.
 */
void snl_init(snl_t *l);

/**
 * @brief A pulse as the node's command: its share of [@p min_us,
 *        @p max_us] in 0 to RCNODE_CMD_MAX, rounded, held to the ends.
 * @param us     The pulse, µs.
 * @param min_us The range's low end, us.
 * @param max_us Its high end; not above @p min_us: 500 (the middle).
 * @return The command.
 */
uint16_t snl_us_to_cmd(uint16_t us, uint16_t min_us, uint16_t max_us);

/**
 * @brief Whether a sweep of @p mhz is too fast for a node port: its curve
 *        shorter than SNL_SWEEP_PERIOD_MIN_MS, mhz over SNL_SWEEP_MHZ_MAX.
 * @param mhz Cycles a second, thousandths.
 * @return true when refused.
 */
bool snl_sweep_too_fast(uint16_t mhz);

/**
 * @brief Whether a session in state @p st needs the render loop watched
 *        (frame_watch.h): ASKED or ARMED.  A node run steps on the `blec`
 *        task whatever the screen does, so a render loop that stands still
 *        for FRAME_WATCH_MS (1000ms) must STOP it as it STOPs a local run;
 *        the STOP ends the session (SAFE to the node).
 * @param st snl_state_t.
 * @return true while the session asks or runs.
 */
bool snl_watched(uint8_t st);

/**
 * @brief Whether the bench counts as live for the M5Stack Dial's loss
 *        (dial_ctl_step()'s armed, error_bench_t's live): the local bench
 *        ARMED or arming, or a servo node run that the Dial drives asking
 *        or running (snl_watched(), panel_snode_watched()).  A loss while
 *        live is an error: every output off and the STOP, which ends the
 *        node run, SAFE to the node.
 * @param local_live The local bench is ARMED, or a switch to ARMED waits.
 * @param node_run   A node run asks, runs, or has commands owed.
 * @return true when a Dial loss is an error.
 */
bool snl_dial_live(bool local_live, bool node_run);

/**
 * @brief Whether the servo counts as ARMED for the screen and the Dial: for
 *        a local target the local bench's servo outputs; for every target
 *        a session ARMED on any node port, so an output that is on is never
 *        shown SAFE and DISARM is offered.
 * @param local  The local servo outputs are ARMED.
 * @param target 0 for local, else the node port, 1 to 9.
 * @param st     The session's snl_state_t.
 * @return true when ARMED.
 */
bool snl_servo_armed(bool local, unsigned target, uint8_t st);

/**
 * @brief Whether a command handed over to the node session may be taken
 *        as the touch stream stands now: every command but ARM, and an
 *        ARM the render loop posted with no gesture dropped since and no
 *        loss notice it had not consumed (arm_watch_take_ok(), the check a
 *        local ARM passes).
 * @param cmd       The command; NULL gives false.
 * @param gen_stamp The render loop's loss count stamped on it.
 * @param gen_now   That count now.
 * @param notice    The last loss notice queued; 0 none.
 * @param consumed  The last touch event the render loop had consumed when
 *                  it posted the command; 0 none.
 * @return true when it may be taken.
 */
bool snl_touch_ok(const servo_cmd_t *cmd, uint32_t gen_stamp,
                  uint32_t gen_now, uint32_t notice, uint32_t consumed);

/**
 * @brief An ARM refused before it reached the session (snl_touch_ok()):
 *        counted and stamped as a refusal, the screen told as for any
 *        other; nothing is asked of the node and a session stands as it is.
 * @param l   The session; NULL does nothing.
 * @param ask The ARM's stamp.
 */
void snl_refuse(snl_t *l, uint32_t ask);

/**
 * @brief Whether a command that finds the command ring full is kept as a
 *        DISARM owed rather than dropped: a DISARM, a refused sweep, and
 *        every command that ends or holds a running sweep (HOLD, RELEASE,
 *        one with ends_sweep).  The session then ends, SAFE to the node,
 *        rather than going on with a curve the screen shows ended.
 * @param cmd     The command; NULL gives false.
 * @param refused A SWEEP refused before it was queued.
 * @return true when a full ring ends the session for it.
 */
bool snl_full_ring_disarms(const servo_cmd_t *cmd, bool refused);

/**
 * @brief The node channel's range for the port; a later one replaces it,
 *        except while a session drives a programming port, which keeps the
 *        range it was set up with.
 * @param l The session; NULL does nothing.
 * @param r The range; NULL is unread.
 */
void snl_set_range(snl_t *l, const snl_range_t *r);

/**
 * @brief One command of the screen for node port @p port.
 *
 * ARM: SAFE first while another port's session stands, then
 * srv_node_arm_roles() with LINK_ARM_SURFACE; refused at once without the
 * channel stream or when the controller refuses.  DISARM: SAFE to the
 * node while a session stands (ASKED or ARMED), and the session ends.
 * The drive commands count only while ARMED on @p port.
 * @param l      The session.
 * @param cmd    The command; NULL does nothing.
 * @param port   The target's node port, 1 to 9; another value refuses an
 *               ARM and is ignored otherwise.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 */
void snl_post(snl_t *l, const servo_cmd_t *cmd, unsigned port,
              srv_node_t *c, uint32_t now_ms);

/**
 * @brief Advance to @p now_ms: the session's watch, then the output and
 *        the CMD due.  Call at least every 10ms, before the controller's
 *        srv_node_panel() of the same pass.
 * @param l      The session.
 * @param c      The controller; NULL ends a session as SNL_END_LINK.
 * @param now_ms The clock, ms.
 */
void snl_step(snl_t *l, srv_node_t *c, uint32_t now_ms);

/**
 * @brief What the session asks of its programming port now.
 * @param l   The session.
 * @param out Receives it: off without a session, and for a slot's.
 */
void snl_pulse(const snl_t *l, rio_pulse_ask_t *out);

/**
 * @brief Where the port stands (rio_pulse_state()), before snl_step().
 * @param l   The session; NULL does nothing.
 * @param seq The ask it is of; another than the last is passed by.
 * @param st  rio_pulse_st_t.
 */
void snl_pulse_state(snl_t *l, uint32_t seq, uint8_t st);

/**
 * @brief The session's state.
 * @param l The session; NULL is SNL_IDLE.
 * @return snl_state_t.
 */
snl_state_t snl_state(const snl_t *l);

/**
 * @brief The command the output is at, 0 to RCNODE_CMD_MAX of the node
 *        channel's range, as the next CMD would carry it.
 * @param l The session; NULL reads RCNODE_CMD_NONE.
 * @return It; RCNODE_CMD_NONE without a range or before a command.
 */
uint16_t snl_output(const snl_t *l);

#ifdef __cplusplus
}
#endif
