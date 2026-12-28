/**
 * @file
 * @brief The servo node's controller on the panel: the servo role's handler
 *        on the rcnode central (rnode_ctl.h) with its scan
 *        (RNODE_SCAN_MAKER), the 26-byte RCNODE_T_SRV frames of
 *        protocols/rcnode taken from STREAM with the node's STATUS among
 *        them, and the panel's writes: the keep-alive that lets the node's
 *        heartbeat wire edge, STOP, ARM, SAFE and LANG.  Pure C: the
 *        panel's `blec` task (firmware/panel/main/panel_srv.c) hands in the
 *        host stack's events and the panel's state, and performs the
 *        actions.
 *
 * The rules it holds (docs/Nodes.md, "The panel and the servo node"):
 *
 * - The panel's liveness is the node's heartbeat.  A KEEPALIVE
 *   (RCNODE_OP_SRV_KA) goes every SRV_KA_MS (50ms) while a linked node's
 *   INFO stands and the panel is alive: the control task's last pass is
 *   younger than SRV_ALIVE_MS (100ms) (srv_node_panel()).  A write
 *   completes in one or more connection intervals: when it takes 50ms or
 *   more a KEEPALIVE is due again at every completion, so an ARM or LANG
 *   owed goes first while the last KEEPALIVE is younger than
 *   SRV_KA_SLACK_MS (150ms) and carried the STOP flag the panel now
 *   wants.  A panel that
 *   stops passing, restarts or loses the link sends none, and the node
 *   latches PANEL LOST 300ms after the last one (NODE_SRV_KA_MS).
 * - While the panel stands stopped (a STOP latched, touch dead) each
 *   KEEPALIVE carries RCNODE_KA_STOP: the node latches STOP and edges no
 *   heartbeat.
 * - Every new stop and every error of the panel (srv_node_panel()'s
 *   stop_seq) owes one RCNODE_OP_SRV_STOP, the first write to go: before a
 *   KEEPALIVE, an ARM or a SAFE.  It waits only for a write in flight.
 * - ARM (srv_node_arm()) follows the page's 2s hold and is taken only
 *   with the node's frames current, the panel alive and not stopped; the
 *   node checks its own rules (node_srv_policy.h) and ends its latch with
 *   it.  SAFE (srv_node_safe()) is owed on the press, whatever the node
 *   shows.  A STOP owed drops an ARM owed.
 * - A node that showed an output live (ARMED or a switch to it, RAIL on,
 *   a port on, a RAIL ON under way) and whose link then ends or whose
 *   frames go stale for SRV_STALE_MS (500ms) counts one error
 *   (srv_node_errors()): the panel takes it as every other error.
 * - A scan while the bench is ARMED is refused (SRV_SCAN_ARMED); one that
 *   runs at the switch to ARMED is stopped.  A scan lists a device whose
 *   manufacturer data names the servo role (RCNODE_ROLE_SERVO, 3).
 * - Frames count only from a node whose INFO, read once after each
 *   subscribe, names RCNODE_PROTO, the servo role and the board
 *   RCNODE_BOARD_ES3C28P (2).
 * - LANG goes once a link after INFO, and again on each change; a node
 *   that refuses it gets no more on that link.
 * - The channel stream (srv_win.h): RCNODE_OP_SRV_WINREP goes once a link
 *   after INFO, with the steps srv_node_win_rate() set (1: 20 packets a
 *   second, 2: 10).  A node that refuses it (built before it) streams
 *   nothing and gets RCNODE_OP_SRV_KA as before; one that takes it gets
 *   RCNODE_OP_SRV_KAT, the KEEPALIVE with the panel's clock, which
 *   RCNODE_T_SRV_WIN echoes for the round trip.  The long packets come in
 *   slices and are joined (srv_asm_feed()).
 * - While the node's frame shows it ARMED or switching to it, a stream
 *   whose last RCNODE_T_SRV_WIN is older than SRV_WIN_STALE_MS (300ms)
 *   counts one error (SERVO NODE LOST WHILE ARMED): once, until a
 *   packet comes again.  ARM is refused while the stream runs and its last
 *   packet is not fresh, when it is asked for and again when it would go:
 *   an ARM owed whose stream went stale is dropped and counted in
 *   arm_refused (SRV_ARM_NO_NODE).
 * - While the node's frame reads ARMED and commands are asked
 *   (srv_node_cmd()), SRV_CMD_GAP_MS (450ms) from when the last CMD the node
 *   took was sent counts one error (srv_node_view()'s cmd_gaps) and owes
 *   SAFE, before a CMD answered late is taken: the servo leaves its
 *   position at 500ms and would jump back with the next command.  No CMD is
 *   taken until the node's frame left ARMED.  A link whose writes take
 *   150ms or more has this: each KEEPALIVE is due again at its answer, so
 *   the node stays ARMED and no CMD goes between them.  Until a CMD off
 *   the middle is asked, and after one of the middle was taken, every
 *   servo is at its rest and the limit is SRV_CMD_REST_MS (4000ms).  A CMD
 *   in flight at the limit is not recalled.
 * - A bond lost while the link stands is the same error at once when
 *   commands are asked and the node is ARMED; SAFE needs no bond.
 * - The channel writes for the SERVO NODE screens: rail and port
 *   (RCNODE_OP_SRV_POWER), set point, sources, peaks, the stall rule
 *   (RCNODE_OP_SRV_STALL) and the BENCH commands.  Every OFF (rail, port,
 *   SOURCE OFF) goes before the KEEPALIVE, as SAFE does.  OFFs in a row let
 *   one KEEPALIVE between two of them once the last is SRV_KA_SLACK_MS old
 *   (before the rail's first OFF: SRV_KA_RAIL_MS), so the node's 300ms do not
 *   end on a link of less than 150ms a write.  An OFF is owed again when its
 *   write fails, after
 *   SRV_OFF_RETRY_MS (20ms) unless it timed out, until the node takes it or
 *   the link ends; no ARM, ACCEPT or channel write passes it meanwhile.  One
 *   the node refuses (an ATT error, but for 0x109, 0x10E and 0x111) goes no
 *   more: when the next frame shows its rail or port still on, or the node
 *   ARMED after a SOURCE OFF, that is one error (offs_no).
 * - An OFF the node has not taken SRV_OFF_LATE_MS (1000ms) after it was
 *   asked is late.  One not sent yet has its 1000ms anew each time the node
 *   takes another OFF, a STOP or a SAFE.  12 of these can go before it at
 *   most while no output is asked OFF again: 10 OFFs (the rail, 9 ports and
 *   the sources in one write, less its own) and SRV_OFF_STOPS STOPs and
 *   SAFEs.  One sent keeps its time, and a KEEPALIVE renews none.  The
 *   rail's OFF goes first, and again as every second OFF while it fails;
 *   of the others one never sent goes before one that failed, those in turn.
 *   Late is one error (offs_late), SAFE owed, and
 *   every ON and card owed dropped.  It goes on, also when the node now
 *   refuses it, until the node takes it or the link ends.  While one is late
 *   ARM and ACCEPT are refused (SRV_ARM_OFF_LATE), and the rail's and the
 *   ports' ONs and another source for a channel whose SOURCE OFF is late
 *   with false; a second OFF that turns late meanwhile joins it without an
 *   error of its own.  The link's end before that ends the OFF without this
 *   error: a node whose last frame showed an output live is an error as
 *   lost.
 * - An ON is sent once, after the screen's
 *   own 2s hold where the voltage rule asks for one.  A stop (stopped, or
 *   a STOP owed) drops every ON, SETMV, SOURCE other than OFF and CMD
 *   owed.  The node judges each one (node_srv_win.h) and names a
 *   refusal in RCNODE_T_SRV_WIN's op fields or RCNODE_T_SRV_PW's.
 * - The rail packet: RCNODE_OP_SRV_PWREP goes once a link while the
 *   SERVO NODE screen asks for it (srv_node_pw_want()), as a channel
 *   write; RCNODE_T_SRV_PW then comes every 100ms until the link ends (the
 *   operation has no stop).  A node that refuses it (built before it)
 *   gets no more on that link.  The packet counts as current for
 *   SRV_STALE_MS (500ms).
 * - A rail trip: a frame whose TRIPPED is not 0 after one of this link
 *   whose TRIPPED was 0 owes SAFE, the rail's OFF and an OFF for every
 *   port the IOmcu wants or drives (RCNODE_T_SRV_PW's want, all 9 without
 *   it), and drops every ON owed and every card owed (ARM, ACCEPT, the
 *   bench pair's): the node's rail is down, so its outputs
 *   end SAFE and off, and a later RAIL ON brings no port back
 *   (srv_node_view()'s trips counts them).
 *
 * - The page tunnel (srv_node_tun(), srv_tun.h): with the stream running,
 *   a SRV_TUN of the tunnel's job goes in place of a KEEPALIVE that is due,
 *   with that KEEPALIVE's flags and clock, and counts in kas; never while
 *   the panel is not alive.  RCNODE_T_SRV_TANS, the write's end, the link
 *   and the panel's stop go to the tunnel.
 * - A MOTOR & ESC run on a node output (srv_node_thr(), srv_thr.h): its
 *   THROTTLE and the BENCH subscription go after STOP, SAFE and the OFFs,
 *   before a KEEPALIVE that is due while the last one is younger than
 *   SRV_KA_SLACK_MS; RCNODE_T_SRV_PAGE, the write's end, the link and the
 *   panel's stop go to the writer.
 *
 * Every function of one controller is called from one task.  Times are
 * unsigned differences of a free-running 32-bit ms clock.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "bleuart.h"
#include "imu_ble.h"
#include "link_pages_control.h"
#include "rcnode.h"
#include "rnode_ctl.h"
#include "srv_thr.h"
#include "srv_tun.h"
#include "rcnode_sub.h"
#include "srv_win.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The servo node's owner on the panel's hub (bleuart_hub.h): the
 *         last of BLEU_HUB_CLIENTS, after the angle node's 6. */
