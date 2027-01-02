/**
 * @file
 * @brief The pane frame of every rcnode entry of SETUP > WIRELESS (POWER
 *        NODE, BALANCE NODE, ANGLE NODE): the command queue, SCAN FOR
 *        NODE, BOUND NODE, SEARCH's view, the band's refusals, NODE NAME
 *        and NODE ROLE.  A role's
 *        entry (wireless_pnode.c, wireless_bal.c) keeps one wln_t, points
 *        it at the frame's part of its view (rnode_view.h) and adds its own
 *        rows; the rows' callbacks take no argument, so the entry's own
 *        small functions call the frame's.
 *
 * The rules the frame holds:
 *
 * - The queue holds WLN_CMD_Q (4) commands, oldest first; a full queue
 *   drops a new one.
 * - A scan asked while ARMED or while one runs is refused with its text on
 *   the band, else queued.
 * - A change of the view's refusal counters shows the refusal on the band,
 *   one at a time in this order: a bind behind a scan or a changed list,
 *   a scan while an arm waits, a scan while OFF or running, the role's own
 *   refusal, a write of the node's settings the node refused, a request of
 *   them the controller refused, a write a link's drop ended.
 * - NODE NAME changes only while SAFE with the node's own settings known;
 *   its value is the node's name, OLD FIRMWARE for a linked node without
 *   its own settings, else NOT LINKED.
 * - NODE ROLE names the role the node's INFO names, as the entry of that
 *   role (POWER NODE, BALANCE NODE, ANGLE NODE).  A tap opens the list of
 *   the roles its image runs (devimg_node_roles()) while SAFE with the
 *   node's own settings known; a node whose image runs one role, or one
 *   built before the image kind (OLD FIRMWARE), gets the reason on the
 *   band.  A pick of another role is refused while the other role's entry
 *   has another node bound; otherwise RNODE_CMD_SETROLE goes out and the
 *   node restarts in the role.
 * - Once the node's INFO names the role picked, on the same bound
 *   address, while SAFE with no arm waiting (wln_live()), the node moves:
 *   the other role's entry takes its address and its own name and is
 *   switched ON, and this entry unbinds it (wln_role_follow()).  A node
 *   that keeps its role (a pack on the power node's XT60) stays where it
 *   is.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gfx.h"
#include "rnode_view.h"
#include "ui_text.h"
#include "wl_search.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The commands a frame's queue holds at most. */
#define WLN_CMD_Q 4u

/** @brief What differs between the entries: the band's texts. */
typedef struct {
    ui_text_id_t scan_armed; /**< a scan refused while ARMED */
    ui_text_id_t scan_off;   /**< a scan refused while OFF or without
                                  Bluetooth */
    ui_text_id_t cfg_none;   /**< a linked node without its own settings */
} wln_kind_t;

/** @brief One entry's frame.  Its members are private. */
typedef struct {
    const wln_kind_t   *k;           /**< the entry's texts */
    const rnode_view_t *v;           /**< the frame's part of the entry's
                                          view as the panel last read it */
    rnode_cmd_t         q[WLN_CMD_Q]; /**< the rows' commands, oldest first */
    unsigned            q_n;         /**< the commands in q */
    uint8_t             pick_role;   /**< NODE ROLE's pick on its way, 0
                                          none */
    char                pick_addr[RNODE_ADDR_MAX]; /**< the node it went
                                          to */
    char                pick_name[RCNODE_UNAME_MAX + 1u]; /**< its own
                                          name, "" none */
} wln_t;

/**
 * @brief Queue a command; a full queue drops it.
 * @param f    The frame.
 * @param kind The command.
 * @param arg  Its argument.
 * @return Whether it was queued.
 */
bool wln_push(wln_t *f, uint8_t kind, uint8_t arg);

