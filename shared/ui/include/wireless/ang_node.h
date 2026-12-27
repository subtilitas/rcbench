/**
 * @file
 * @brief The angle node's controller on the panel: the angle role's
 *        handler on the rcnode central (rnode_ctl.h) with its scan
 *        (RNODE_SCAN_MAKER), the 20-byte RCNODE_T_ANG frames of
 *        protocols/rcnode taken from STREAM with the node's STATUS among
 *        them, the panel's zero and the CONTROL writes.  Pure C: the
 *        panel's `blec` task (firmware/panel/main/panel_ang.c) hands in the
 *        host stack's events and performs the actions.
 *
 * The rules it holds (docs/Nodes.md, "The angle node"):
 *
 * - The node is a measurement.  It drives no output, and a lost link is no
 *   error: the frames go stale after ANG_STALE_MS (300ms) and nothing else
 *   happens.
 * - A scan while the bench is ARMED is refused (ANG_SCAN_ARMED); one that
 *   runs at the switch to ARMED is stopped.
 * - A scan lists a device whose manufacturer data names the angle role
 *   (RCNODE_ROLE_ANGLE, 4); its name may come in the scan response.  A
 *   name alone lists nothing.  Other nodes and devices count as hidden.
 * - One node is bound by its address; a bound node is connected again after
 *   each drop without a scan, after the central's backoff.
 * - Frames count only from a node whose INFO, read once after each
 *   subscribe, names RCNODE_PROTO, the angle role and the board
 *   RCNODE_BOARD_WS185 (3) or RCNODE_BOARD_C6147 (4, discontinued; its
 *   nodes in use keep working).  INFO of another board reads ANG_LINK_BOARD
 *   and its frames are dropped.
 * - The node's battery and firmware come from the STATUS packets it sends
 *   on STREAM beside its frames.
 * - ZERO (ang_node_zero()) takes the last fresh frame's angles as the
 *   panel's zero, never saved, and writes RCNODE_OP_ZERO once so the node's
 *   screen reads 0.00° at the same moment.  A write the link's drop cut
 *   goes on the next link; one that timed out goes again, ANG_ZERO_TRIES
 *   writes in all; any other failure is the node's refusal (a node built
 *   before ZERO answers ATT error 0x13 by its operation) and is final: the
 *   panel's zero stays, the refusal counts in zero_refused, and ZERO writes
 *   nothing more on that link.  CLEAR ZERO forgets the panel's zero and a
 *   write still owed; the node's screen keeps its own.  A bind, a new address, an
 *   unbind and OFF forget it too: it belongs to one node.
 * - Warm-up: while the last fresh frame carries RCNODE_ANF_WARMING the
 *   node's die temperature still moves more than 0.2°C/min after its
 *   power-up.  ZERO is refused then (the caller shows why, the panel's
 *   zero stays as it was).  An owed ZERO write goes only after a frame
 *   has come on the current link, and only while the newest such frame
 *   carries no RCNODE_ANF_WARMING: the frame kept from a link before
 *   never releases it, because the node may have restarted and warm up
 *   again.  CONFIG, NAME, ROLE and LENGTH writes go while it waits.
 *   A frame that newly carries RCNODE_ANF_ZERO_REFUSED (clear in the
 *   frame before on this link, or the link's first frame) owes the ZERO
 *   again while the panel's zero is set: the node took the write and
 *   refused it after its acknowledgement.  Frames and angles flow as ever: a
 *   run on ANGLE SOURCE NODE is not refused.
 * - LENGTH (RCNODE_OP_LENGTH): the panel's RUDDER LENGTH, 10 to 500mm, goes
 *   to the node once on each link after INFO and again on each change, so
 *   the node's screen shows the trailing edge's travel with it; a LENGTH
 *   cleared on the panel goes as 0 once, which gives the node its own back.
 *   A node that refuses it (one built before LENGTH, ATT error 0x13) gets
 *   no more on that link, and len_refused counts it.
 * - Unbind: a STATUS with RCNODE_ST_UNBIND (the node's PWR key held 10s)
 *   forgets the node at the next step, as ang_node_unbind() does, and
 *   node_unbinds counts it; the panel keeps the cleared bind in SETUP.
 * - ANGLE SOURCE NODE: every frame taken goes to the node's own IMU model
 *   (imu.h, member m) through imu_feed_angles(), the angle about X as roll
 *   and about Y as pitch, yaw 0.0: the filter (NODE FILTER), the still
 *   time, the rate and the 300ms stale time are the BWT901CL's code with
 *   the node's values.  The model's zero is the panel's zero, the frame's
 *   angles at ZERO; zero_gen counts each zero taken or cleared and each
 *   bind, unbind and OFF (another node is another source), and gaps
 *   each frame that came ANG_STALE_MS or more after the one before.
 *   ang_node_reading() hands the reading to the frame task, which takes the
 *   servo runs' angle from it with imu_handout_next() and
 *   imu_handout_angle() as the IMU's (panel_ang.c).
 * - CONTROL writes go one at a time, ANG_CTL_MS (250ms) apart, the node's
 *   own settings (node_cfg_link.h: CONFIG asked once a link, NAME on
 *   SETUP's request, never while ARMED) after a ZERO owed, then LENGTH.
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
#include "imu.h"
#include "imu_ble.h"
#include "imu_sensor.h"
#include "node_cfg_link.h"
#include "rcnode.h"
#include "rnode_ctl.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The angle node's owner on the panel's hub (bleuart_hub.h): the
 *         top 3 bits of its machine's tokens, after the label printer's
 *         5. */
