/**
 * @file
 * @brief The pane frame of every rcnode entry of SETUP > WIRELESS
 *        (wireless_node.h), and rnode_view_same() of rnode_view.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "wireless_node.h"
#include "wireless_node_test.h"

#include <stdio.h>
#include <string.h>

#include "devimg.h"
#include "node_cfg_link.h"
#include "settings.h"
#include "settings_screen.h"
#include "ui_screen.h"
#include "ui_text.h"

_Static_assert(RNODE_FOUND_MAX <= WLS_FOUND_MAX, "SEARCH lists every node");

bool wln_push(wln_t *f, uint8_t kind, uint8_t arg)
{
    return wln_push_num(f, kind, arg, 0u);
}

bool wln_push_num(wln_t *f, uint8_t kind, uint8_t arg, uint16_t num)
{
    if (f == NULL || f->q_n >= WLN_CMD_Q) {
        return false;
    }
    memset(&f->q[f->q_n], 0, sizeof(f->q[0]));
    f->q[f->q_n].kind = kind;
    f->q[f->q_n].arg = arg;
    f->q[f->q_n].num = num;
    ++f->q_n;
    return true;
}

bool wln_take(wln_t *f, rnode_cmd_t *out)
{
    if (f == NULL || f->q_n == 0u || out == NULL) {
        return false;
    }
    *out = f->q[0];
    --f->q_n;
    memmove(&f->q[0], &f->q[1], f->q_n * sizeof(f->q[0]));
    return true;
}

/**
 * @brief Whether the view says a scan runs.
 * @param f The frame.
 * @return true for RNODE_LINK_SCANNING, which every role's list shares.
 */
static bool scanning(const wln_t *f)
{
    return f->v->link == (uint8_t)RNODE_LINK_SCANNING;
}

void wln_scan_value(const wln_t *f, char *out, size_t n)
{
    const rnode_view_t *v = f->v;
    if (scanning(f)) {
        snprintf(out, n, "%s", TR(DIAL_SCAN_RUNS));
    } else if (!v->scan_done) {
        snprintf(out, n, "%s", TR(DIAL_SCAN_GO));
    } else if (v->scan_cut) {
        snprintf(out, n, "%s", TR(DIAL_SCAN_CUT));
    } else if (v->found_n == 0u) {
        snprintf(out, n, "%s", TR(DIAL_SCAN_NONE));
    } else {
        snprintf(out, n, TR(DIAL_SCAN_FOUND), (unsigned)v->found_n);
    }
}

void wln_scan_tap(wln_t *f)
{
    if (ui_router_status()->armed) {
        ui_router_set_alert(ui_tr(f->k->scan_armed));
        return;
    }
    if (scanning(f)) {
        ui_router_set_alert(TR(NODE_SCAN_RUNNING));
        return;
    }
    (void)wln_push(f, RNODE_CMD_SCAN, 0u);
}

void wln_bind_value(const wln_t *f, char *out, size_t n)
{
    const rnode_view_t *v = f->v;
    if (v->bound_name[0] != '\0') {
        snprintf(out, n, "%s", v->bound_name);
    } else if (v->bound_addr[0] != '\0') {
        snprintf(out, n, "%s", v->bound_addr);
    } else {
        snprintf(out, n, "%s", TR(DIAL_BIND_NONE));
    }
}

void wln_search_view(const wln_t *f, wls_view_t *out)
{
    const rnode_view_t *v = f->v;
    out->scanning = scanning(f);
    out->scan_left_s = v->scan_left_s;
    out->scan_done = v->scan_done;
    out->scan_cut = v->scan_cut;
    const unsigned n = v->found_n < RNODE_FOUND_MAX ? v->found_n
                                                    : RNODE_FOUND_MAX;
    out->found_n = (uint8_t)n;
    for (unsigned i = 0u; i < n; ++i) {
        wl_search_put(out, i, v->found[i].addr, v->found[i].name,
                      v->found[i].rssi);
    }
    snprintf(out->bound_addr, sizeof(out->bound_addr), "%s", v->bound_addr);
    snprintf(out->bound_name, sizeof(out->bound_name), "%s", v->bound_name);
}