#define SRV_BLE_OWNER 7u

/** @brief Times. @{ */
#define SRV_KA_MS     50u  /**< a KEEPALIVE every this many ms */
#define SRV_ALIVE_MS 100u  /**< the control task's pass older than this:
                                the panel is not alive, no KEEPALIVE */
/** @brief An RCNODE_T_SRV_LIM older than this is stale: 3 of its 500ms
 *         periods. */
#define SRV_LIM_STALE_MS 1500u
#define SRV_STALE_MS 500u  /**< a frame older than this is stale: 5 of
                                RCNODE_SRV_MS */
#define SRV_OFF_RETRY_MS 20u /**< an OFF, a STOP or a SAFE that failed goes
                                again after this */
#define SRV_OFF_LATE_MS 1000u /**< an OFF the node has not taken this long
                                after it was asked is an error */
#define SRV_KA_SLACK_MS 150u /**< an ARM or LANG owed goes before a
                                KEEPALIVE that is due while the last one
                                is younger than this: half the node's
                                300ms, so a write of up to 150ms each way
                                keeps both moving */
#define SRV_KA_RAIL_MS 200u /**< a KEEPALIVE this old goes also before the
                                rail's first OFF, which else goes first: after
                                it the KEEPALIVE would be 300ms old on a link
                                of 100ms a write */
#define SRV_CMD_MS     50u  /**< a CMD goes at most every this many ms */
/** @brief While the node is ARMED and a command asked takes a servo off its
 *         rest, none taken by the node for this long is an error: 50ms
 *         before its IOmcu lets the channel go to that rest
 *         (OUT_DEFAULT_TIMEOUT_MS, 500ms), and 3 writes of the 150ms a
 *         KEEPALIVE needs to keep a CMD behind it. */
#define SRV_CMD_GAP_MS 450u
/** @brief The same with every servo at its rest, before the first command
 *         or after one of the middle: letting the channel go moves nothing.
 *         TEST's stall rule and ONs go before its commands, up to 11 writes
 *         with a KEEPALIVE each: its rail limit (SNT_RAIL_MS, 3000ms) and
 *         1000ms for the rule and the command. */
#define SRV_CMD_REST_MS 4000u
/** @brief A new sender on a node ARMED all along takes the servos to stand
 *         at their rest this long after the last command: the IOmcu's 500ms
 *         and as much again for the servo. */
#define SRV_CMD_LEFT_MS 1000u
/** @} */

/** @brief The card the bench's one state owes the node (srv_node_pair_card()). */
typedef enum {
    SRV_PAIR_NONE = 0, /**< none */
    SRV_PAIR_ARM,      /**< SRV_ARM with pair_roles */
    SRV_PAIR_ACCEPT,   /**< SRV_ACCEPT */
} srv_pair_due_t;

/** @brief Where RCNODE_OP_SRV_WINREP stands on this link. */
typedef enum {
    SRV_WINS_OWED = 0, /**< not sent yet */
    SRV_WINS_SENT,     /**< in flight */
    SRV_WINS_ON,       /**< taken: the stream runs, KAT goes */
    SRV_WINS_NONE,     /**< refused: a node built before it */
} srv_wins_t;

/** @brief The ARM value srv_node_arm() sends: LINK_ARM_ALL, every role. */
#define SRV_ARM_ALL LINK_ARM_ALL

