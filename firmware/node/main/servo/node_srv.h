/**
 * @file
 * @brief The servo role (CONFIG_RCNODE_ROLE_SERVO): the servo
 *        node's ES3C28P.  How its parts meet.
 *
 * Task `srv` (node_srv_link.c) owns the UART link to the Core2350B, the
 * IOmcu of board 3, and the policy (node_srv_policy.h).  It polls the IOmcu
 * (node_srv_poll.h) and, between and during its exchanges, runs the pump:
 * the panel's events into the policy, the policy's step, the heartbeat on
 * IO21 and the RUN pulse on IO14 (node_srv_hb.c).  A pump runs at least
 * every 2ms while the task runs.
 *
 * The panel's operations reach `srv` through node_srv_post_*(), callable
 * from any task: a queue for KEEPALIVE, ARM, RUN, ACCEPT, the card's hold
 * and ON; counts for STOP and SAFE and bits for OFF, which no full queue
 * can drop (node_srv_evq.h).  A STOP or SAFE goes before everything posted
 * before it (node_srv_pump.h).  THROTTLE has a mailbox of its own that
 * keeps the newest (node_srv_subq.h), as the channel operations
 * (node_srv_chan.h) and the page tunnel (node_srv_tunq.h) have theirs.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "link_msg.h"
#include "link_pages_bench.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_pass.h"
#include "link_pages_power.h"
#include "link_pages_prog.h"
#include "link_pages_status.h"
#include "link_pages_supply.h"
#include "node_srv_ask.h"
#include "node_srv_policy.h"
#include "rcnode.h"
#include "rcnode_tun.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief node_srv_post_power()'s target: the rail; else bit k is port k. */
#define NODE_SRV_PW_RAIL 0x8000u
/** @brief In pw_what and the OFFs owed: board 3's PD mini (SUPPLY OUTPUT),
 *         switched by the node for a RAIL ON. */
#define NODE_SRV_PW_SUPPLY 0x4000u

/** @brief How the screen's last ON ended, or how a refused OFF went on. */
typedef enum {
    NODE_SRV_PWR_TAKEN = 0,  /**< acknowledged */
    NODE_SRV_PWR_REFUSED,    /**< refused by the node (pw_why) */
    NODE_SRV_PWR_NACK,       /**< refused by the IOmcu (pw_nack) */
    NODE_SRV_PWR_NO_ANSWER,  /**< unanswered, or given up on its way */
    NODE_SRV_PWR_TIMEOUT,    /**< board 3: the PD mini not at its voltage in NSP_WAIT_MS */
    NODE_SRV_PWR_SUPPLY_OFF, /**< board 3: the PD mini went off while the ON waited */
    NODE_SRV_PWR_PORTS_OFF,  /**< a port's OFF refused (pw_nack): PORT_WANT 0, every port off */
    NODE_SRV_PWR_ALL_OFF,    /**< an OFF refused with no safer write after it: the all-off writes */
} node_srv_pwr_t;

/**
 * @brief What the view's IDENTITY register 9 (the firmware's rc) holds when
 *        the IOmcu does not report one: before protocol 4.50, or a read
 *        without data.
 */
#define NODE_SRV_RC_UNKNOWN 0xFFFFu

