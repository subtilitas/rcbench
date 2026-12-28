/**
 * @file
 * @brief The panel's rcnode central, one for every node role: the
 *        Bluetooth LE central of protocols/bleuart with the rcnode profile
 *        (rnode_profile), the scan filtered by role, the bind by address,
 *        INFO's read and check, the link's first states, the node's own
 *        settings (node_cfg_link.h) and the CONTROL write.  A role's
 *        controller (pnode_ctl.h, bal_ctl.h) is a handler on it: it holds
 *        the core through RNODE_CORE as its first member and names its
 *        role, its hub owner, its scan and its hooks in an rnode_role_t.
 *        Pure C: the panel's `blec` task hands in the host stack's events
 *        and performs the actions.
 *
 * The rules it holds (docs/Nodes.md, "The panel"):
 *
 * - A scan while the bench is ARMED is refused (RNODE_SCAN_ARMED), and a
 *   scan that runs is stopped at the switch to ARMED: a scan holds the
 *   host stack's one scan or connect for up to 12s, and a node or a Dial
 *   that drops then could not come back.
 * - A scan lists the devices of the handler's role.  RNODE_SCAN_NAMED
 *   lists, at the scan's end, the devices of the central's list whose
 *   first report named the role in its manufacturer data or else its
 *   name (rcnode_adv_match()); the rest of that list and its own hidden
 *   count are hidden.  RNODE_SCAN_MAKER lists a device the moment a report
 *   names the role in its manufacturer data, strongest RSSI first, and
 *   gives it the name of a later report while it has none; a name alone
 *   lists nothing, a scan response of an rcnode device counts nothing,
 *   any other address counts once as hidden.
 * - One node is bound by its address; a bound node is connected again
 *   after each drop without a scan, on the central's backoff.
 * - INFO is read once after each subscribe.  One that will not read or
 *   decode ends the link, which comes back after the backoff.  INFO is
 *   accepted when it names RCNODE_PROTO and the handler's role and the
 *   handler's info hook takes it.
 * - The node's own settings run beside the central (node_cfg_link.h); the
 *   handler decides when their writes may go.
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
#include "imu_radio.h"
#include "node_cfg_link.h"
#include "rcnode.h"
#include "rnode_view.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The rcnode profile: the rcnode service, STREAM the STREAM,
 *         CONTROL the CMD, INFO the PARAM read once after each subscribe,
 *         STATUS named only (a node sends STATUS on STREAM as well); the
 *         IMU's connection parameters. */
extern const bleu_profile_t rnode_profile;

/** @brief Sizes. @{ */
#define RNODE_ROLES_MAX 16u /**< devices RNODE_SCAN_NAMED keeps the role of */
#define RNODE_SEEN_MAX  32u /**< other addresses RNODE_SCAN_MAKER counts */
/** @} */

/** @brief How a scan lists the handler's role (see the file's rules). */
typedef enum {
    RNODE_SCAN_NAMED = 0, /**< at the end, from the central's list; the
                               role from manufacturer data or name */
    RNODE_SCAN_MAKER,     /**< live, strongest first; the role from
                               manufacturer data alone */
} rnode_scan_mode_t;

struct rnode_ctl;

/** @brief A role's handler: what the core asks of it.  Every hook gets
 *         the core, which is the first member of the role's controller. */
typedef struct {
    uint8_t           role;  /**< RCNODE_ROLE_* the scan and INFO look for */
    uint8_t           owner; /**< the role's owner on the panel's hub
                                  (bleuart_hub.h) */
    rnode_scan_mode_t scan;  /**< how a scan lists the role */
    /** @brief The link came up (a subscribe) or went down; called before
     *         the core's linked follows.  @param r The core.
     *         @param up Which. */
    void (*edge)(struct rnode_ctl *r, bool up);
    /** @brief An INFO read and decoded; the core holds its protocol, role,
     *         board and address already.  @param r The core.
     *         @param i INFO.  @param match It names RCNODE_PROTO and the
     *         role.  @param now_ms The clock, ms.
     *         @return Whether INFO is accepted (info_ok). */
    bool (*info)(struct rnode_ctl *r, const rcnode_info_t *i, bool match,
                 uint32_t now_ms);
    /** @brief A bind, or SETUP's address changed, before the link
     *         follows.  @param r The core.  @param same The address is the
     *         one bound before.  NULL: nothing. */
    void (*rebind)(struct rnode_ctl *r, bool same);
    /** @brief ON switched off, before the central stops.  @param r The
     *         core.  NULL: nothing. */
    void (*off)(struct rnode_ctl *r);
} rnode_role_t;