void wln_alerts(const wln_t *f, const rnode_view_t *was, bool given,
                const char *role_no, bool info_seen)
{
    const rnode_view_t *v = f->v;
    /* A command the controller refused after the frame passed it on: a
     * bind behind a scan or a changed list, a scan while an arm waits or
     * one runs. */
    const bool bind_no = given && v->bind_refused != was->bind_refused;
    const bool armed_no = given && v->scan_armed != was->scan_armed;
    const bool scan_no = given && v->scan_unready != was->scan_unready;
    const bool cfg_no = given && v->cfg_refused != was->cfg_refused;
    const bool req_no = given && v->cfg_req_no != was->cfg_req_no;
    const bool dropped = given && v->cfg_dropped != was->cfg_dropped;
    const bool scan = scanning(f);
    if (bind_no) {
        ui_router_set_alert(scan ? TR(NODE_BIND_SCANNING)
                                 : TR(NODE_BIND_GONE));
    } else if (armed_no) {
        ui_router_set_alert(ui_tr(f->k->scan_armed));
    } else if (scan_no) {
        ui_router_set_alert(scan ? TR(NODE_SCAN_RUNNING)
                                 : ui_tr(f->k->scan_off));
    } else if (role_no != NULL) {
        ui_router_set_alert(role_no);
    } else if (cfg_no) {
        ui_router_set_alert(TR(PNODE_CFG_REFUSED));
    } else if (req_no) {
        ui_router_set_alert(
            v->cfg_req_why == NCL_REQ_ARMED ? TR(PNODE_CFG_ARMED)
            : v->cfg_req_why == NCL_REQ_BAD ? TR(PNODE_CFG_REFUSED)
            : info_seen ? ui_tr(f->k->cfg_none) : TR(PNODE_CFG_UNLINKED));
    } else if (dropped) {
        ui_router_set_alert(TR(PNODE_CFG_DROPPED));
    }
}

bool wln_cfg_may(const wln_t *f, bool info_seen)
{
    if (ui_router_status()->armed) {
        ui_router_set_alert(TR(PNODE_CFG_ARMED));
        return false;
    }
    if (!f->v->have_cfg) {
        ui_router_set_alert(info_seen ? ui_tr(f->k->cfg_none)
                                      : TR(PNODE_CFG_UNLINKED));
        return false;
    }
    return true;
}

void wln_cfg_unknown(bool info_seen, char *out, size_t n)
{
    snprintf(out, n, "%s", info_seen ? TR(PNODE_CFG_OLD)
                                     : TR(PNODE_BAT_UNKNOWN));
}

void wln_name_value(const wln_t *f, bool info_seen, char *out, size_t n)
{
    if (!f->v->have_cfg) {
        wln_cfg_unknown(info_seen, out, n);
    } else {
        snprintf(out, n, "%s", f->v->node_name);
    }
}

void wln_name_typed(wln_t *f, bool info_seen, const char *name)
{
    if (!wln_cfg_may(f, info_seen) || !wln_push(f, RNODE_CMD_NAME, 0u)) {
        return;
    }
    snprintf(f->q[f->q_n - 1u].text, sizeof(f->q[0].text), "%s", name);
}

void wln_name_tap(const wln_t *f, bool info_seen,
                  void (*typed)(const char *name))
{
    if (!wln_cfg_may(f, info_seen)) {
        return;
    }
    const bool own = rcnode_name_role(f->v->node_name) == 0u;
    settings_screen_type_name(TR(PNODE_ROW_NAME), own ? f->v->node_name : "",
                              typed);
}

const char *wln_locked(void)
{
    return ui_router_status()->armed ? TR(MO_SET_SAFE_ONLY) : NULL;
}

/* -------------------------------------------------------------- NODE ROLE */

/** @brief ARMED or an arm waiting, from the frame task (wln_live()). */
static bool s_live;

void wln_live(bool live)
{
    s_live = live;
}

/** @brief A role's entry: its name and the settings that bind a node. */
typedef struct {
    uint8_t           role; /**< RCNODE_ROLE_* */
    ui_text_id_t      name; /**< the entry's name */
    setting_id_t      en;   /**< its ON */
    setting_text_id_t addr; /**< its bound address */
    setting_text_id_t bound; /**< its bound name */
} wln_entry_t;