/** @brief The node's view of the IOmcu: the pages as last read. */
typedef struct {
    node_srv_pol_t pol;                     /**< the policy's state */
    nsa_t    ask;                           /**< the ARM card (node_srv_ask.h) */
    uint8_t  ask_left_s;                    /**< its seconds left, 0 when closed */
    bool     run_free;                      /**< RCNODE_OP_SRV_GRANT is taken here (nsw_can_go()) */
    uint8_t  run_port;                      /**< the port a panel's grant runs, or the row's last
                                                 one between two ports, 1 to 9; 0 none */
    bool     run_next;                      /**< between two ports of a row */
    uint8_t  run_addr[6];                   /**< the panel that runs it */
    char     who[RCNODE_UNAME_MAX + 1u];    /**< the linked panel's name (RCNODE_OP_SRV_WHO); "" not told */
    bool     beat;                          /**< the heartbeat edges */
    bool     linked;                        /**< IDENTITY taken since the last loss */
    uint16_t identity[LINK_ID_ALL];         /**< IDENTITY */
    uint16_t status[LINK_ST_COUNT];         /**< STATUS */
    uint16_t power[LINK_PW_COUNT_MA];       /**< POWER; registers 6 to 12 from board 4, RAIL_MA (15) from 4.49 */
    uint16_t supply[LINK_SP_COUNT];         /**< SUPPLY */
    uint16_t win_a[LINK_MAX_REGS];          /**< SENSE_WIN_A */
    uint16_t win_b[LINK_MAX_REGS];          /**< SENSE_WIN_B */
    uint16_t pass[LINK_PA_COUNT];           /**< PASS: node_srv_view_pass() */
    uint16_t pass_stat[LINK_PT_COUNT];      /**< PASS_STAT: node_srv_view_pass() */
    uint16_t channels[LINK_CH_ALL];         /**< CHANNELS and CHANNELS_HI: board 4 without PASS */
    uint16_t bench[LINK_BN_COUNT];          /**< BENCH while a throttle is bound */
    uint16_t outputs[LINK_OS_ALL];          /**< OUTPUTS and OUTPUTS_HI */
    uint16_t chan_cfg[LINK_CC_ALL];         /**< CHAN_CFG and CHAN_CFG_HI */
    uint16_t prog[LINK_PG_REGS];            /**< PROG: the programming ports' pins and functions */
    uint16_t board;                         /**< IDENTITY's board, 0 before it */
    uint16_t throttle;                      /**< THROTTLE as CONTROL last wrote it */
    uint8_t  pw_seq;                        /**< counts the screen's ONs that ended */
    uint8_t  offs_here;                     /**< counts the OFFs pressed on this screen, wrapping */
    uint8_t  pw_result;                     /**< node_srv_pwr_t of the last */
    uint8_t  pw_why;                        /**< its node_srv_pw_why_t */
    uint8_t  pw_nack;                       /**< its LINK_NACK_* */
    bool     pw_rail_busy;                  /**< a RAIL ON under way (nsp_rail_busy()) */
    bool     pw_sup_mine;                   /**< board 3: the node switched the PD mini on */
    uint16_t pw_what;                       /**< its target: NODE_SRV_PW_RAIL or a port's bit;
                                                 with NODE_SRV_PW_SUPPLY when the PD mini's step ended it */
    uint32_t read_rows;                     /**< bit r: poll row r read since the last IDENTITY taken */
    uint32_t stale_rows;                    /**< bit r: row r's page may have changed since its last read
                                                 (a tunnel WRITE, nthr_wrote()); cleared by its next read */
    uint32_t need_rows;                     /**< the rows the screen waits for after it */
    uint32_t absent_rows;                   /**< bit r: row r's page answered BAD_PAGE since
                                                 the last IDENTITY taken; never data */
    uint16_t id_gen;                        /**< counts the IDENTITYs taken: node_srv_view_forget() */
    uint16_t pass_gen;                      /**< counts the PASS reads taken as data, wrapping */
    uint32_t exchanges;                     /**< requests answered, wrapping */
    uint32_t unanswered;                    /**< requests that ended unanswered */
    uint32_t nacks;                         /**< answers that were refusals */
    uint32_t refused;                       /**< frames dropped by the UART framing or decode */
    uint32_t preempted;                     /**< requests given up for the all-off writes */
    uint32_t run_pulses;                    /**< RUN pulses sent */
    uint32_t beats;                         /**< heartbeat edges sent */
} node_srv_view_t;

/** @brief What the console's line and the role's STATUS take of the view:
 *         a few words instead of a copy of it on a small stack. */
typedef struct {
    node_srv_panel_t panel;      /**< the panel as the band shows it */
    node_srv_arm_t   arm;        /**< the switch to ARMED */
    bool     iomcu_lost;         /**< no answer for NODE_SRV_IOMCU_MS */
    bool     linked;             /**< IDENTITY taken */
    bool     beat;               /**< the heartbeat edges */
    uint16_t faults;             /**< STATUS FAULTS */
    uint16_t id_major;           /**< IDENTITY's protocol major */
    uint16_t id_minor;           /**< its minor */
    uint16_t id_board;           /**< its board */
    uint16_t power[6];           /**< POWER registers 0 to 5 */
    uint16_t sp_flags;           /**< SUPPLY FLAGS */
    uint16_t sp_mv;              /**< SUPPLY V_MV */
    uint16_t sp_ma;              /**< SUPPLY I_MA */
    uint32_t exchanges;          /**< as the view's */
    uint32_t unanswered;         /**< as the view's */
    uint32_t nacks;              /**< as the view's */
    uint32_t refused;            /**< as the view's */
    uint32_t preempted;          /**< as the view's */
    uint32_t run_pulses;         /**< as the view's */
    uint32_t beats;              /**< as the view's */
} node_srv_sum_t;

/* ------------------------------------------------------------ the panel */

/**
 * @brief The `srv` task: a console line for each event the policy
 *        collected (STOP, PANEL LOST, IOMCU LOST, ARM failed, ARMED).
 *        ARM failed names the reason (node_srv_arm_why_name()).
 * @param ev      NODE_SRV_EV_* bits.
 * @param arm_why The policy's arm_why, for the ARM failed line.
 */
void node_srv_log_events(uint8_t ev, uint8_t arm_why);