#define ANG_BLE_OWNER 6u

/** @brief Times. @{ */
#define ANG_CTL_MS   250u  /**< the least time between two CONTROL writes */
#define ANG_STALE_MS 300u  /**< a frame older than this is stale: 15 periods
                                of RCNODE_ANG_MS, the IMU's stale time */
#define ANG_ZERO_TRIES 3u  /**< ZERO writes for one ZERO when each times out */
/** @} */

/** @brief A LENGTH not sent on this link. */
#define ANG_LEN_UNSENT 0xFFFFu

/** @brief What SETUP sets: SET_ANODE_EN, the bound node and the RUDDER
 *         LENGTH. */
typedef struct {
    bool     en;                   /**< ANGLE NODE ON */
    char     addr[RNODE_ADDR_MAX]; /**< SET_TEXT_ANODE_ADDR: "" none */
    char     name[RNODE_NAME_MAX]; /**< SET_TEXT_ANODE_NAME */
    uint32_t bind_seq;             /**< the binds SETUP had kept when these
                                        values were read (rnode_cfg_t) */
    uint16_t len_mm;               /**< SET_RUDDER_LEN_MM: 0 none, else 10
                                        to 500; another value is not sent */
    uint8_t  filter;               /**< SET_NOD_FILTER, the model's low-pass:
                                        1 to 50 frames, held to that range */
} ang_cfg_t;

/** @brief Where the node stands, as SETUP's entry says; the first values
 *         are rnode_link_t's. */
typedef enum {
    ANG_LINK_OFF = 0,     /**< ANGLE NODE OFF */
    ANG_LINK_STARTING,    /**< Bluetooth LE starts */
    ANG_LINK_NO_BT,       /**< the host has no sync with the C6 */
    ANG_LINK_C6_FAILED,   /**< the C6's link failed: until a restart */
    ANG_LINK_NONE,        /**< no node bound */
    ANG_LINK_SCANNING,    /**< a scan runs */
    ANG_LINK_CONNECTING,  /**< bound, no link */
    ANG_LINK_NOT_NODE,    /**< the bound device has no rcnode service */
    ANG_LINK_WAITING,     /**< linked, INFO not read yet */
    ANG_LINK_WRONG,       /**< linked; INFO names another role or protocol */
    ANG_LINK_BOARD,       /**< linked; INFO names the angle role on a board
                               other than RCNODE_BOARD_WS185 and
                               RCNODE_BOARD_C6147 */
    ANG_LINK_QUIET,       /**< linked, no frame for ANG_STALE_MS */
    ANG_LINK_UP,          /**< frames within ANG_STALE_MS */
} ang_link_t;

/** @brief What a scan request got (rnode_scan_t's values). */
typedef enum {
    ANG_SCAN_STARTED = 0, /**< the scan runs */
    ANG_SCAN_ARMED,       /**< refused: the bench is ARMED */
    ANG_SCAN_NOT_READY,   /**< refused: OFF, Bluetooth not synced or a scan
                               runs */
} ang_scan_t;