/** @brief The core's members, for rnode_ctl_t and RNODE_CORE.  Each is
 *         private but for the tests:
 *
 * - h: the handler; radio: the panel's Bluetooth; b: the central
 * - configured: a first rnode_config() came; en: the role's ON; held: an
 *   update holds the link off
 * - linked: b was connected at the last look
 * - info_read: INFO was read on this link; info_ok: it was accepted
 * - info_proto, info_role, info_board, info_addr: what INFO named, 0
 *   unread
 * - info_failed: INFO reads that failed, each a reconnect
 * - scan_open: a scan started, its end unread; scan_done: a scan ended
 *   since ON; scan_cut: the bench ARMED stopped that scan
 * - found, found_addr, found_n: the scan's nodes, their addresses, their
 *   count; hidden: other devices the scan heard
 * - role_addr, role_of, roles_n: RNODE_SCAN_NAMED's devices and the role
 *   each one's reports named
 * - seen, seen_n: the other addresses RNODE_SCAN_MAKER counted
 * - bind_seq: binds and unbinds, counted; refused: scans refused while
 *   ARMED; scan_unready: scans refused while OFF, held, without sync or
 *   with a scan running; bind_refused: binds refused (a scan ran or the
 *   index was past the list)
 * - unread: STREAM packets dropped before INFO was accepted, counted by
 *   the handler
 * - nc: the node's own settings on this link
 */
#define RNODE_CORE_MEMBERS                                                  \
    const rnode_role_t *h;                                                  \
    imu_radio_t radio;                                                      \
    bleu_t      b;                                                          \
    bool        configured;                                                 \
    bool        en;                                                         \
    bool        held;                                                       \
    bool        linked;                                                     \
    bool        info_read;                                                  \
    bool        info_ok;                                                    \
    uint8_t     info_proto;                                                 \
    uint8_t     info_role;                                                  \
    uint8_t     info_board;                                                 \
    uint8_t     info_addr[6];                                               \
    uint32_t    info_failed;                                                \
    bool        scan_open;                                                  \
    bool        scan_done;                                                  \
    bool        scan_cut;                                                   \
    rnode_dev_t found[RNODE_FOUND_MAX];                                     \
    bleu_addr_t found_addr[RNODE_FOUND_MAX];                                \
    uint8_t     found_n;                                                    \
    uint16_t    hidden;                                                     \
    bleu_addr_t role_addr[RNODE_ROLES_MAX];                                 \
    uint8_t     role_of[RNODE_ROLES_MAX];                                   \
    uint8_t     roles_n;                                                    \
    bleu_addr_t seen[RNODE_SEEN_MAX];                                       \
    uint8_t     seen_n;                                                     \
    uint32_t    bind_seq;                                                   \
    uint32_t    refused;                                                    \
    uint32_t    scan_unready;                                               \
    uint32_t    bind_refused;                                               \
    uint32_t    unread;                                                     \
    ncl_t       nc;

/** @brief The core (RNODE_CORE_MEMBERS). */
typedef struct rnode_ctl {
    RNODE_CORE_MEMBERS
} rnode_ctl_t;

/** @brief A role controller's first member: the core as core and the same
 *         members by name, so `c->linked` and `c->core.linked` are one
 *         value.  The hooks of rnode_role_t cast the core back to the
 *         controller. */
