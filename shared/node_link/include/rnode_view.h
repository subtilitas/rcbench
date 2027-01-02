/**
 * @file
 * @brief What every rcnode entry of SETUP > WIRELESS shows and asks, the
 *        same for the power node and the balance node: the scan's list,
 *        the bound node, the link's first states, the node's own name, the
 *        refusal counters and the commands SCAN, BIND, UNBIND and NAME.
 *        Types alone, so the pane's code needs neither the central nor a
 *        role's readings.  rnode_ctl.h fills the view; pnode_view.h and
 *        bal_ctl.h add their role's members to it.
 *
 * A role's view holds the frame's members through RNODE_VIEW: an anonymous
 * union of rnode_view_t (rv, which wireless_node.h and rnode_ctl.h take)
 * and the same members by name, so `v.found_n` and `v.rv.found_n` are one
 * value.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Sizes. @{ */
#define RNODE_ADDR_MAX  20u /**< "A0:B1:C2:7F:3A:10 P" + NUL: BLEU_ADDR_TEXT_MAX */
#define RNODE_NAME_MAX  24u /**< a name from a scan + NUL: BLEU_NAME_MAX */
#define RNODE_FOUND_MAX 8u  /**< nodes a scan lists: BLEU_FOUND_MAX */
/** @} */

/** @brief A node a scan found. */
typedef struct {
    char   addr[RNODE_ADDR_MAX];  /**< its address with its type */
    char   name[RNODE_NAME_MAX];  /**< its name, "" when none came */
    int8_t rssi;                  /**< dBm of its last report, 127 none */
} rnode_dev_t;

/** @brief The link's states every role shares, in the order and with the
 *         values of each role's own list (pnode_link_t, bal_link_t). */
typedef enum {
    RNODE_LINK_OFF = 0,    /**< the role's ON is off, or an update holds
                                the link */
    RNODE_LINK_STARTING,   /**< Bluetooth LE starts */
    RNODE_LINK_NO_BT,      /**< the host has no sync with the C6 */
    RNODE_LINK_C6_FAILED,  /**< the C6's link failed: until a restart */
    RNODE_LINK_NONE,       /**< no node bound */
    RNODE_LINK_SCANNING,   /**< a scan runs */
    RNODE_LINK_CONNECTING, /**< bound, no link */
    RNODE_LINK_NOT_NODE,   /**< the bound device has no rcnode service */
    RNODE_LINK_WAITING,    /**< linked, INFO not read yet */
    RNODE_LINK_INFO,       /**< linked, INFO read: the role names the rest */
} rnode_link_t;

/** @brief What a scan request got, with the values of pnode_scan_t and
 *         bal_scan_t. */
typedef enum {
    RNODE_SCAN_STARTED = 0, /**< the scan runs */
    RNODE_SCAN_ARMED,       /**< refused: the bench is ARMED */
    RNODE_SCAN_NOT_READY,   /**< refused: OFF, held, Bluetooth not synced
                                 or a scan runs */
} rnode_scan_t;

/** @brief The commands every entry sends, with the values of each role's
 *         own list (pnode_cmd_kind_t, bal_cmd_kind_t); a role numbers its
 *         own from RNODE_CMD_ROLE on. */
typedef enum {
    RNODE_CMD_NONE = 0, /**< none */
    RNODE_CMD_SCAN,     /**< SCAN FOR NODE */
    RNODE_CMD_BIND,     /**< bind the found node arg */
    RNODE_CMD_UNBIND,   /**< forget the bound node, end its link */
    RNODE_CMD_NAME,     /**< NODE NAME: text to the linked node */
    RNODE_CMD_SETROLE,  /**< NODE ROLE: RCNODE_ROLE_* arg to the linked
                             node, which restarts in it */
    RNODE_CMD_ROLE,     /**< the first of the role's own commands */
} rnode_cmd_kind_t;