#ifndef RCNODE_OP_SRV_ACCEPT
/** @brief SRV_ACCEPT, 1 byte: the node's accept card; its 2s hold accepts
 *         the link and ends a latch, and arms nothing (link protocol 4.47,
 *         protocols/rcnode). */
#define RCNODE_OP_SRV_ACCEPT 0x23u
#endif
#ifndef RCNODE_SF_ACCEPT_ASK
/** @brief RCNODE_T_SRV flag: the accept card waits for its hold. */
#define RCNODE_SF_ACCEPT_ASK 0x0080u
#endif

/** @brief What SETUP sets: SET_SNODE_EN, the bound node and the language. */
typedef struct {
    bool     en;                   /**< SERVO NODE ON */
    char     addr[RNODE_ADDR_MAX]; /**< SET_TEXT_SNODE_ADDR: "" none */
    char     name[RNODE_NAME_MAX]; /**< SET_TEXT_SNODE_NAME */
    uint32_t bind_seq;             /**< the binds SETUP had kept when these
                                        values were read (rnode_cfg_t) */
    uint8_t  lang;                 /**< RCNODE_LANG_* for the node's screen */
    char     who[RCNODE_UNAME_MAX + 1u]; /**< this panel's name, for the node's
                                    screen (RCNODE_OP_SRV_WHO); "" none */
} srv_cfg_t;

/** @brief Where the node stands; the first values are rnode_link_t's. */
typedef enum {
    SRV_LINK_OFF = 0,     /**< SERVO NODE OFF */
    SRV_LINK_STARTING,    /**< Bluetooth LE starts */
    SRV_LINK_NO_BT,       /**< the host has no sync with the C6 */
    SRV_LINK_C6_FAILED,   /**< the C6's link failed: until a restart */
    SRV_LINK_NONE,        /**< no node bound */
    SRV_LINK_SCANNING,    /**< a scan runs */
    SRV_LINK_CONNECTING,  /**< bound, no link */
    SRV_LINK_NOT_NODE,    /**< the bound device has no rcnode service */
    SRV_LINK_WAITING,     /**< linked, INFO not read yet */
    SRV_LINK_WRONG,       /**< linked; INFO names another role or protocol */
    SRV_LINK_BOARD,       /**< linked; INFO names the servo role on a board
                               other than RCNODE_BOARD_ES3C28P */
    SRV_LINK_QUIET,       /**< linked, no frame for SRV_STALE_MS */
    SRV_LINK_UP,          /**< frames within SRV_STALE_MS */
    SRV_LINK_TAKEN,       /**< bound, no link: the node said that another central
                               has it (RCNODE_DISC_TAKEN); the panel tries on */
} srv_link_t;

/** @brief What a scan request got (rnode_scan_t's values). */
typedef enum {
    SRV_SCAN_STARTED = 0, /**< the scan runs */
    SRV_SCAN_ARMED,       /**< refused: the bench is ARMED */
    SRV_SCAN_NOT_READY,   /**< refused: OFF, Bluetooth not synced or a
                               scan runs */
} srv_scan_t;

/** @brief What an ARM request got. */
typedef enum {
    SRV_ARM_OK = 0,     /**< owed to the node */
    SRV_ARM_NO_NODE,    /**< no current frame of a node whose INFO stands */
    SRV_ARM_STOPPED,    /**< the panel stands stopped */
    SRV_ARM_DEAD,       /**< the panel is not alive */
    SRV_ARM_UNBONDED,   /**< the link is not bonded (srv_bond.h) */
    SRV_ARM_OFF_LATE,   /**< the node has not taken an OFF for SRV_OFF_LATE_MS */
} srv_arm_t;

/** @brief A command of SETUP > WIRELESS for the controller. */
typedef enum {
    SRV_CMD_NONE = RNODE_CMD_NONE,     /**< none */
    SRV_CMD_SCAN = RNODE_CMD_SCAN,     /**< SCAN FOR NODE */
    SRV_CMD_BIND = RNODE_CMD_BIND,     /**< bind the found node arg */
    SRV_CMD_UNBIND = RNODE_CMD_UNBIND, /**< forget the bound node */
    SRV_CMD_ARM = RNODE_CMD_ROLE,      /**< ARM, after the row's 2s hold */
    SRV_CMD_SAFE,                      /**< SAFE, on the press */
    SRV_CMD_PAIR,                      /**< PAIR NODE, after its 2s hold (srv_bond.h) */
    SRV_CMD_SAME,                      /**< SAME NUMBER, after its 2s hold */
    SRV_CMD_NOT_SAME,                  /**< NOT SAME, on the press */
    SRV_CMD_FORGET,                    /**< FORGET BOND, after its 2s hold */
} srv_cmd_kind_t;

/** @brief One command (rnode_view.h). */
typedef rnode_cmd_t srv_cmd_t;

/** @brief What SETUP > WIRELESS shows of the node. */
typedef struct {
    RNODE_VIEW;            /**< the frame's members (rnode_view.h): link is
                                an srv_link_t */
    uint8_t  info_role;    /**< the role its INFO named, 0 unread */
    uint8_t  info_proto;   /**< the protocol its INFO named, 0 unread */
    uint8_t  info_board;   /**< the board its INFO named, 0 unread */
    bool     fresh;        /**< a frame within SRV_STALE_MS: the fields
                                below are current */
    rcnode_srv_t f;        /**< the last frame, while fresh; zeros else */
    bool     live;         /**< the last frame showed an output live */
    bool     alive;        /**< the panel counts as alive */
    bool     stopped;      /**< the panel stands stopped */
    uint32_t stops;        /**< the panel's stops and errors, counted, wrapping
                                (srv_node_panel()'s stop_seq) */
    bool     ka_flowing;   /**< a KEEPALIVE went within 3 of SRV_KA_MS */
    uint16_t arm_refused;  /**< ARMs refused here, counted: a change is
                                the band's notice */
    uint8_t  arm_why;      /**< the last refusal's srv_arm_t */
    uint8_t  events;       /**< RCNODE_SEV_* of the frames since the link
                                came up */
    uint8_t  fw[3];        /**< the node's firmware from STATUS */
    bool     fw_known;     /**< a STATUS came on this link */
    uint8_t  win_st;       /**< srv_wins_t */
    uint8_t  win_steps;    /**< the stream's period in RCNODE_SRV_WIN_MS:
                                1 (20 packets a second) or 2 (10) */
    bool     win_fresh;    /**< srv_win_fresh(): the fields of w are current */
    uint32_t win_age_ms;   /**< srv_win_age(), UINT32_MAX none */
    srv_win_t w;           /**< the channel stream's model */
    uint8_t  pw_st;        /**< srv_wins_t of RCNODE_OP_SRV_PWREP */
    bool     pw_fresh;     /**< an RCNODE_T_SRV_PW within SRV_STALE_MS */
    rcnode_srv_pw_t pw;    /**< the last one, while fresh; zeros else */
    bool     lim_fresh;    /**< an RCNODE_T_SRV_LIM within SRV_LIM_STALE_MS */
    rcnode_srv_lim_t lim;  /**< the last one, while fresh; zeros else */
    uint32_t trips;        /**< rail trips seen on the frames, counted */
    uint32_t node_offs;    /**< srv_node_offs() */
    uint32_t node_errs;    /**< frames with a STOP, a lost KEEPALIVE, a lost
                                IOmcu or a stall stop, counted */
    uint32_t safe_asks;    /**< SAFE asked of the node, counted */
    uint32_t cmd_gaps;     /**< commands an ARMED node did not take, counted */
    uint16_t off_late;     /**< srv_node_off_late(), 0 none */
    bool     off_open;     /**< an OFF, a STOP or a SAFE asked is not taken
                                by the node yet */
    bool     on_open;      /**< an ON asked of the rail or a port is not
                                taken by the node yet */
    uint16_t src_late;     /**< of them, the channels whose SOURCE OFF is late:
                                they take no other source */
    uint8_t  bond;         /**< srvb_st_t of the panel's bond */
    bool     bond_held;    /**< srv_node_bond_held(): the last frame, however
                                old, reads other than SAFE and off */
    uint32_t bond_num;     /**< the number to compare in SRVB_COMPARE */
    uint8_t  bond_secs;    /**< the comparison's seconds left */
} srv_view_t;