/** @brief The entries NODE ROLE moves a node between, in the list's order. */
static const wln_entry_t k_entries[] = {
    { RCNODE_ROLE_POWER, TX_PNODE_ENTRY, SET_PNODE_EN, SET_TEXT_PNODE_ADDR,
      SET_TEXT_PNODE_NAME },
    { RCNODE_ROLE_BALANCE, TX_BNODE_ENTRY, SET_BNODE_EN, SET_TEXT_BNODE_ADDR,
      SET_TEXT_BNODE_NAME },
    { RCNODE_ROLE_ANGLE, TX_ANODE_ENTRY, SET_ANODE_EN, SET_TEXT_ANODE_ADDR,
      SET_TEXT_ANODE_NAME },
};

/** @brief The entries' count. */
#define WLN_ENTRIES (sizeof(k_entries) / sizeof(k_entries[0]))

/**
 * @brief A role's entry.
 * @param role RCNODE_ROLE_*.
 * @return The entry; NULL for a role no entry has.
 */
static const wln_entry_t *entry_of(uint8_t role)
{
    for (size_t i = 0u; i < WLN_ENTRIES; ++i) {
        if (k_entries[i].role == role) {
            return &k_entries[i];
        }
    }
    return NULL;
}

/**
 * @brief The role of NODE ROLE's choice @p i.
 * @param f The frame.
 * @param i The choice.
 * @return RCNODE_ROLE_*; 0 past the list.
 */
static uint8_t role_at(const wln_t *f, int i)
{
    int k = 0;
    for (size_t e = 0u; e < WLN_ENTRIES; ++e) {
        if ((f->v->node_roles & DEVIMG_ROLE_BIT(k_entries[e].role)) == 0u) {
            continue;
        }
        if (k++ == i) {
            return k_entries[e].role;
        }
    }
    return 0u;
}

const char *wln_role_word(uint8_t role)
{
    const wln_entry_t *e = entry_of(role);
    return e != NULL ? ui_tr(e->name) : "?";
}

void wln_role_value(const wln_t *f, char *out, size_t n)
{
    if (!f->v->have_cfg) {
        wln_cfg_unknown(f->v->node_role != 0u, out, n);
    } else {
        snprintf(out, n, "%s", wln_role_word(f->v->node_role));
    }
}

int wln_role_choices(const wln_t *f)
{
    if (ui_router_status()->armed || !f->v->have_cfg) {
        return 0;
    }
    int k = 0;
    while (role_at(f, k) != 0u) {
        ++k;
    }
    return k > 1 ? k : 0;
}

const char *wln_role_choice(const wln_t *f, int i)
{
    const uint8_t role = role_at(f, i);
    return role != 0u ? wln_role_word(role) : "";
}

int wln_role_chosen(const wln_t *f)
{
    for (int i = 0; role_at(f, i) != 0u; ++i) {
        if (role_at(f, i) == f->v->node_role) {
            return i;
        }
    }
    return -1;
}

/** @brief The band's notices of NODE ROLE, each with an entry's name. */
typedef enum {
    ROLE_TAKEN = 0, /**< NODE_ROLE_TAKEN */
    ROLE_SENT,      /**< NODE_ROLE_SENT */
    ROLE_MOVED,     /**< NODE_ROLE_MOVED */
} role_note_t;

/**
 * @brief A NODE ROLE notice on the band.  Each format is named at its
 *        call, so tools/check_formats.py holds it to its argument.
 * @param note The notice.
 * @param role The entry's RCNODE_ROLE_*.
 */
static void alert_entry(role_note_t note, uint8_t role)
{
    char buf[128];
    const char *e = wln_role_word(role);
    if (note == ROLE_TAKEN) {
        snprintf(buf, sizeof(buf), TR(NODE_ROLE_TAKEN), e);
    } else if (note == ROLE_SENT) {
        snprintf(buf, sizeof(buf), TR(NODE_ROLE_SENT), e);
    } else {
        snprintf(buf, sizeof(buf), TR(NODE_ROLE_MOVED), e);
    }
    ui_router_set_alert(buf);
}

/**
 * @brief Whether a role's entry has another node bound than @p addr.
 * @param e    The entry.
 * @param addr The node's address.
 * @return true for another address; false for none or @p addr.
 */
