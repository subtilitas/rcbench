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
#include "link_pages.h"
#include "rcnode.h"
#include "rnode_ctl.h"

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
#define SRV_STALE_MS 500u  /**< a frame older than this is stale: 5 of
                                RCNODE_SRV_MS */
#define SRV_KA_SLACK_MS 150u /**< an ARM or LANG owed goes before a
                                KEEPALIVE that is due while the last one
                                is younger than this: half the node's
                                300ms, so a write of up to 150ms each way
                                keeps both moving */
/** @} */

/** @brief The ARM value the panel sends: LINK_ARM_ALL, every role. */
#define SRV_ARM_ALL LINK_ARM_ALL

/** @brief What SETUP sets: SET_SNODE_EN, the bound node and the language. */
typedef struct {
    bool     en;                   /**< SERVO NODE ON */
    char     addr[RNODE_ADDR_MAX]; /**< SET_TEXT_SNODE_ADDR: "" none */
    char     name[RNODE_NAME_MAX]; /**< SET_TEXT_SNODE_NAME */
    uint32_t bind_seq;             /**< the binds SETUP had kept when these
                                        values were read (rnode_cfg_t) */
    uint8_t  lang;                 /**< RCNODE_LANG_* for the node's screen */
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
} srv_arm_t;

/** @brief A command of SETUP > WIRELESS for the controller. */
typedef enum {
    SRV_CMD_NONE = RNODE_CMD_NONE,     /**< none */
    SRV_CMD_SCAN = RNODE_CMD_SCAN,     /**< SCAN FOR NODE */
    SRV_CMD_BIND = RNODE_CMD_BIND,     /**< bind the found node arg */
    SRV_CMD_UNBIND = RNODE_CMD_UNBIND, /**< forget the bound node */
    SRV_CMD_ARM = RNODE_CMD_ROLE,      /**< ARM, after the row's 2s hold */
    SRV_CMD_SAFE,                      /**< SAFE, on the press */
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
    bool     ka_flowing;   /**< a KEEPALIVE went within 3 of SRV_KA_MS */
    uint16_t arm_refused;  /**< ARMs refused here, counted: a change is
                                the band's notice */
    uint8_t  arm_why;      /**< the last refusal's srv_arm_t */
    uint8_t  events;       /**< RCNODE_SEV_* of the frames since the link
                                came up */
    uint8_t  fw[3];        /**< the node's firmware from STATUS */
    bool     fw_known;     /**< a STATUS came on this link */
} srv_view_t;

/** @brief The controller.  Its members are private but for the tests. */
typedef struct {
    RNODE_CORE;              /**< the central and the link, first */
    srv_cfg_t    cfg;        /**< SETUP's values, the bind's after one */
    bool         have_frame; /**< frame holds a frame of this link */
    rcnode_srv_t frame;      /**< the last frame taken */
    uint32_t     frame_ms;   /**< when it came */
    uint32_t     frames;     /**< frames taken, counted */
    uint32_t     lost;       /**< frames missing by their seq */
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
    uint32_t     errors;     /**< a live node lost, counted */
    bool         unbind_due; /**< the node asked to be forgotten */
} srv_node_t;

/** @brief Clear: OFF, nothing bound.  @param c NULL does nothing. */
void srv_node_init(srv_node_t *c);

/**
 * @brief Take SETUP's values (rnode_config()).  OFF stops a scan and ends
 *        the link; a new address binds it.
 * @param c      The controller.
 * @param cfg    The values; NULL does nothing.
 * @param now_ms The clock.
 */
void srv_node_config(srv_node_t *c, const srv_cfg_t *cfg, uint32_t now_ms);

/**
 * @brief The panel's Bluetooth state.
 * @param c      The controller; NULL does nothing.
 * @param radio  The state.
 * @param now_ms The clock.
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
 * @param now_ms The clock.
 * @return SRV_SCAN_ARMED while @p armed, counted in refused;
 *         SRV_SCAN_NOT_READY counted in scan_unready, and for NULL.
 */
srv_scan_t srv_node_scan(srv_node_t *c, bool armed, uint32_t now_ms);

/**
 * @brief Bind node @p i of the last scan, at once.
 * @param c      The controller.
 * @param i      Its index; one past the list is refused.
 * @param now_ms The clock.
 * @return Whether it bound; cfg.addr and cfg.name then hold it.
 */
bool srv_node_bind(srv_node_t *c, uint8_t i, uint32_t now_ms);

/**
 * @brief Forget the bound node, at once: the link ends, which the node
 *        takes as PANEL LOST; cfg.addr and cfg.name are cleared.
 * @param c      The controller.
 * @param now_ms The clock.
 * @return false with nothing bound or @p c NULL: nothing changes.
 */
bool srv_node_unbind(srv_node_t *c, uint32_t now_ms);

/**
 * @brief One event of the host stack: a report to the scan, the rest to
 *        the central; a notification of STREAM decoded and a frame or a
 *        STATUS taken; INFO's read taken.
 * @param c      The controller.
 * @param e      The event; NULL does nothing.
 * @param now_ms The clock.
 */
void srv_node_event(srv_node_t *c, const bleu_evt_t *e, uint32_t now_ms);

/**
 * @brief Advance to @p now_ms: a scan stopped at ARMED, the central's next
 *        action, else the write due: STOP, SAFE, a KEEPALIVE, ARM, LANG,
 *        in that order.  Call until it returns false, at least every 10ms.
 * @param c      The controller.
 * @param now_ms The clock.
 * @param armed  The bench is ARMED, or a switch to ARMED waits.
 * @param out    Receives the action.
 * @return true when @p out holds one.
 */
bool srv_node_step(srv_node_t *c, uint32_t now_ms, bool armed,
                   bleu_act_t *out);

/**
 * @brief ARM, after the page's 2s hold: owed to the node.
 * @param c      The controller.
 * @param now_ms The clock.
 * @return SRV_ARM_OK, or why not, counted in arm_refused; SRV_ARM_NO_NODE
 *         for NULL.
 */
srv_arm_t srv_node_arm(srv_node_t *c, uint32_t now_ms);

/**
 * @brief SAFE, on the press: owed to a linked node, an ARM owed dropped.
 * @param c The controller.
 * @return false without a node whose INFO stands, or for NULL; the ARM
 *         owed goes all the same.
 */
bool srv_node_safe(srv_node_t *c);

/**
 * @brief A live node lost, counted: the panel acts on each new count as
 *        on an error.
 * @param c The controller; NULL reads 0.
 * @return The count.
 */
uint32_t srv_node_errors(const srv_node_t *c);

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
 * @param now_ms The clock.
 * @return The state.
 */
srv_link_t srv_node_link(const srv_node_t *c, uint32_t now_ms);

/**
 * @brief What SETUP shows at @p now_ms.
 * @param c      The controller; NULL gives an OFF view.
 * @param now_ms The clock.
 * @param out    Receives the view; NULL does nothing.
 */
void srv_node_view(const srv_node_t *c, uint32_t now_ms, srv_view_t *out);

#ifdef __cplusplus
}
#endif
