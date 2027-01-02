/**
 * @file
 * @brief What SETUP > WIRELESS shows of the power node and asks of it: the
 *        link's states, the view, the commands and SETUP's values
 *        (pnode_ctl.h holds the controller that fills and takes them).
 *        Types alone, so the pane's code needs neither the central nor the
 *        meter.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "rcnode.h"
#include "rnode_view.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Sizes. @{ */
#define PNODE_ADDR_MAX  RNODE_ADDR_MAX  /**< "A0:B1:C2:7F:3A:10 P" + NUL */
#define PNODE_NAME_MAX  RNODE_NAME_MAX  /**< a name from a scan + NUL */
#define PNODE_FOUND_MAX RNODE_FOUND_MAX /**< nodes a scan lists */
/** @} */

/** @brief What SETUP sets: SET_PNODE_EN, the bound node, SET_I228_SRC,
 *         SET_PNODE_UOHM. */
typedef struct {
    bool en;                    /**< POWER NODE ON */
    bool src_node;              /**< INA228 SOURCE is NODE */
    uint16_t shunt_uohm;        /**< NODE SHUNT, µΩ, for the node's SHUNT
                                     write; 0 sends none */
    char addr[PNODE_ADDR_MAX];  /**< SET_TEXT_PNODE_ADDR: "" none */
    char name[PNODE_NAME_MAX];  /**< SET_TEXT_PNODE_NAME */
    uint32_t bind_seq;          /**< the binds SETUP had kept when these
                                     values were read (pnode_ctl_t's
                                     bind_seq): values read before the
                                     last bind was kept carry an address
                                     older than it, which is not taken */
} pnode_cfg_t;

/** @brief A node a scan found (rnode_view.h). */
typedef rnode_dev_t pnode_dev_t;

/** @brief Where the node stands, as SETUP's entry and the band say. */
typedef enum {
    PNODE_LINK_OFF = 0,    /**< POWER NODE OFF */
    PNODE_LINK_STARTING,   /**< Bluetooth LE starts */
    PNODE_LINK_NO_BT,      /**< the host has no sync with the C6 */
    PNODE_LINK_C6_FAILED,  /**< the C6's link failed: until a restart */
    PNODE_LINK_NONE,       /**< no node bound */
    PNODE_LINK_SCANNING,   /**< a scan runs */
    PNODE_LINK_CONNECTING, /**< bound, no link */
    PNODE_LINK_NOT_NODE,   /**< the bound device has no rcnode service, or
                                its INFO names another role */
    PNODE_LINK_WAITING,    /**< linked, INFO unread or no window yet */
    PNODE_LINK_PROTO,      /**< INFO names another protocol */
    PNODE_LINK_SETUP,      /**< INFO's INA228 set-up is not one
                                ina228_calibrate() gives */
    PNODE_LINK_NO_SENSOR,  /**< windows come; the INA228 is not online */
    PNODE_LINK_UNREAD,     /**< windows come without a reading: the node cannot
                                read its shunt or its INA228's address */
    PNODE_LINK_UP,         /**< a reading within PNODE_STALE_MS */
    PNODE_LINK_STALE,      /**< linked; no reading for PNODE_STALE_MS */
    PNODE_LINK_LOST,       /**< the link dropped after a reading */
} pnode_link_t;

/** @brief What a scan request got. */
typedef enum {
    PNODE_SCAN_STARTED = 0, /**< the scan runs */
    PNODE_SCAN_ARMED,       /**< refused: the bench is ARMED */
    PNODE_SCAN_NOT_READY,   /**< refused: POWER NODE OFF, Bluetooth not
                                 synced or a scan runs */
} pnode_scan_t;