/** @brief One command of SETUP > WIRELESS for a controller. */
typedef struct {
    uint8_t kind; /**< rnode_cmd_kind_t or the role's own */
    uint8_t arg;  /**< RNODE_CMD_BIND: the index in the found list; the
                       RNODE_CMD_SETROLE: RCNODE_ROLE_*; the role's
                       commands: their value */
    uint16_t num; /**< a role's own command: a 16-bit value, else 0 */
    char    text[RCNODE_UNAME_MAX + 1u]; /**< RNODE_CMD_NAME: the name */
} rnode_cmd_t;

/** @brief The members of the frame's view, for rnode_view_t and RNODE_VIEW.
 *
 * - link: the role's link state (pnode_link_t, bal_link_t)
 * - scan_done: a scan ended since ON: found is its
 * - scan_cut: that scan was stopped by a switch to ARMED
 * - found_n: the nodes it found
 * - scan_left_s: the running scan's time left, s, rounded up; 0 with none
 *   running
 * - found: the nodes, strongest first for a role that orders them
 * - hidden: other devices it heard
 * - bound_addr, bound_name: the bound node and its name, "" none
 * - bind_refused, scan_armed, scan_unready: binds refused, scans refused
 *   while ARMED or an arm waits, scans refused while OFF, held, without
 *   sync or with a scan running; each counted, a change is a refusal to
 *   show
 * - have_cfg: the node's own settings came on this link (node_cfg_link.h)
 * - node_name: its own name, or rcnode_name()'s without one
 * - cfg_refused, cfg_req_no: writes of the node's own settings the node
 *   refused, requests the controller refused; counted
 * - cfg_req_why: the last request refusal's ncl_req_t
 * - cfg_dropped: such writes a link's drop ended, counted
 * - node_role: the role the node's INFO named on this link, 0 unread or
 *   no link
 * - node_roles: the roles its image runs (devimg_node_roles() of INFO's
 *   board and CONFIG's image kind), DEVIMG_ROLE_BIT() each; 0 before
 *   CONFIG and from a node built before the kind
 */
#define RNODE_VIEW_MEMBERS                                                  \
    uint8_t     link;                                                       \
    bool        scan_done;                                                  \
    bool        scan_cut;                                                   \
    uint8_t     found_n;                                                    \
    uint8_t     scan_left_s;                                                \
    rnode_dev_t found[RNODE_FOUND_MAX];                                     \
    uint16_t    hidden;                                                     \
    char        bound_addr[RNODE_ADDR_MAX];                                 \
    char        bound_name[RNODE_NAME_MAX];                                 \
    uint16_t    bind_refused;                                               \
    uint16_t    scan_armed;                                                 \
    uint16_t    scan_unready;                                               \
    bool        have_cfg;                                                   \
    char        node_name[RCNODE_NAME_MAX];                                 \
    uint16_t    cfg_refused;                                                \
    uint16_t    cfg_req_no;                                                 \
    uint8_t     cfg_req_why;                                                \
    uint16_t    cfg_dropped;                                                \
    uint8_t     node_role;                                                  \
    uint8_t     node_roles;

/** @brief The frame's view (RNODE_VIEW_MEMBERS). */
typedef struct {
    RNODE_VIEW_MEMBERS
} rnode_view_t;

/** @brief A role view's first member: rv and the same members by name. */
#define RNODE_VIEW                                                          \
    union {                                                                 \
        rnode_view_t rv;                                                    \
        struct {                                                            \
            RNODE_VIEW_MEMBERS                                              \
        };                                                                  \
    }

/**
 * @brief Whether the frame's members of two views show the same, member by
 *        member: the struct has padding, so a byte compare could see a
 *        change where none is.
 * @param a        One; NULL is never the same.
 * @param b        The other; NULL is never the same.
 * @param all_rows Compare all RNODE_FOUND_MAX rows of the found list, else
 *                 its first found_n.
 * @return true when every member matches.
 */
bool rnode_view_same(const rnode_view_t *a, const rnode_view_t *b,
                     bool all_rows);

#ifdef __cplusplus
}
#endif