/** @brief STOPs and SAFEs the node takes that renew the time of the OFFs
 *         not sent yet, while any OFF is open. */
#define SRV_OFF_STOPS 2u
/** @brief What an OFF goes to: a port's power or source each, and the rail. */
#define SRV_OFF_TARGETS (2u * RCNODE_SRV_CH + 1u)

/** @brief A grant goes again this long after the last one, ms. */
#define SRV_GO_EVERY_MS 5000u

/** @brief A GRANT whose write timed out goes again after this, ms.  The run's
 *         first one keeps every ARM and channel write but an OFF back until it
 *         is out; a later one lets them pass. */
#define SRV_GO_RETRY_MS 100u

/** @brief A run by a 2s hold on this panel, for RCNODE_OP_SRV_GRANT. */
typedef struct {
    uint16_t run;                  /**< its number; 0 none */
    uint16_t roles;                /**< the ARM value */
    uint16_t mv[RCNODE_GRANT_MVS]; /**< its set points, mV, 0 past the last */
    uint8_t  port;                 /**< 1 to RCNODE_SRV_CH */
    uint32_t word;                 /**< moves with every step the run makes */
} srv_go_t;

/** @brief The controller.  Its members are private but for the tests. */
typedef struct {
    RNODE_CORE;              /**< the central and the link, first */
    srv_cfg_t    cfg;        /**< SETUP's values, the bind's after one */
    bool         have_frame; /**< frame holds a frame of this link */
    rcnode_srv_t frame;      /**< the last frame taken */
    uint32_t     frame_ms;   /**< when it came */
    uint32_t     frames;     /**< frames taken, counted */
    uint32_t     lost;       /**< STREAM packets missing by their seq */
    bool         have_seq;   /**< seq holds a STREAM packet's of this link */
    uint8_t      seq;        /**< the last STREAM packet's seq */
    uint32_t     bad;        /**< stream packets that are no frame */
    uint8_t      events;     /**< RCNODE_SEV_* since the link came up */
    bool         fw_known;   /**< a STATUS came on this link */
    uint8_t      fw[3];      /**< its firmware */
    bool         alive;      /**< the panel's control task passes */
    bool         stopped;    /**< the panel stands stopped */
    bool         seq_known;  /**< stop_seq holds a value */
    uint32_t     stop_seq;   /**< the panel's stops and errors as last seen */
    bool         stop_due;   /**< RCNODE_OP_SRV_STOP is owed */
    bool         safe_due;   /**< RCNODE_OP_SRV_SAFE is owed */
    bool         arm_due;    /**< RCNODE_OP_SRV_ARM is owed */
    bool         lang_sent;  /**< the node took LANG on this link */
    uint8_t      lang_wr;    /**< the LANG in flight */
    uint8_t      lang_was;   /**< the LANG the node took */
    bool         lang_none;  /**< the node refused LANG on this link */
    uint8_t      wr_op;      /**< the write in flight, 0 none */
    bool         ka_any;     /**< a KEEPALIVE went on this link */
    uint32_t     t_ka;       /**< when the last one went */
    bool         ka_off;     /**< one went with an OFF owed, and since then no OFF was
                                sent and no STOP or SAFE taken */
    bool         ka_stop_last; /**< the last one carried RCNODE_KA_STOP */
    uint32_t     kas;        /**< KEEPALIVEs handed to the central */
    uint32_t     ka_stops;   /**< of them with RCNODE_KA_STOP */
    uint32_t     stops;      /**< SRV_STOP writes handed to the central */
    uint32_t     arms;       /**< SRV_ARM writes handed to the central */
    uint32_t     safes;      /**< SRV_SAFE writes handed to the central */
    uint32_t     wr_failed;  /**< writes refused or timed out */
    uint32_t     arm_refused; /**< ARMs refused here, counted */
    srv_arm_t    arm_why;    /**< the last refusal */
    bool         live;       /**< the last fresh frame showed an output live */
    uint32_t     errors;     /**< a live node lost, a gap in the commands, a
                                  refused OFF with its output on, a late OFF:
                                  counted */
    bool         unbind_due; /**< the node asked to be forgotten */
    srv_asm_t    as;         /**< the long packets' joiner */
    srv_win_t    wm;         /**< the channel stream's model */
    srv_wins_t   win_st;     /**< WINREP on this link */
    uint8_t      win_steps;  /**< the steps WINREP asks for, 1 or 2 */
    uint8_t      win_sent;   /**< the steps of the last WINREP the node answered */
    bool         win_lost;   /**< the loss while ARMED counted, until a packet */
    bool         rail_off_due; /**< SRV_POWER OFF of the rail owed */
    uint16_t     port_off_due; /**< SRV_POWER OFF owed, bit k port k */
    bool         rail_on_due;  /**< SRV_POWER ON of the rail owed */
    uint16_t     port_on_due;  /**< SRV_POWER ON owed, bit k port k */
    bool         mv_due;     /**< SETMV owed */
    uint16_t     mv;         /**< its set point, mV */
    bool         mv_hold;    /**< its RCNODE_SMV_HOLD */
    bool         off_wait;   /**< an OFF owed again waits since off_ms */
    uint32_t     off_ms;     /**< when it failed */
    uint16_t     off_no;     /**< SRV_POWER OFFs the node refused since the
                                  last frame: RCNODE_SPT_* */
    bool         src_off_no; /**< a SOURCE OFF it refused since then */
    uint32_t     offs_no;    /**< refused OFFs with the output still on, counted */
    uint32_t     off_seen;   /**< the OFFs the node has not taken, a bit each:
                                  0 to 8 the ports, 9 to 17 the sources, 18 the rail */
    uint32_t     off_late;   /**< of them, those late: SRV_OFF_LATE_MS old */
    uint32_t     off_tried;  /**< of them, those sent once or more */
    uint32_t     off_at[SRV_OFF_TARGETS]; /**< when each one's time began */
    uint8_t      off_turn;   /**< the port or the sources whose turn it is */
    bool         off_rail;   /**< the last OFF sent was the rail's */
    uint8_t      off_stops;  /**< STOPs and SAFEs counted to SRV_OFF_STOPS */
    bool         stop_wait;  /**< a STOP that failed waits since stop_ms */
    uint32_t     stop_ms;    /**< when it failed */
    bool         safe_wait;  /**< a SAFE that failed waits since safe_ms */
    uint32_t     safe_ms;    /**< when it failed */
    uint32_t     offs_late;  /**< errors of late OFFs, counted */
    uint16_t     off_err;    /**< the outputs the last one names: RCNODE_SPT_* */
    uint16_t     src_due[3]; /**< SOURCE owed: the channels for each RCNODE_SSRC_* */
    uint8_t      peaks_due;  /**< PEAKS owed: RCNODE_SPK_* */
    bool         cmd_due;    /**< a CMD owed */
    uint16_t     cmd[RCNODE_SRV_CH]; /**< it */
    uint32_t     cmd_at;     /**< when it was set */
    uint32_t     cmd_sent_ms; /**< when the last went */
    bool         cmd_on;     /**< commands are asked: the gap is watched */
    bool         cmd_away;   /**< a CMD off the middle was asked since the last
                                   of the middle was taken */
    bool         cmd_wr_away; /**< the CMD sent last is off the middle */
    bool         cmd_lost;   /**< a gap ended them: none until the node left ARMED */
    uint32_t     cmd_took_ms; /**< when the last CMD the node took was sent, or
                                   the first was asked */
    uint32_t     cmd_gaps;   /**< the gaps, counted */
    uint16_t     wr_what;    /**< SRV_POWER's target, SOURCE's mask, WINREP's steps, in flight */
    uint8_t      wr_src;     /**< SOURCE's source in flight */
    uint32_t     chan_writes; /**< channel writes handed to the central */
    srv_tun_t   *tun;        /**< the page tunnel, NULL none (srv_node_tun()) */
    srv_thr_t   *thr;        /**< the THROTTLE and BENCH writer, NULL none
                                  (srv_node_thr()) */
    uint16_t     arm_roles;  /**< the ARM value of the ARM owed */
    bool         arm_board4; /**< the ARM owed is a merged screen's run:
                                  board 4 only (srv_node_arm_run()) */
    uint32_t     arm_asks;   /**< srv_node_arm(), srv_node_arm_roles() and
                                  srv_node_arm_run() calls taken, counted */
    uint32_t     safe_asks;  /**< srv_node_safe() calls, counted */
    uint32_t     accept_asks; /**< srv_node_accept() calls taken, counted */
    bool         accept_due; /**< RCNODE_OP_SRV_ACCEPT is owed */
    uint32_t     accepts;    /**< SRV_ACCEPT writes handed to the central */
    uint8_t      ev_new;     /**< RCNODE_SEV_* of the frames since
                                  srv_node_take_events() */
    uint32_t     on_acks;    /**< SRV_POWER ON writes the node answered */
    srv_pair_due_t pair_due; /**< the bench's own card owed, apart from
                                  other callers' arm_due and accept_due */
    uint16_t     pair_roles; /**< its ARM value */
    bool         run_scope;  /**< a run on a node port stands: every ARM goes
                                  as RCNODE_OP_SRV_RUN begin (srv_node_run_scope()) */
    bool         run_end_due; /**< RCNODE_OP_SRV_RUN end is owed */
    bool         run_end_out; /**< it is in flight */
    bool         run_end_wait; /**< it failed: SRV_OFF_RETRY_MS from run_end_ms */
    uint32_t     run_end_ms; /**< when */
    bool         run_next;   /**< as RCNODE_RUN_NEXT: the row goes on */
    bool         who_sent;   /**< RCNODE_OP_SRV_WHO went on this link */
    srv_go_t     go;         /**< the 2s hold the run goes by (srv_node_run_go()) */
    bool         go_due;     /**< RCNODE_OP_SRV_GRANT is owed */
    bool         go_out;     /**< the node has answered one of this number */
    bool         go_wait;    /**< its last write timed out: SRV_GO_RETRY_MS from go_ms */
    bool         go_dead;    /**< a stop, the link's or the bond's end, or the node
                                  refused the write: never again */
    uint32_t     go_ms;      /**< when it was sent, or failed, last */
    uint32_t     go_word;    /**< go.word then */
    srv_go_t     on_go;      /**< a hold for an ON (srv_node_held()) */
    bool         on_go_due;  /**< its GRANT is owed */
    bool         on_go_out;  /**< it is in flight */
    uint16_t     on_go_for;  /**< what it goes before: RCNODE_SPT_RAIL, ports,
                                  SRV_HELD_MV */
    bool         go_worked;  /**< the node answered a GRANT on this link */
    uint32_t     goes;       /**< RCNODE_OP_SRV_GRANT writes handed to the central */
    uint32_t     run_ends;   /**< SRV_RUN end writes handed to the central */
    bool         pw_want;    /**< the screen asks for RCNODE_T_SRV_PW */
    srv_wins_t   pw_st;      /**< RCNODE_OP_SRV_PWREP on this link */
    bool         have_pw;    /**< pw holds a packet of this link */
    rcnode_srv_pw_t pw;      /**< the last RCNODE_T_SRV_PW */
    uint32_t     pw_ms;      /**< its arrival */
    srv_wins_t   lim_st;     /**< RCNODE_OP_SRV_TRIP's report on this link,
                                  after PWREP: RCNODE_T_SRV_LIM */
    bool         have_lim;   /**< lim holds a packet of this link */
    rcnode_srv_lim_t lim;    /**< the last RCNODE_T_SRV_LIM */
    uint32_t     lim_ms;     /**< its arrival */
    uint32_t     trips;      /**< rail trips seen on the frames, counted */
    uint32_t     node_offs;  /**< srv_node_offs() */
    uint32_t     node_errs;  /**< srv_view_t's */
    bool         stall_due;  /**< RCNODE_OP_SRV_STALL owed */
    uint16_t     stall_mask; /**< its channels; 0 ends the rule */
    uint16_t     stall_ma;   /**< its threshold, mA */
    uint8_t      stall_wins; /**< its windows in a row */
    bool         bonded;     /**< the link is bonded (srv_node_bonded()):
                                  the writes of RCNODE_BOND_APP and
                                  RCNODE_BOND_PANEL may go */
} srv_node_t;