/** @brief A command of SETUP > WIRELESS for the controller. */
typedef enum {
    ANG_CMD_NONE = RNODE_CMD_NONE,     /**< none */
    ANG_CMD_SCAN = RNODE_CMD_SCAN,     /**< SCAN FOR NODE */
    ANG_CMD_BIND = RNODE_CMD_BIND,     /**< bind the found node arg */
    ANG_CMD_UNBIND = RNODE_CMD_UNBIND, /**< forget the bound node */
    ANG_CMD_NAME = RNODE_CMD_NAME,     /**< NODE NAME to the linked node */
    ANG_CMD_ZERO = RNODE_CMD_ROLE,     /**< ZERO: the angles now as 0° */
    ANG_CMD_UNZERO,                    /**< CLEAR ZERO */
} ang_cmd_kind_t;

/** @brief One command (rnode_view.h). */
typedef rnode_cmd_t ang_cmd_t;

/** @brief What SETUP > WIRELESS shows of the node. */
typedef struct {
    RNODE_VIEW;           /**< the frame's members (rnode_view.h): link is
                               an ang_link_t; the node's name
                               "rcbench-ang-XXXX" without its own */
    uint8_t  info_role;   /**< the role its INFO named, 0 unread */
    uint8_t  info_proto;  /**< the protocol its INFO named, 0 unread */
    uint8_t  info_board;  /**< the board its INFO named, 0 unread */
    bool     bat_known;   /**< a STATUS came on this link */
    uint16_t bat_mv;      /**< its cell, mV; 0 with RCNODE_ST_BAT_NONE */
    uint16_t bat_flags;   /**< its RCNODE_ST_* flags */
    uint8_t  fw[3];       /**< its firmware, MAJOR, MINOR, PATCH, from the
                               STATUS; zeros while bat_known is false */
    bool     fresh;       /**< a frame within ANG_STALE_MS: the angles
                               below are current */
    int16_t  ang_x;       /**< the angle about X from the panel's zero,
                               0.01°, -18000 to 17999 */
    int16_t  ang_y;       /**< the angle about Y, alike */
    uint16_t qx;          /**< gravity in the Y-Z plane, 0.0001g */
    uint16_t qy;          /**< gravity in the X-Z plane, 0.0001g */
    uint16_t flags;       /**< the frame's RCNODE_ANF_* */
    int8_t   warm;        /**< the frame's temperature rate, 0.1°C/min */
    bool     zeroed;      /**< the panel's zero is set */
    bool     zero_none;   /**< the linked node refused ZERO: its screen
                               takes no zero, the panel's stands alone */
    uint16_t zero_refused;/**< ZEROs the node refused or would refuse,
                               counted: a change is the band's notice */
} ang_view_t;

/** @brief The controller.  Its members are private but for the tests. */
typedef struct {
    RNODE_CORE;              /**< the central and the link (rnode_ctl.h),
                                  first */
    ang_cfg_t    cfg;        /**< SETUP's values, the bind's after one */
    bool         have_frame; /**< frame holds a frame of this node */
    rcnode_ang_t frame;      /**< the last frame taken */
    uint32_t     frame_ms;   /**< when it came */
    uint32_t     frames;     /**< frames taken, counted */
    uint32_t     lost;       /**< frames missing by their seq */
    uint32_t     bad;        /**< stream packets that are no frame */
    bool         zeroed;     /**< the panel's zero is set */
    int16_t      zero_x;     /**< its angle about X, 0.01° */
    int16_t      zero_y;     /**< its angle about Y, 0.01° */
    bool         zero_due;   /**< RCNODE_OP_ZERO is owed to the node */
    bool         link_frame; /**< a frame came on this link: its flags
                                  are the node's warm-up now */
    bool         zref_was;   /**< the last frame on this link carried
                                  RCNODE_ANF_ZERO_REFUSED */
    uint8_t      zero_tries; /**< writes of this ZERO that timed out */
    bool         zero_none;  /**< the node refused ZERO on this link */
    uint32_t     zero_refused; /**< ZEROs refused, counted */
    uint8_t      wr_op;      /**< the write in flight, 0 none */
    bool         wr_any;     /**< a write went on this link */
    uint32_t     t_wr;       /**< when it went */
    uint32_t     writes;     /**< CONTROL writes handed to the central */
    uint32_t     wr_failed;  /**< writes refused or timed out */
    bool         bat_known;  /**< a STATUS came on this link */
    uint16_t     bat_mv;     /**< its cell, mV */
    uint16_t     bat_flags;  /**< its RCNODE_ST_* flags */
    uint8_t      fw[3];      /**< its firmware, MAJOR, MINOR, PATCH */
    uint16_t     len_sent;   /**< the LENGTH the node took on this link,
                                  ANG_LEN_UNSENT none */
    uint16_t     len_wr;     /**< the LENGTH in flight */
    bool         len_none;   /**< the node refused LENGTH on this link */
    uint32_t     len_refused; /**< LENGTH writes refused, counted */
    bool         unbind_due; /**< the node asked to be forgotten */
    uint32_t     node_unbinds; /**< unbinds the node asked for, counted */
    imu_t        m;          /**< the node's own IMU model: the frames'
                                  angles, X as roll, Y as pitch */
    bool         m_seen;     /**< the model took a frame since the bind */
    uint32_t     gaps;       /**< frames that came ANG_STALE_MS or more after
                                  the one before, counted */
    uint32_t     gap_at_ms;  /**< when the last of those went stale */
    uint32_t     zero_gen;   /**< zeros taken or dropped, counted */
    uint16_t     steep_was;  /**< the last frame's RCNODE_ANF_STEEP_* */
} ang_node_t;