/**
 * @brief A KEEPALIVE.
 * @param stop Its STOP flag.
 */
void node_srv_post_keepalive(bool stop);

/** @brief STOP: taken by the next pump whatever else is queued. */
void node_srv_post_stop(void);

/** @brief STOP pressed on the node: its screen or its console. */
void node_srv_post_stop_here(void);

/**
 * @brief An ARM from a central: opens the ARM card on the screen; only its
 *        2s hold (node_srv_post_ask_hold()) hands it to the policy.
 * @param roles LINK_ARM_ALL, or LINK_ARM_THROTTLE and LINK_ARM_SURFACE.
 * @param addr  The central's address, least significant byte first.
 */
void node_srv_post_arm(uint16_t roles, const uint8_t addr[6]);

/**
 * @brief An ARM from a central whose link the node counts as a bond
 *        (nbd_bonded()) at the write: while APP MODE is on the pump hands
 *        it to the policy without the card (nsg_arm()); otherwise as
 *        node_srv_post_arm().
 * @param roles LINK_ARM_ALL, or LINK_ARM_THROTTLE and LINK_ARM_SURFACE.
 * @param addr  The central's address, least significant byte first.
 */
void node_srv_post_arm_bonded(uint16_t roles, const uint8_t addr[6]);

/**
 * @brief The 2s hold on the ARM card numbered seq.
 * @param seq nsa_t's seq as the screen drew it.
 */
void node_srv_post_ask_hold(uint8_t seq);

/**
 * @brief A press on the ARM card numbered seq ended before its 2s.
 * @param seq nsa_t's seq as the screen drew it.
 */
void node_srv_post_ask_release(uint8_t seq);

/**
 * @brief An ACCEPT (RCNODE_OP_SRV_ACCEPT): the ACCEPT card, whose 2s hold
 *        accepts the link and ends a latch without arming.
 * @param addr The writing central's address; NULL gives zeros.
 */
void node_srv_post_accept(const uint8_t addr[6]);

/**
 * @brief node_srv_post_accept() from a bonded link: while APP MODE is on the
 *        link is accepted without the card (nsg_accept()).
 * @param addr The writing central's address; NULL gives zeros.
 */
void node_srv_post_accept_bonded(const uint8_t addr[6]);

/**
 * @brief The linked panel's name (RCNODE_OP_SRV_WHO), until the link ends.
 * @param name It, 1 to RCNODE_UNAME_MAX characters.
 */
void node_srv_post_who(const char *name);

/**
 * @brief A run's ARM or its end (RCNODE_OP_SRV_RUN), or a panel's hold for a
 *        run (RCNODE_OP_SRV_GRANT): node_srv_grant.h has the rules.
 * @param c    The write.
 * @param addr The writing central's address; NULL gives zeros.
 */
void node_srv_post_run(const rcnode_ctl_t *c, const uint8_t addr[6]);

/**
 * @brief node_srv_post_run() from a bonded link.
 * @param c    The write.
 * @param addr The writing central's address; NULL gives zeros.
 */
void node_srv_post_run_bonded(const rcnode_ctl_t *c, const uint8_t addr[6]);

/**
 * @brief A tunnel batch (RCNODE_OP_SRV_TUN) from the GATT callback: into
 *        the mailbox of one, or answered BUSY at once when it is full
 *        (node_srv_tunq.c).
 * @param t The batch, decoded.
 */
void node_srv_post_tun(const rcnode_tun_t *t);

/** @brief SAFE (DISARM). */
void node_srv_post_safe(void);

/**
 * @brief The screen's RESTART, after its 2s hold.  The `srv` task checks
 *        the live state (nss_restart_check()) when it takes the request.
 *        It refuses with a log line unless SAFE with the IOmcu's pages
 *        read, the rail and every port off, no ARM card open and no ON
 *        waiting.  Otherwise it owes the rail's and the ports' OFF, takes
 *        no ON, ARM or RUN after it, and restarts the node once the OFF is
 *        answered, 100ms at the earliest and 500ms at the latest.
 */
void node_srv_post_restart(void);

/**
 * @brief The screen's switch.  An ON is posted only after its 2s hold and
 *        is judged by node_srv_pol_power_on() before it is sent; its end
 *        shows in the view (pw_seq).  An OFF is owed at once and repeated
 *        until the IOmcu answers it.
 * @param on   ON: RAIL 1 or the port's PORT_WANT bit set; else OFF.
 * @param what NODE_SRV_PW_RAIL, or bit k for port k (0 to 8).
 */
void node_srv_post_power(bool on, uint16_t what);