/** @brief Clear: OFF, nothing bound.  @param c NULL does nothing. */
void srv_node_init(srv_node_t *c);

/**
 * @brief The link's bond (srv_bond.h's srvb_bonded()), each poll.  Without
 *        it the panel sends only the writes every central may send
 *        (RCNODE_BOND_ALWAYS: KEEPALIVE, STOP, SAFE, the OFFs, PWREP,
 *        WINREP, LANG), refuses ARM and ACCEPT with SRV_ARM_UNBONDED and
 *        the ONs, set points, sources, peaks, commands and stall rules
 *        with false; its loss drops every one of them owed and the
 *        tunnel's writes.  The run's THROTTLE and BENCH subscription
 *        (srv_thr.h) go on a bonded link only; each change of the bond
 *        starts their writer anew (srv_thr_link()).  A new link starts
 *        without it.
 * @param c  The controller; NULL does nothing.
 * @param on The link is bonded.
 */
void srv_node_bonded(srv_node_t *c, bool on);

/**
 * @brief The page tunnel the write scheduler serves: a job's SRV_TUN goes
 *        in a KEEPALIVE's place, stamped then, with the stream running;
 *        SRV_TANS, the write's end, the link and the panel's stop reach it.
 * @param c The controller; NULL does nothing.
 * @param t The tunnel (srv_tun.h), NULL none; kept by pointer.
 */