/**
 * @brief Queue a command with a 16-bit value; a full queue drops it.
 * @param f    The frame.
 * @param kind The command.
 * @param arg  Its argument.
 * @param num  Its 16-bit value.
 * @return Whether it was queued.
 */
bool wln_push_num(wln_t *f, uint8_t kind, uint8_t arg, uint16_t num);

/**
 * @brief The oldest command, out of the queue.
 * @param f   The frame.
 * @param out Receives it; NULL takes none.
 * @return false with the queue empty.
 */
bool wln_take(wln_t *f, rnode_cmd_t *out);

/**
 * @brief SCAN FOR NODE's value: what the last scan did.
 * @param f   The frame.
 * @param out The text.
 * @param n   Its size.
 */
void wln_scan_value(const wln_t *f, char *out, size_t n);

/**
 * @brief A scan for SEARCH: refused while ARMED or while a scan runs, each
 *        with its text on the band, else queued.
 * @param f The frame.
 */
void wln_scan_tap(wln_t *f);

/**
 * @brief BOUND NODE's value: the bound node's name, its address, or NONE.
 * @param f   The frame.
 * @param out The text.
 * @param n   Its size.
 */
void wln_bind_value(const wln_t *f, char *out, size_t n);

/**
 * @brief SEARCH's view of the node: the scan, the found nodes and the
 *        bound one; the entry adds the link state's word.
 * @param f   The frame.
 * @param out The view, zeroed.
 */
void wln_search_view(const wln_t *f, wls_view_t *out);

/**
 * @brief The band's refusal for a new view (the file's order).  Call after
 *        the frame's view holds the new one.
 * @param f         The frame, its view the new one.
 * @param was       The view before.
 * @param given     The new view came from the controller (not a clear).
 * @param role_no   The role's own refusal to show in its place, or NULL.
 * @param info_seen The node's INFO came on this link: a request refused
 *                  for want of settings reads the entry's cfg_none, else
 *                  NOT LINKED.
 */
void wln_alerts(const wln_t *f, const rnode_view_t *was, bool given,
                const char *role_no, bool info_seen);

/**
 * @brief Whether a node setting may change now: the band says why not.
 * @param f         The frame.
 * @param info_seen The node's INFO came on this link.
 * @return true while SAFE with the node's settings known.
 */
bool wln_cfg_may(const wln_t *f, bool info_seen);

/**
 * @brief A value of the node's settings before they are known: NOT
 *        LINKED, or OLD FIRMWARE for a linked node without them.
 * @param info_seen The node's INFO came on this link.
 * @param out       The text.
 * @param n         Its size.
 */
void wln_cfg_unknown(bool info_seen, char *out, size_t n);

/**
 * @brief NODE NAME's value: the node's name, or wln_cfg_unknown()'s.
 * @param f         The frame.
 * @param info_seen The node's INFO came on this link.
 * @param out       The text.
 * @param n         Its size.
 */
void wln_name_value(const wln_t *f, bool info_seen, char *out, size_t n);

/**
 * @brief The keyboard's OK: the name to the node, while it may change and
 *        the queue has room.
 * @param f         The frame.
 * @param info_seen The node's INFO came on this link.
 * @param name      The name typed.
 */
void wln_name_typed(wln_t *f, bool info_seen, const char *name);

/**
 * @brief NODE NAME tapped: the keyboard on the node's own name, empty
 *        while it has none.
 * @param f         The frame.
 * @param info_seen The node's INFO came on this link.
 * @param typed     The entry's function the keyboard's OK calls.
 */
void wln_name_tap(const wln_t *f, bool info_seen,
                  void (*typed)(const char *name));

/**
 * @brief The node settings rows' lock line while ARMED.
 * @return Why, or NULL while SAFE.
 */
const char *wln_locked(void);

/**
 * @brief NODE ROLE's value: the role INFO names, or wln_cfg_unknown()'s
 *        before the node's own settings are known.
 * @param f   The frame.
 * @param out The text.
 * @param n   Its size.
 */