/**
 * @brief An OFF pressed on this screen: node_srv_post_power()'s OFF, counted
 *        for the frame first (RCNODE_SF_OFFS_MASK), so that a run or a
 *        session of the panel ends by it.  A central's OFF and the node's
 *        own are not counted.
 * @param what NODE_SRV_PW_RAIL and port bits; without either nothing
 *             happens.
 */
void node_srv_post_off_here(uint16_t what);

/**
 * @brief A central's switch (RCNODE_OP_SRV_POWER), sent after the 2s hold
 *        on the central's own screen: an ON is judged by
 *        node_srv_pol_power_on() as the screen's ON, its end shows in the
 *        view (pw_seq) and on the node's band as the screen's; an OFF is
 *        node_srv_post_power()'s OFF.
 * @param on   ON or OFF.
 * @param what NODE_SRV_PW_RAIL, or bit k for port k (0 to 8).
 */
void node_srv_post_power_ble(bool on, uint16_t what);

/** @brief RCNODE_OP_SRV_PWREP: RCNODE_T_SRV_PW on STREAM beside every
 *         RCNODE_T_SRV until the link ends. */
void node_srv_post_pwrep(void);

/**
 * @brief A channel operation of the central, or a KAT's clock:
 *        RCNODE_OP_SRV_WINREP, _KAT, _SETMV, _SOURCE, _PEAKS or _CMD.  The
 *        `srv` task judges and does them (node_srv_win.h); a SETMV, SOURCE
 *        or PEAKS waits in a queue of NSW_FIFO, a CMD replaces the one
 *        before it.
 * @param c The decoded write; another op does nothing.
 */
void node_srv_post_chan(const rcnode_ctl_t *c);

/**
 * @brief Whether a central's PEAKS asked to reset the screen's peaks since
 *        the last call: the display task's question.
 * @return true once per request.
 */
bool node_srv_link_take_peaks(void);

/* ------------------------------------------------------------- the link */

/** @brief Start the UART and the `srv` task. */
void node_srv_link_start(void);

/**
 * @brief A copy of the view.
 * @param out Receives it.
 */
void node_srv_link_view(node_srv_view_t *out);

/**
 * @brief The view's summary.
 * @param out Receives it.
 */
void node_srv_link_sum(node_srv_sum_t *out);

/**
 * @brief The console's keep-alive source: while on, `srv` takes a KEEPALIVE
 *        every 50ms and a link as from a connected panel; off is a
 *        disconnect.  For the bench without a panel; it arms nothing.
 * @param on On or off.
 */
void node_srv_link_console_ka(bool on);

/** @brief Whether the console's keep-alive source is on.
 *  @return True when the console's keep-alive source is on. */
bool node_srv_link_console_ka_on(void);

/* ------------------------------------------------------------- the pins */

/** @brief IO21 (HEARTBEAT) and IO14 (RUN's MOSFET) as outputs, both low. */
void node_srv_hb_init(void);

/**
 * @brief Drive IO21.
 * @param level The level heartbeat_gen_step() returned.
 */
void node_srv_hb_set(bool level);

/** @brief Hold RUN low for NODE_SRV_RUN_PULSE_MS: IO14 high, then low. */
void node_srv_hb_run_pulse(void);

/**
 * @brief A control write of the panel, from the GATT callback: KEEPALIVE,
 *        STOP, ARM and SAFE posted to `srv` at once.
 * @param c    The decoded write.
 * @param addr The writing central's address, for the ARM card; NULL gives
 *             zeros.
 * @param bonded The writing link is a bond (node_srv_bsec_bonded()): an
 *             ARM goes to node_srv_post_arm_bonded().
 * @return true when it was one of those four; false leaves it to the
 *         node task (LANG).
 */
bool node_srv_ble_control(const rcnode_ctl_t *c, const uint8_t addr[6],
                          bool bonded);

/**
 * @brief A tunnel write (RCNODE_OP_SRV_TUN) from the GATT callback:
 *        decoded, then node_srv_frame_tunnel().
 * @param b The bytes.
 * @param n Their count.
 * @return rcnode_dec_tun()'s answer; RCNODE_OK when posted.
 */
rcnode_err_t node_srv_ble_tunnel(const uint8_t *b, size_t n);

/** @brief Register the console's `srv` command. */
void node_srv_console_register(void);

/* ----------------------------------------------------------- the screen */

/** @brief Start the `sdisp` task: the display, the touch and the frames
 *         of the servo screen (node_srv_disp.c). */
void node_srv_disp_start(void);

/** @brief Show that the image is not complete (nspl_draw_refused()) in place
 *         of the `sdisp` task's screens; no touch, no button. */
void node_srv_disp_refused(void);

/**
 * @brief The panel's LANG: the screen's language while a panel is linked.
 * @param lang RCNODE_LANG_*; another value is English.
 */
void node_srv_disp_lang(uint8_t lang);

#ifdef __cplusplus
}
#endif