void srv_node_tun(srv_node_t *c, srv_tun_t *t);

/**
 * @brief Use @p t for a MOTOR & ESC run's THROTTLE and BENCH subscription.
 * @param c The controller; NULL does nothing.
 * @param t The writer (srv_thr.h); NULL for none.
 */
void srv_node_thr(srv_node_t *c, srv_thr_t *t);

/**
 * @brief Take SETUP's values (rnode_config()).  OFF stops a scan and ends
 *        the link; a new address binds it.
 * @param c      The controller.
 * @param cfg    The values; NULL does nothing.
 * @param now_ms The clock, ms.
 */
void srv_node_config(srv_node_t *c, const srv_cfg_t *cfg, uint32_t now_ms);

/**
 * @brief The panel's Bluetooth state.
 * @param c      The controller; NULL does nothing.
 * @param radio  The state.
 * @param now_ms The clock, ms.
 */
void srv_node_radio(srv_node_t *c, imu_radio_t radio, uint32_t now_ms);

/**
 * @brief The panel's state, every pass of the caller: whether it is alive,
 *        whether it stands stopped, and its stops and errors counted.  A
 *        stop_seq other than the last one owes a STOP; the first call
 *        takes its value and owes none.
 * @param c        The controller; NULL does nothing.
 * @param alive    The control task's last pass is younger than
 *                 SRV_ALIVE_MS.
 * @param stopped  A STOP is latched or touch is dead.
 * @param stop_seq Stops applied and errors acted on, counted, wrapping.
 */
void srv_node_panel(srv_node_t *c, bool alive, bool stopped,
                    uint32_t stop_seq);

/**
 * @brief The panel's language for the node's screen: LANG goes again when
 *        it changes.
 * @param c    The controller; NULL does nothing.
 * @param lang RCNODE_LANG_*; another value is English.
 */
void srv_node_lang(srv_node_t *c, uint8_t lang);

/**
 * @brief SCAN FOR NODE: the list cleared and a scan of BLEU_SCAN_MS.
 * @param c      The controller.
 * @param armed  The bench is ARMED, or a switch to ARMED waits.
 * @param now_ms The clock, ms.
 * @return SRV_SCAN_ARMED while @p armed, counted in refused;
 *         SRV_SCAN_NOT_READY counted in scan_unready, and for NULL.
 */
srv_scan_t srv_node_scan(srv_node_t *c, bool armed, uint32_t now_ms);

/**
 * @brief Bind node @p i of the last scan, at once.
 * @param c      The controller.
 * @param i      Its index; one past the list is refused.
 * @param now_ms The clock, ms.
 * @return Whether it bound; cfg.addr and cfg.name then hold it.
 */
bool srv_node_bind(srv_node_t *c, uint8_t i, uint32_t now_ms);

/**
 * @brief Forget the bound node, at once: the link ends, which the node
 *        takes as PANEL LOST; cfg.addr and cfg.name are cleared.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 * @return false with nothing bound or @p c NULL: nothing changes.
 */
bool srv_node_unbind(srv_node_t *c, uint32_t now_ms);

/**
 * @brief One event of the host stack: a report to the scan, the rest to
 *        the central; a notification of STREAM decoded and a frame or a
 *        STATUS taken; INFO's read taken.
 * @param c      The controller.
 * @param e      The event; NULL does nothing.
 * @param now_ms The clock, ms.
 */
void srv_node_event(srv_node_t *c, const bleu_evt_t *e, uint32_t now_ms);

/**
 * @brief Advance to @p now_ms: a scan stopped at ARMED, the central's next
 *        action, else the write due: STOP, SAFE, a KEEPALIVE, ARM, LANG,
 *        in that order.  Call until it returns false, at least every 10ms.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 * @param armed  The bench is ARMED, or a switch to ARMED waits.
 * @param out    Receives the action.
 * @return true when @p out holds one.
 */
bool srv_node_step(srv_node_t *c, uint32_t now_ms, bool armed,
                   bleu_act_t *out);

/**
 * @brief ARM, after the page's 2s hold: owed to the node.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 * @return SRV_ARM_OK, or why not, counted in arm_refused; SRV_ARM_NO_NODE
 *         for NULL.
 */
srv_arm_t srv_node_arm(srv_node_t *c, uint32_t now_ms);

/**
 * @brief ARM for @p roles, as srv_node_arm(): the bench's one state
 *        (bench_pair.h) sends the run's roles.
 * @param c      The controller.
 * @param roles  The ARM value: LINK_ARM_ALL or LINK_ARM_ROLES bits, not 0.
 * @param now_ms The clock, ms.
 * @return As srv_node_arm(); SRV_ARM_NO_NODE for a roles value of 0.
 */
srv_arm_t srv_node_arm_roles(srv_node_t *c, uint16_t roles, uint32_t now_ms);