#define RNODE_CORE                                                          \
    union {                                                                 \
        rnode_ctl_t core;                                                   \
        struct {                                                            \
            RNODE_CORE_MEMBERS                                              \
        };                                                                  \
    }

/** @brief SETUP's values as the core takes them from the role's own: its
 *         ON and the bound node, before and after. */
typedef struct {
    bool        en;       /**< ON now */
    bool        was_en;   /**< ON before */
    char       *addr;     /**< the address now, RNODE_ADDR_MAX bytes; the
                               one before goes back in when seq is behind */
    char       *name;     /**< the name now, RNODE_NAME_MAX bytes */
    const char *was_addr; /**< the address before */
    const char *was_name; /**< the name before */
    uint32_t   *seq;      /**< the binds SETUP had kept when these values
                               were read; set to the core's */
} rnode_cfg_t;

/**
 * @brief Set up the core of a controller its role cleared: the central
 *        with rnode_profile under the handler's owner.
 * @param r The core; NULL does nothing.
 * @param h The handler, kept; NULL does nothing.
 */
void rnode_init(rnode_ctl_t *r, const rnode_role_t *h);

/**
 * @brief Whether the core runs the link: ON and no update holding it.
 * @param r The core; NULL is false.
 * @return Whether it runs.
 */
bool rnode_on(const rnode_ctl_t *r);

/**
 * @brief Take SETUP's values.  A seq behind the core's (values read before
 *        SETUP kept the last bind) puts the address and name before back:
 *        taking them would unbind the node just picked.  A new address
 *        binds it (the rebind hook follows); OFF stops a scan and ends the
 *        link (the off hook runs before); ON connects a bound node once
 *        Bluetooth is synced.
 * @param r      The core; NULL does nothing.
 * @param t      The values; NULL does nothing.
 * @param now_ms The clock, ms.
 */
void rnode_config(rnode_ctl_t *r, const rnode_cfg_t *t, uint32_t now_ms);

/**
 * @brief The panel's Bluetooth state.
 * @param r      The core; NULL does nothing.
 * @param radio  The state.
 * @param now_ms The clock, ms.
 */
void rnode_radio(rnode_ctl_t *r, imu_radio_t radio, uint32_t now_ms);

/**
 * @brief An update holds the link: ON ends it and keeps it ended, with
 *        SETUP's values kept; OFF gives it back.  A scan ends with it.
 * @param r      The core; NULL does nothing.
 * @param on     The hold; the hold it has does nothing.
 * @param now_ms The clock, ms.
 */
void rnode_hold(rnode_ctl_t *r, bool on, uint32_t now_ms);

/**
 * @brief The link's own view after the central moved: an edge goes to the
 *        handler, INFO is taken once its read ended.
 * @param r      The core; NULL does nothing.
 * @param now_ms The clock, ms.
 */
void rnode_follow(rnode_ctl_t *r, uint32_t now_ms);

/**
 * @brief SCAN FOR NODE: the list cleared and a scan of BLEU_SCAN_MS.
 * @param r      The core.
 * @param armed  The bench is ARMED, or a switch to ARMED waits.
 * @param now_ms The clock, ms.
 * @return RNODE_SCAN_ARMED while @p armed, whatever else holds, counted in
 *         refused; RNODE_SCAN_NOT_READY counted in scan_unready, and for a
 *         NULL core.
 */
rnode_scan_t rnode_scan(rnode_ctl_t *r, bool armed, uint32_t now_ms);

/**
 * @brief Bind node @p i of the last scan, at once: @p addr and @p name
 *        take it, the rebind hook runs, bind_seq counts it.
 * @param r      The core.
 * @param i      Its index; one past the list is refused.
 * @param addr   The role's address, RNODE_ADDR_MAX bytes.
 * @param name   The role's name, RNODE_NAME_MAX bytes.
 * @param now_ms The clock, ms.
 * @return Whether it bound.  A refusal while a scan runs or past the list
 *         counts in bind_refused; a NULL argument refuses uncounted.
 */
bool rnode_bind(rnode_ctl_t *r, uint8_t i, char *addr, char *name,
                uint32_t now_ms);