/** @brief Clear: OFF, nothing bound.  @param c NULL does nothing. */
void ang_node_init(ang_node_t *c);

/**
 * @brief Take SETUP's values (rnode_config()).  OFF stops a scan, ends the
 *        link and forgets the zero; a new address binds it.
 * @param c      The controller.
 * @param cfg    The values; NULL does nothing.
 * @param now_ms The clock, ms.
 */
void ang_node_config(ang_node_t *c, const ang_cfg_t *cfg, uint32_t now_ms);

/**
 * @brief The panel's Bluetooth state.
 * @param c      The controller; NULL does nothing.
 * @param radio  The state.
 * @param now_ms The clock, ms.
 */
void ang_node_radio(ang_node_t *c, imu_radio_t radio, uint32_t now_ms);

/**
 * @brief SCAN FOR NODE: the list cleared and a scan of BLEU_SCAN_MS.
 * @param c      The controller.
 * @param armed  The bench is ARMED, or a switch to ARMED waits.
 * @param now_ms The clock, ms.
 * @return ANG_SCAN_ARMED while @p armed, counted in refused;
 *         ANG_SCAN_NOT_READY counted in scan_unready, and for NULL.
 */
ang_scan_t ang_node_scan(ang_node_t *c, bool armed, uint32_t now_ms);

/**
 * @brief Bind node @p i of the last scan, at once; the zero goes.
 * @param c      The controller.
 * @param i      Its index; one past the list is refused.
 * @param now_ms The clock, ms.
 * @return Whether it bound; cfg.addr and cfg.name then hold it.
 */
bool ang_node_bind(ang_node_t *c, uint8_t i, uint32_t now_ms);

/**
 * @brief Forget the bound node, at once: the link ends, cfg.addr and
 *        cfg.name are cleared, the last frame and the zero go.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 * @return false with nothing bound or @p c NULL: nothing changes.
 */
bool ang_node_unbind(ang_node_t *c, uint32_t now_ms);

/**
 * @brief One event of the host stack: a report to the scan, the rest to
 *        the central; a notification of STREAM decoded and a frame or the
 *        battery taken; INFO's read taken.
 * @param c      The controller.
 * @param e      The event; NULL does nothing.
 * @param now_ms The clock, ms.
 */
void ang_node_event(ang_node_t *c, const bleu_evt_t *e, uint32_t now_ms);

/**
 * @brief Advance to @p now_ms: a scan stopped at ARMED, the central's next
 *        action, else a CONTROL write when one is due.  Call until it
 *        returns false, at least every 10ms.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 * @param armed  The bench is ARMED, or a switch to ARMED waits.
 * @param out    Receives the action.
 * @return true when @p out holds one.
 */
bool ang_node_step(ang_node_t *c, uint32_t now_ms, bool armed,
                   bleu_act_t *out);