/**
 * @brief ARM for @p roles, as srv_node_arm_roles(), for a run that needs
 *        board 4 (@p board4).  The bench's one state (srv_pair_take())
 *        takes the roles and the board with the ask: a servo run on a
 *        node port asks LINK_ARM_SURFACE on board 4, and no THROTTLE role
 *        is armed by it.
 * @param c      The controller.
 * @param roles  The ARM value: LINK_ARM_ALL or LINK_ARM_ROLES bits, not 0.
 * @param board4 The run needs board 4.
 * @param now_ms The clock, ms.
 * @return As srv_node_arm_roles().
 */
srv_arm_t srv_node_arm_run(srv_node_t *c, uint16_t roles, bool board4,
                           uint32_t now_ms);

/**
 * @brief ACCEPT (RCNODE_OP_SRV_ACCEPT), once: the node's accept card,
 *        whose 2s hold accepts this link and ends the node's latch without
 *        arming.  Owed as an ARM is, and dropped by a stop or a SAFE.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 * @return As srv_node_arm().
 */
srv_arm_t srv_node_accept(srv_node_t *c, uint32_t now_ms);

/**
 * @brief A run on a node port (LIMIT RUN, RUDDER AUTO) begins or ends.
 *        While it stands every ARM goes as RCNODE_OP_SRV_RUN begin: the
 *        node's card for the first, its run grant for the rest
 *        (node_srv_grant.h).  Its end owes one RCNODE_OP_SRV_RUN end,
 *        which ends the grant; a link's end drops it (the node ended the
 *        grant with the link).
 * @param c  The controller.
 * @param on The run stands.
 */
void srv_node_run_scope(srv_node_t *c, bool on);

/**
 * @brief The run that a 2s hold on this panel started without the node's
 *        card (RCNODE_SF_RUN_FREE).  A new number owes one
 *        RCNODE_OP_SRV_GRANT, before every ARM, ON and set point owed; while
 *        it stands the ARMs of srv_node_run_scope() go as
 *        RCNODE_RUN_GRANTED with it.  The grant goes again SRV_GO_EVERY_MS
 *        after the last one, once @p go's word has moved: a run that hangs
 *        sends none, and the node ends it after 30s.  A stop, the link's end
 *        and the bond's end end it here for good: no GRANT of that number
 *        goes again, also not on the next link.  So does a write the node
 *        refused; one that timed out goes again after SRV_GO_RETRY_MS.
 *
 *        Its end goes as RCNODE_RUN_NEXT while the scope of
 *        srv_node_run_scope() stands on, as between two ports of CENTER's
 *        row: the node keeps its RUN page with STOP.
 * @param c  The controller.
 * @param go The run; run 0 for none.
 */
void srv_node_run_go(srv_node_t *c, const srv_go_t *go);

/**
 * @brief A person's completed 2s hold for the rail's or a port's ON or for a
 *        set point, which srv_node_rail(), srv_node_port() or
 *        srv_node_setmv() took.
 *
 * On a link that had a grant the node refuses every ON after a STOP, a stall
 * stop or a run cut short, and every raise: one on its way, or repeated by a run, must not
 * switch on again (node_srv_grant.h).  A hold after it says so in the node's
 * own terms: one RCNODE_OP_SRV_GRANT with a number of its own and the set
 * point in force, and its RCNODE_OP_SRV_RUN end, both before the ON or the
 * raise, after which the refusal is over for every ON and raise.  The
 * node judges it as a run's: a bonded link in APP MODE, accepted, no latch,
 * SAFE, the number ahead of every one before.  It arms nothing and leaves no
 * grant.  The ON goes after it as any other and is refused without it.
 *
 * Nothing is owed without a GRANT on this link before, without
 * RCNODE_SF_RUN_FREE and RCNODE_SF_ACCEPTED, with the node not SAFE, a run
 * under way, the panel stopped, or the set point not read.  A stop, the
 * link's end and the bond's end drop it, as they drop the ON; so do
 * SAFE, an OFF and a trip that leave nothing it was for.
 * @param c      The controller.
 * @param run    The hold's number, of the counter the runs take theirs from;
 *               0 does nothing.
 * @param port   1 to RCNODE_SRV_CH; the rail's hold names any.
 * @param what   What it was held for: RCNODE_SPT_RAIL, ports, SRV_HELD_MV.
 * @param now_ms The clock, ms.
 */
void srv_node_held(srv_node_t *c, uint16_t run, uint8_t port, uint16_t what,
                   uint32_t now_ms);

/** @brief srv_node_held()'s @c what for a set point: no bit of a
 *         RCNODE_SPT_* target. */
#define SRV_HELD_MV 0x4000u

/**
 * @brief The bench's one state's own card (bench_pair.h): SRV_ARM with
 *        @p roles or SRV_ACCEPT, owed apart from other callers' asks, so
 *        srv_pair_take() dropping theirs leaves it.  The later card
 *        replaces an earlier one owed; a stop or a SAFE drops it.  It goes
 *        before another caller's.
 * @param c      The controller.
 * @param card   SRV_PAIR_ARM or SRV_PAIR_ACCEPT.
 * @param roles  The ARM value for SRV_PAIR_ARM, not 0.
 * @param now_ms The clock, ms.
 * @return As srv_node_arm(); SRV_ARM_NO_NODE for a bad argument.
 */
srv_arm_t srv_node_pair_card(srv_node_t *c, srv_pair_due_t card,
                             uint16_t roles, uint32_t now_ms);

/**
 * @brief The RCNODE_SEV_* of the frames since the last call: each event
 *        once, also when two frames came between two calls.
 * @param c The controller; NULL reads 0.
 * @return The events.
 */
uint8_t srv_node_take_events(srv_node_t *c);

/**
 * @brief SAFE, on the press: owed to a linked node; every ARM, ACCEPT,
 *        ON and CMD owed dropped.
 * @param c The controller.
 * @return false without a node whose INFO stands, or for NULL; the ARM
 *         owed goes all the same.
 */
bool srv_node_safe(srv_node_t *c);

/**
 * @brief The rail on or off (RCNODE_OP_SRV_POWER, RCNODE_SPT_RAIL).  ON
 *        after the screen's 2s hold: sent once, judged by the node; OFF on
 *        the press: before the KEEPALIVE, owed again until written, and an
 *        ON owed is dropped.
 * @param c  The controller.
 * @param on ON or OFF.
 * @return false without a node whose INFO stands, for an ON while an OFF is
 *         late (srv_node_off_late()), or for NULL.
 */
bool srv_node_rail(srv_node_t *c, bool on);

/**
 * @brief Port @p k on or off (RCNODE_OP_SRV_POWER, one port's bit), as
 *        srv_node_rail().
 * @param c  The controller.
 * @param k  The port, 0 to 8 (S1 to S9).
 * @param on ON or OFF.
 * @return false past port 8, without a node whose INFO stands, for an ON
 *         while an OFF is late, or for NULL.
 */