static bool other_bound(const wln_entry_t *e, const char *addr)
{
    const char *had = settings_text(e->addr);
    return had != NULL && had[0] != '\0' && strcmp(had, addr) != 0;
}

void wln_role_pick(wln_t *f, int i)
{
    const uint8_t role = role_at(f, i);
    const wln_entry_t *e = entry_of(role);
    if (e == NULL || role == f->v->node_role || !wln_cfg_may(f, true)) {
        return;
    }
    if (other_bound(e, f->v->bound_addr)) {
        alert_entry(ROLE_TAKEN, role);
        return;
    }
    if (!wln_push(f, RNODE_CMD_SETROLE, role)) {
        return;
    }
    f->pick_role = role;
    snprintf(f->pick_addr, sizeof(f->pick_addr), "%s", f->v->bound_addr);
    const bool own = rcnode_name_role(f->v->node_name) == 0u;
    snprintf(f->pick_name, sizeof(f->pick_name), "%s",
             own ? f->v->node_name : "");
    alert_entry(ROLE_SENT, role);
}

void wln_role_tap(const wln_t *f)
{
    if (!wln_cfg_may(f, f->v->node_role != 0u)) {
        return;
    }
    ui_router_set_alert(f->v->node_roles == 0u ? TR(PNODE_CFG_OLD)
                                                : TR(NODE_ROLE_ONE));
}

void wln_role_follow(wln_t *f)
{
    if (f == NULL || f->pick_role == 0u) {
        return;
    }
    const rnode_view_t *v = f->v;
    if (strcmp(v->bound_addr, f->pick_addr) != 0) {
        f->pick_role = 0u;   /* unbound, or another node bound */
        return;
    }
    if (v->node_role != f->pick_role || s_live
        || ui_router_status()->armed) {
        return;
    }
    const wln_entry_t *e = entry_of(f->pick_role);
    f->pick_role = 0u;
    if (e == NULL || other_bound(e, f->pick_addr)) {
        if (e != NULL) {
            alert_entry(ROLE_TAKEN, e->role);
        }
        return;
    }
    if (!wln_push(f, RNODE_CMD_UNBIND, 0u)) {
        return;
    }
    settings_set_text(e->addr, f->pick_addr);
    settings_set_text(e->bound, f->pick_name);
    settings_set(e->en, 1.0f);
    settings_request_save();
    alert_entry(ROLE_MOVED, e->role);
}

/**
 * @brief Two found nodes alike, field by field.
 * @param a One. @param b The other.
 * @return true when the address, the name and the RSSI match.
 */
static bool dev_same(const rnode_dev_t *a, const rnode_dev_t *b)
{
    return strncmp(a->addr, b->addr, sizeof a->addr) == 0
        && strncmp(a->name, b->name, sizeof a->name) == 0
        && a->rssi == b->rssi;
}

bool rnode_view_same(const rnode_view_t *a, const rnode_view_t *b,
                     bool all_rows)
{
    if (a == NULL || b == NULL) {
        return false;
    }
    if (a->link != b->link || a->scan_done != b->scan_done
        || a->scan_cut != b->scan_cut || a->found_n != b->found_n
        || a->scan_left_s != b->scan_left_s || a->hidden != b->hidden
        || a->bind_refused != b->bind_refused
        || a->scan_armed != b->scan_armed
        || a->scan_unready != b->scan_unready
        || a->have_cfg != b->have_cfg || a->cfg_refused != b->cfg_refused
        || a->cfg_req_no != b->cfg_req_no || a->cfg_dropped != b->cfg_dropped
        || a->node_role != b->node_role || a->node_roles != b->node_roles
        || strncmp(a->node_name, b->node_name, sizeof a->node_name) != 0
        || strncmp(a->bound_addr, b->bound_addr, sizeof a->bound_addr) != 0
        || strncmp(a->bound_name, b->bound_name, sizeof a->bound_name) != 0) {
        return false;
    }
    const size_t rows = all_rows ? RNODE_FOUND_MAX
                        : (a->found_n < RNODE_FOUND_MAX ? a->found_n
                                                        : RNODE_FOUND_MAX);
    for (size_t i = 0u; i < rows; ++i) {
        if (!dev_same(&a->found[i], &b->found[i])) {
            return false;
        }
    }
    return true;
}