/**
 * @brief ZERO: the last fresh frame's angles as the panel's zero, and
 *        RCNODE_OP_ZERO owed to the node; to a node that refused ZERO on
 *        this link nothing is owed, and zero_refused counts it.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 * @return false, and nothing changes, without a frame within ANG_STALE_MS,
 *         while that frame carries RCNODE_ANF_WARMING, or for NULL.
 */
bool ang_node_zero(ang_node_t *c, uint32_t now_ms);

/**
 * @brief CLEAR ZERO: the panel's zero forgotten, and a ZERO write still
 *        owed with it.  The node's screen keeps its own zero: no write
 *        takes it back.
 * @param c The controller.
 * @return false while no zero is set, or for NULL.
 */
bool ang_node_unzero(ang_node_t *c);

/**
 * @brief SETUP's NODE NAME for the linked node (node_cfg_link.h).
 * @param c     The controller.
 * @param name  The name; "" clears it.
 * @param armed The bench is ARMED, or a switch to ARMED waits.
 * @return NCL_REQ_OK when queued, or the refusal; NCL_REQ_UNKNOWN for a
 *         NULL controller.
 */
ncl_req_t ang_node_name(ang_node_t *c, const char *name, bool armed);

/**
 * @brief Where the node stands at @p now_ms.
 * @param c      The controller; NULL is ANG_LINK_OFF.
 * @param now_ms The clock, ms.
 * @return The state.
 */
ang_link_t ang_node_link(const ang_node_t *c, uint32_t now_ms);

/**
 * @brief What SETUP shows at @p now_ms.
 * @param c      The controller; NULL gives an OFF view.
 * @param now_ms The clock, ms.
 * @param out    Receives the view; NULL does nothing.
 */
void ang_node_view(const ang_node_t *c, uint32_t now_ms, ang_view_t *out);

/**
 * @brief The last frame as the node sent it, without the panel's zero, and
 *        its age.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 * @param out    Receives it.
 * @param age_ms Receives its age, ms.
 * @return false, and nothing written, without a frame of the bound node,
 *         while OFF, or for a NULL argument.
 */
bool ang_node_frame(const ang_node_t *c, uint32_t now_ms, rcnode_ang_t *out,
                    uint32_t *age_ms);

/** @brief What ANGLE SOURCE NODE reads of the node, for the frame task. */
typedef struct {
    imu_reading_t r;         /**< the model's reading (imu_reading()) */
    uint32_t      gaps;      /**< ang_node_t's gaps */
    uint32_t      gap_at_ms; /**< when the last gap went stale */
    uint32_t      zero_gen;  /**< ang_node_t's zero_gen */
    uint16_t      flags;     /**< the last frame's RCNODE_ANF_* flags */
} ang_reading_t;

/**
 * @brief The node's IMU model's reading with its gaps and its zero's
 *        generation.
 * @param c   The controller; NULL gives a reading that is not valid.
 * @param out Receives it; NULL does nothing.
 */
void ang_node_reading(const ang_node_t *c, ang_reading_t *out);

/**
 * @brief A reading as it goes on to SERVO, as imu_handout_angle() hands
 *        the IMU's, and no reading while the last frame flags the hinge of
 *        @p axis too steep (RCNODE_ANF_STEEP_X or _Y): under 0.50g of
 *        gravity on that axis its angle is not measurable.
 * @param r    The reading.
 * @param axis NODE AXIS: IMU_AXIS_X or IMU_AXIS_Y.
 * @param neg  NODE SIGN negative.
 * @param out  Takes the angle while the reading is valid and the axis
 *             level enough; untouched otherwise.
 * @return Whether @p out was written; false for NULL.
 */
bool ang_handout_angle(const ang_reading_t *r, imu_axis_t axis, bool neg,
                       servo_angle_in_t *out);

/**
 * @brief Gravity in the node's frame at a reading, its ZERO left out.
 * @param r   The reading; NULL gives none.
 * @param out Receives it, SERVO_GRAV_NONE without a reading to use.
 */
void ang_node_gravity(const ang_reading_t *r, servo_grav_t *out);

/**
 * @brief An angle from a zero, wrapped into -18000 to 17999.
 * @param a    The angle, 0.01°.
 * @param zero The zero, 0.01°.
 * @return a - zero, 0.01°, wrapped.
 */
int16_t ang_node_from_zero(int16_t a, int16_t zero);

#ifdef __cplusplus
}
#endif