void wln_role_value(const wln_t *f, char *out, size_t n);

/**
 * @brief NODE ROLE's choices: the roles the image runs, POWER, BALANCE,
 *        ANGLE in that order, while SAFE with the settings known and two
 *        roles or more.
 * @param f The frame.
 * @return Their count; 0 sends a tap to wln_role_tap().
 */
int wln_role_choices(const wln_t *f);

/**
 * @brief NODE ROLE's choice @p i.
 * @param f The frame.
 * @param i The choice, 0 first.
 * @return Its text; "" past the list.
 */
const char *wln_role_choice(const wln_t *f, int i);

/**
 * @brief NODE ROLE's choice in force: the role INFO names.
 * @param f The frame.
 * @return Its index; -1 for none.
 */
int wln_role_chosen(const wln_t *f);

/**
 * @brief NODE ROLE's choice @p i picked: nothing for the role in force; the
 *        band's refusal while the role's entry has another node bound, or
 *        while ARMED; else RNODE_CMD_SETROLE queued and the band's notice.
 * @param f The frame.
 * @param i The choice.
 */
void wln_role_pick(wln_t *f, int i);

/**
 * @brief NODE ROLE tapped without choices: the band says why (ARMED, NOT
 *        LINKED, OLD FIRMWARE, one role).
 * @param f The frame.
 */
void wln_role_tap(const wln_t *f);

/**
 * @brief The bench as the panel's frame task sees it: ARMED, or a switch to
 *        ARMED waiting.  NODE ROLE's move (wln_role_follow()) waits while
 *        it holds, as it does while the band's status reads ARMED.
 * @param live ARMED or an arm waiting.
 */
void wln_live(bool live);

/**
 * @brief The move of a node NODE ROLE restarted in another role: once its
 *        INFO names that role on the bound address while SAFE, the role's
 *        entry takes the address, the node's own name and ON, with a save
 *        asked, this entry's UNBIND is queued and the band names the
 *        entry.  Another address bound drops the pick.  It waits while the
 *        band's status reads ARMED and while wln_live() holds.  Call after
 *        the entry took each new view, so the address checked is the one
 *        just bound.
 * @param f The frame, its view the new one.
 */
void wln_role_follow(wln_t *f);

/**
 * @brief NODE ROLE's row of an entry: the row @p row_ over the frame
 *        @p frame_, with the small functions its hooks call.
 */
#define WLN_ROLE_ROW(row_, frame_)                                          \
    static void row_##_value(char *out, size_t n)                           \
    {                                                                       \
        wln_role_value(&(frame_), out, n);                                  \
    }                                                                       \
    static int row_##_choices(void)                                         \
    {                                                                       \
        return wln_role_choices(&(frame_));                                 \
    }                                                                       \
    static const char *row_##_choice(int i)                                 \
    {                                                                       \
        return wln_role_choice(&(frame_), i);                               \
    }                                                                       \
    static int row_##_chosen(void)                                          \
    {                                                                       \
        return wln_role_chosen(&(frame_));                                  \
    }                                                                       \
    static void row_##_pick(int i)                                          \
    {                                                                       \
        wln_role_pick(&(frame_), i);                                        \
    }                                                                       \
    static void row_##_tap(void)                                            \
    {                                                                       \
        wln_role_tap(&(frame_));                                            \
    }                                                                       \
    const ui_setlist_custom_t row_ = {                                      \
        .label = TX_NODE_ROW_ROLE,                                          \
        .help = TX_NODE_ROW_ROLE_HELP,                                      \
        .value_text = row_##_value,                                         \
        .tap = row_##_tap,                                                  \
        .choices = row_##_choices,                                          \
        .choice = row_##_choice,                                            \
        .chosen = row_##_chosen,                                            \
        .pick = row_##_pick,                                                \
        .locked = wln_locked,                                               \
    }

#ifdef __cplusplus
}
#endif