bool srv_node_port(srv_node_t *c, unsigned k, bool on);

/**
 * @brief The rail's set point (RCNODE_OP_SRV_SETMV).  The caller sets
 *        @p hold after its 2s hold for a raise while the rail is on; a
 *        lower value goes without it.  A newer one replaces one owed.
 * @param c    The controller.
 * @param mv   RCNODE_SMV_MIN to RCNODE_SMV_MAX.
 * @param hold The 2s hold came first.
 * @return false out of range, without the stream (SRV_WINS_ON), or NULL.
 */
bool srv_node_setmv(srv_node_t *c, uint16_t mv, bool hold);

/**
 * @brief Channels' source (RCNODE_OP_SRV_SOURCE), a tap.  A later source
 *        for a channel replaces an earlier one owed; OFF goes before the
 *        KEEPALIVE.
 * @param c    The controller.
 * @param mask Bit k channel k, within RCNODE_SPT_PORTS, not 0.
 * @param src  RCNODE_SSRC_*.
 * @return false for a bad mask or source, without the stream, for a source
 *         other than OFF on a channel whose SOURCE OFF is late, or NULL.
 */
bool srv_node_source(srv_node_t *c, uint16_t mask, uint8_t src);

/**
 * @brief Reset peaks and counts (RCNODE_OP_SRV_PEAKS): RCNODE_SPK_PEAKS
 *        resets the panel model's peaks at once and the node's own.
 * @param c    The controller.
 * @param what RCNODE_SPK_*, not 0.
 * @return false for a bad value, without the stream, or NULL.
 */
bool srv_node_peaks(srv_node_t *c, uint8_t what);

/**
 * @brief The BENCH channels' commands (RCNODE_OP_SRV_CMD): the newest
 *        replaces one owed; one goes at most every SRV_CMD_MS, and one
 *        RCNODE_CMD_STALE_MS (150ms) old or older is not sent: the node
 *        takes one younger only.
 * @param c      The controller.
 * @param cmd    RCNODE_SRV_CH commands, 0 to RCNODE_CMD_MAX or
 *               RCNODE_CMD_NONE.
 * @param now_ms The clock, ms.
 * @return false for a value out of range, without the stream, after the
 *         node took none (cmd_gaps) until it left ARMED, or NULL.
 */
bool srv_node_cmd(srv_node_t *c, const uint16_t *cmd, uint32_t now_ms);

/**
 * @brief The node's stall stop (RCNODE_OP_SRV_STALL, rcnode_sub.h): a
 *        channel of @p mask whose window mean reaches @p ma for @p wins
 *        windows in a row stops the node; a @p mask of 0 ends the rule.  A
 *        later one replaces one owed; it goes as a channel write with the
 *        stream running.  The node takes it on a link that holds an ARM or
 *        ACCEPT of its card.
 * @param c    The controller.
 * @param mask Bit k channel k, within RCNODE_SPT_PORTS; 0 ends the rule.
 * @param ma   The threshold, 1 to RCNODE_STALL_MA_MAX; any with mask 0.
 * @param wins Windows in a row, 1 to RCNODE_STALL_WINS_MAX; any with mask 0.
 * @return false for a bad value, without the stream, or NULL.
 */
bool srv_node_stall(srv_node_t *c, uint16_t mask, uint16_t ma, uint8_t wins);

/**
 * @brief Drop the CMD owed, if one waits for the writer, and end the watch
 *        on the gap: a run that ended sends none after its end.
 * @param c The controller; NULL does nothing.
 */
void srv_node_cmd_drop(srv_node_t *c);

/**
 * @brief Whether the bond may not go now: the last frame of this link,
 *        however old, reads other than SAFE, or its rail or a port on
 *        (srv_node_frame_live()).  FORGET BOND, PAIR NODE and UNBIND take
 *        it away, and with it every write of the panel but SAFE, STOP and
 *        the OFFs.  A node that has started reads SAFE with the rail and
 *        every port off.
 * @param c The controller; NULL is not.
 * @return true while SAFE and the OFFs have to come first.
 */
bool srv_node_bond_held(const srv_node_t *c);

/**
 * @brief The stream's rate: 1 step (20 packets a second) or 2 (10, the
 *        fallback of decision 1).  A running stream gets a new WINREP;
 *        one that times out goes again.
 * @param c     The controller; NULL does nothing.
 * @param steps 1 or 2; another value is 1.
 */
void srv_node_win_rate(srv_node_t *c, uint8_t steps);

/**
 * @brief Whether the SERVO NODE screen wants the rail packet: RCNODE_OP_SRV_PWREP
 *        goes once a link while it does.
 * @param c    The controller; NULL does nothing.
 * @param want The screen is open.
 */
void srv_node_pw_want(srv_node_t *c, bool want);

/**
 * @brief The node's outputs whose OFF is late: asked SRV_OFF_LATE_MS ago or
 *        more, and neither taken by the node nor ended with the link.
 * @param c The controller; NULL reads 0.
 * @return RCNODE_SPT_RAIL and the ports' bits, a port's power and its
 *         channel's source alike; 0 for none.
 */
uint16_t srv_node_off_late(const srv_node_t *c);

/**
 * @brief A live node lost, or another error of the node (this header's
 *        rules), counted: the panel acts on each new count as
 *        on an error.
 * @param c The controller; NULL reads 0.
 * @return The count.
 */
uint32_t srv_node_errors(const srv_node_t *c);

/**
 * @brief The OFFs of the rail or a port pressed on the node's own screen
 *        (RCNODE_SF_OFFS_MASK), counted from the first frame of each link:
 *        a frame lost, a node restarted and an older node add none, and no
 *        count switches anything on.
 * @param c The controller; NULL reads 0.
 * @return The count, modulo 2^32.
 */
uint32_t srv_node_offs(const srv_node_t *c);

/**
 * @brief Whether the last frame showed an output live: ARMED or a switch
 *        to it, RAIL on, a port on, or the node's RAIL ON under way.
 * @param f The frame; NULL is not.
 * @return true when it did.
 */
bool srv_node_frame_live(const rcnode_srv_t *f);

/**
 * @brief Where the node stands at @p now_ms.
 * @param c      The controller; NULL is SRV_LINK_OFF.
 * @param now_ms The clock, ms.
 * @return The state.
 */
srv_link_t srv_node_link(const srv_node_t *c, uint32_t now_ms);

/**
 * @brief What SETUP shows at @p now_ms.
 * @param c      The controller; NULL gives an OFF view.
 * @param now_ms The clock, ms.
 * @param out    Receives the view; NULL does nothing.
 */
void srv_node_view(const srv_node_t *c, uint32_t now_ms, srv_view_t *out);

#ifdef __cplusplus
}
#endif