/**
 * @brief Forget the bound node, at once: the link ends, @p addr and
 *        @p name are cleared, bind_seq counts it.
 * @param r      The core.
 * @param addr   The role's address, RNODE_ADDR_MAX bytes.
 * @param name   The role's name, RNODE_NAME_MAX bytes.
 * @param now_ms The clock, ms.
 * @return false with nothing bound or an argument NULL: nothing changes.
 */
bool rnode_unbind(rnode_ctl_t *r, char *addr, char *name, uint32_t now_ms);

/**
 * @brief Whether a STREAM packet is a STATUS with RCNODE_ST_UNBIND: the
 *        node's PWR key held 10s asks the panel to forget it.
 * @param data The packet; NULL is no.
 * @param len  Its length.
 * @return true for such a STATUS.
 */
bool rnode_asks_unbind(const uint8_t *data, size_t len);

/**
 * @brief One event of the host stack: a report to the scan, the event to
 *        the central, a scan's end and the link followed.
 * @param r      The core.
 * @param e      The event.
 * @param now_ms The clock, ms.
 * @return true for a notification of STREAM while the core runs the link:
 *         the handler takes its bytes.  false for a NULL argument.
 */
bool rnode_event(rnode_ctl_t *r, const bleu_evt_t *e, uint32_t now_ms);

/**
 * @brief The central's part of a step: a running scan stopped while
 *        @p armed, then the central's next action.
 * @param r      The core.
 * @param now_ms The clock, ms.
 * @param armed  The bench is ARMED, or a switch to ARMED waits.
 * @param out    Receives the action.
 * @return true when @p out holds one; false lets the handler write.
 */
bool rnode_step(rnode_ctl_t *r, uint32_t now_ms, bool armed,
                bleu_act_t *out);

/**
 * @brief One CONTROL write handed to the central, when it can send.
 * @param r      The core.
 * @param w      The write.
 * @param now_ms The clock, ms.
 * @return true when it went to the central.
 */
bool rnode_send(rnode_ctl_t *r, const rcnode_ctl_t *w, uint32_t now_ms);

/**
 * @brief NODE ROLE: a ROLE write to the linked node (ncl_set_role()), of a
 *        role the image runs that INFO's board and CONFIG's image kind
 *        name (devimg_node_roles()); the node restarts in it.
 * @param r     The core; NULL refuses with NCL_REQ_UNKNOWN uncounted.
 * @param role  RCNODE_ROLE_*.
 * @param armed The bench is ARMED, or a switch to ARMED waits.
 * @return NCL_REQ_OK, or ncl_set_role()'s refusal, counted in req_no.
 */
ncl_req_t rnode_role(rnode_ctl_t *r, uint8_t role, bool armed);

/**
 * @brief The link's state as far as the core knows it.
 * @param r The core; NULL is RNODE_LINK_OFF.
 * @return The state; RNODE_LINK_INFO hands the rest to the role.
 */
rnode_link_t rnode_link(const rnode_ctl_t *r);

/**
 * @brief What an update needs of the link, but for the role's view of a
 *        link that stands and its version.
 * @param r      The core.
 * @param bound  The role's bound address text.
 * @param addr   Receives the bound node's address.
 * @param down   Receives whether no link stands or is under way.
 * @return false when no node is bound, or an argument is NULL.
 */
bool rnode_target(const rnode_ctl_t *r, const char *bound, bleu_addr_t *addr,
                  bool *down);

/**
 * @brief The frame's view: every member of rnode_view_t but link, which
 *        the role sets.
 * @param r      The core; NULL leaves @p out as it is.
 * @param addr   The role's bound address text.
 * @param name   The role's bound name text.
 * @param now_ms The clock, ms, for the scan's time left.
 * @param out    Receives the view; NULL does nothing.
 */
void rnode_view(const rnode_ctl_t *r, const char *addr, const char *name,
                uint32_t now_ms, rnode_view_t *out);

#ifdef __cplusplus
}
#endif