/** @brief What SETUP > WIRELESS shows of the node. */
typedef struct {
    RNODE_VIEW;             /**< the frame's members (rnode_view.h): link is
                                 a pnode_link_t, the found list strongest
                                 first; the node's settings are NAME and
                                 ADDRESS, its name "rcbench-pwr-XXXX"
                                 without one */
    uint8_t     proto;      /**< the protocol its INFO named, 0 unread */
    bool        have_info;  /**< INFO was taken on this link */
    uint8_t     i228_addr;  /**< the INA228's address INFO named, 0 none
                                 found */
    uint16_t    shunt_uohm; /**< the shunt INFO named, µΩ */
    uint8_t     adcrange;   /**< the INA228's ADCRANGE INFO named, 0 or 1 */
    uint32_t    fs_ma;      /**< the full scale of that range over that
                                 shunt, mA (rcnode_fs_ma()); 0 for a range
                                 past 1 */
    uint16_t    shunt_refused; /**< SHUNT writes the node refused, counted:
                                    a change is a refusal to show */
    uint8_t     i228_set;   /**< its INA228 ADDRESS: 0 AUTO, else fixed; AUTO
                                 as well with addr_unread */
    bool        addr_unread; /**< the node cannot read its INA228 ADDRESS */
    bool        shunt_unread; /**< it cannot read its shunt: shunt_uohm and
                                   fs_ma are a default's */
    bool        range_known; /**< its CONFIG names a range choice: a node
                                  built before NODE RANGE names none */
    uint8_t     range_set;  /**< its NODE RANGE, RCNODE_RANGE_* */
    bool        front_known; /**< the node named its voltage factor and
                                  direction on this link */
    bool        front_old;  /**< a node built before them: its values are
                                 uncorrected and it needs the update */
    uint16_t    factor;     /**< its voltage factor, 0.001 steps;
                                 RCNODE_FACTOR_NONE when it cannot read it */
    bool        reversed;   /**< its current direction is reversed */
    uint16_t    adopt_uohm; /**< the node's shunt the panel is to take into
                                 NODE SHUNT, 0 none */
    uint32_t    adopt_seq;  /**< counts the values to take: a change is one
                                 to write while SAFE */
    bool        have_status; /**< a STATUS came on this link */
    bool        bat_low;    /**< it says RCNODE_ST_BAT_LOW: under 3.5V */
    bool        bat_none;   /**< it says RCNODE_ST_BAT_NONE: no cell */
    bool        bat_err;    /**< it says RCNODE_ST_BAT_ERR: read failed */
    uint16_t    vbat_mv;    /**< its cell voltage, mV */
} pnode_view_t;

/** @brief A command of SETUP > WIRELESS for the controller. */
typedef enum {
    PNODE_CMD_NONE = RNODE_CMD_NONE,     /**< none */
    PNODE_CMD_SCAN = RNODE_CMD_SCAN,     /**< SCAN FOR NODE */
    PNODE_CMD_BIND = RNODE_CMD_BIND,     /**< bind the found node arg */
    PNODE_CMD_UNBIND = RNODE_CMD_UNBIND, /**< forget the bound node, end its
                                              link */
    PNODE_CMD_NAME = RNODE_CMD_NAME,     /**< NAME: text to the linked node */
    PNODE_CMD_I228 = RNODE_CMD_ROLE,     /**< INA228 ADDRESS: arg to the
                                              linked node */
    PNODE_CMD_RANGE,    /**< NODE RANGE: arg to the linked node */
    PNODE_CMD_FRONT,    /**< VOLTAGE FACTOR and CURRENT DIRECTION: num and
                             arg to the linked node */
} pnode_cmd_kind_t;

/** @brief One command (rnode_view.h).
 *
 *  kind is a pnode_cmd_kind_t; arg for
 *         PNODE_CMD_BIND the index in the found list, for PNODE_CMD_I228
 *         0 AUTO or 0x40 to 0x4F, for PNODE_CMD_RANGE RCNODE_RANGE_*, for
 *         PNODE_CMD_FRONT 1 reversed and num the factor, 0.001 steps; text
 *         for PNODE_CMD_NAME the name. */
typedef rnode_cmd_t pnode_cmd_t;

#ifdef __cplusplus
}
#endif
