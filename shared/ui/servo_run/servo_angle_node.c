/**
 * @file
 * @brief ANGLE SOURCE NODE on the SERVO function screens: the angle nodes'
 *        entries of the ANGLE SOURCE list and the node's state on the
 *        READY rows ANGLE (servo_angle_pick.h).
 *
 * While ANGLE NODE is ON in SETUP > WIRELESS the ANGLE SOURCE list holds,
 * under the IMU's entries:
 *
 *   - the bound node, its name or its address, when the last node scan did
 *     not list it;
 *   - each angle node of the last scan, `rcbench-ang-3A10 -52dBm`, its name
 *     cut to AN_NAME_CELLS; refused while a scan runs, its tap naming why;
 *     AN_DEVICES_MAX node entries at most, the bound one first among them
 *     wherever the scan lists it;
 *   - `NO NODE FOUND`, refused, after a scan that listed none;
 *   - `SEARCH FOR NODE`, refused with the state while Bluetooth LE starts,
 *     without sync with the C6, on a failed C6 and while a scan runs
 *     (`SCANNING: 10s`).
 *
 * A pick of a node binds it when it is not the bound one (the same command
 * SETUP's SEARCH sends) and sets SET_ANGLE_SOURCE to NODE, saved; SEARCH
 * FOR NODE scans and the list stays open.  With ANGLE NODE OFF the list
 * holds no node entry: SETUP > WIRELESS > ANGLE NODE switches it on.
 *
 * The node's state on the READY rows (angle_node_state()), first that
 * applies, with ANGLE SOURCE NODE only:
 *
 *   | State | RUDDER AUTO | TEST, LIMIT RUN | RUDDER |
 *   | --- | --- | --- | --- |
 *   | not linked | red | amber | amber |
 *   | the hinge of NODE AXIS too steep (RCNODE_ANF_STEEP_X or _Y) | red | red | amber |
 *   | not calibrated (RCNODE_ANF_UNCAL) | red | amber | amber |
 *   | warming up (RCNODE_ANF_WARMING) | amber | amber | amber |
 *   | its cell low (RCNODE_ST_BAT_LOW) | amber | amber | amber |
 *
 * Red refuses ARM + START; amber refuses nothing.  A warming node is no
 * error: its angle drifts up to about 0.5° in the first 3min, so the run
 * goes, the row says why its angle may move, and ZERO waits.  RUDDER has no ARM +
 * START: it drives without an angle, so its row is amber at most.  Each
 * text is longer than a row's 20 cells: the row shows its tag (ready_tag(),
 * `HINGE TOO STEEP`), the alert band the whole text.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>

#include "rcnode.h"
#include "servo_angle_pick.h"
#include "settings.h"
#include "ui_text.h"
#include "wireless_ang.h"

/* Last: the layout macros of the headers it includes have short names
 * (W, H, PAD), which no header included after it may meet. */
#include "servo_screen_int.h"

/** @name The node entries' values, apart from the IMU's
 *  @{ */
#define AN_SEARCH 5   /**< SEARCH FOR NODE */
#define AN_NONE   6   /**< NO NODE FOUND, refused */
#define AN_BOUND  7   /**< the bound node, not in the last scan */
#define AN_NODE0  32  /**< node 0 of the last scan; node i is + i */
/** @} */

/** @brief The node entries at most, the bound one among them: with
 *         AS5600, SEARCH FOR IMU and SEARCH FOR NODE the IMU keeps 4 of
 *         CHOICE_MAX. */
#define AN_DEVICES_MAX 3
/** @brief A node's name, cut to this many cells: with ` -100dBm` it takes
 *         28 of a two-column entry's 29 cells of 10px. */
#define AN_NAME_CELLS 20

/** @brief The node entries as last built. */
typedef struct {
    int      n;                                /**< how many */
    char     label[AN_DEVICES_MAX + 2][48];    /**< each one's text */
    int      value[AN_DEVICES_MAX + 2];        /**< its AN_* value */
    bool     refused[AN_DEVICES_MAX + 2];      /**< it takes no pick */
    /** @brief The address of each node entry as built: a pick binds the
     *         node of that address in the view of its release. */
    char     addr[RNODE_FOUND_MAX][RNODE_ADDR_MAX];
} an_entries_t;

/** @brief The one instance. */
static an_entries_t s_an;

/**
 * @brief An entry kept for angle_node_add().
 * @param label   Its text.
 * @param value   Its AN_* value.
 * @param refused Whether it takes no pick.
 */
static void keep(const char *label, int value, bool refused)
{
    if (s_an.n >= AN_DEVICES_MAX + 2) {
        return;
    }
    snprintf(s_an.label[s_an.n], sizeof(s_an.label[0]), "%s", label);
    s_an.value[s_an.n] = value;
    s_an.refused[s_an.n] = refused;
    ++s_an.n;
}

/**
 * @brief Whether node @p d of the scan is the bound one.
 * @param v The node's view.
 * @param d The node.
 * @return true for the same address and type.
 */
static bool is_bound(const ang_view_t *v, const rnode_dev_t *d)
{
    return v->bound_addr[0] != '\0' && strcmp(v->bound_addr, d->addr) == 0;
}

/**
 * @brief SEARCH FOR NODE's entry: offered, or refused with what it waits
 *        on.
 * @param v The node's view.
 */
static void keep_search(const ang_view_t *v)
{
    char word[48];
    switch (v->link) {
    case ANG_LINK_STARTING:
    case ANG_LINK_NO_BT:
    case ANG_LINK_C6_FAILED:
        keep(wireless_pane_ang_word(v, word, sizeof(word), NULL), AN_SEARCH,
             true);
        break;
    case ANG_LINK_SCANNING:
        keep(TR(IMU_SCANNING), AN_SEARCH, true);
        break;
    default:
        keep(TR(SV_ANG_NODE_SEARCH), AN_SEARCH, false);
        break;
    }
}

/**
 * @brief Node @p i of the scan kept as an entry, its address kept for the
 *        pick.
 * @param v        The node's view.
 * @param i        The node's index in the scan.
 * @param scanning A scan runs: a node not bound is refused.
 */
static void keep_node(const ang_view_t *v, int i, bool scanning)
{
    const rnode_dev_t *d = &v->found[i];
    const char *nm = d->name[0] != '\0' ? d->name : d->addr;
    const int cut = (int)gfx_text_prefix(nm, AN_NAME_CELLS);
    char line[48];
    if (d->rssi != 127) {
        snprintf(line, sizeof(line), "%.*s %ddBm", cut, nm, (int)d->rssi);
    } else {
        snprintf(line, sizeof(line), "%.*s", cut, nm);
    }
    /* A bind while a scan runs binds nothing: the line stays, a tap names
     * why. */
    keep(line, AN_NODE0 + i, scanning && !is_bound(v, d));
    snprintf(s_an.addr[i], sizeof(s_an.addr[i]), "%s", d->addr);
}

/** @brief The node entries built from the node's view; none while ANGLE
 *         NODE is OFF. */
static void build(void)
{
    s_an.n = 0;
    if (!settings_get_bool(SET_ANODE_EN)) {
        return;
    }
    const ang_view_t *v = wireless_ang_view();
    const int found = (v->found_n > RNODE_FOUND_MAX) ? (int)RNODE_FOUND_MAX
                                                      : (int)v->found_n;
    bool listed = false;
    for (int i = 0; i < found; ++i) {
        listed = listed || is_bound(v, &v->found[i]);
    }
    if (v->bound_addr[0] != '\0' && !listed) {
        char line[48];
        snprintf(line, sizeof(line), "%.*s",
                 (int)gfx_text_prefix(v->bound_name[0] != '\0'
                                          ? v->bound_name : v->bound_addr,
                                      AN_NAME_CELLS),
                 v->bound_name[0] != '\0' ? v->bound_name : v->bound_addr);
        keep(line, AN_BOUND, false);
    }
    const bool scanning = v->link == (uint8_t)ANG_LINK_SCANNING;
    /* The bound node first when the scan lists it, wherever it stands in
     * the scan: the cut to AN_DEVICES_MAX never drops it. */
    for (int pass = 0; pass < 2; ++pass) {
        for (int i = 0; i < found && s_an.n < AN_DEVICES_MAX; ++i) {
            if (is_bound(v, &v->found[i]) == (pass == 0)) {
                keep_node(v, i, scanning);
            }
        }
    }
    if (found == 0 && v->scan_done && !scanning) {
        keep(TR(SV_ANG_NODE_NONE), AN_NONE, true);
    }
    keep_search(v);
}

int angle_node_reserve(void)
{
    build();
    return s_an.n;
}

void angle_node_add(void)
{
    build();
    for (int k = 0; k < s_an.n; ++k) {
        const int before = s.ch.count;
        choice_add(s_an.label[k], s_an.value[k]);
        if (s_an.refused[k] && s.ch.count > before) {
            s.ch.refused = (uint16_t)(s.ch.refused
                                      | (1u << (s.ch.count - 1)));
        }
    }
}

bool angle_node_owns(int value)
{
    return value == AN_SEARCH || value == AN_NONE || value == AN_BOUND
           || (value >= AN_NODE0 && value < AN_NODE0 + (int)RNODE_FOUND_MAX);
}

/** @brief SET_ANGLE_SOURCE NODE, saved. */
static void source_node(void)
{
    if (settings_get_int(SET_ANGLE_SOURCE) != (int)SERVO_ANGLE_NODE) {
        settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_NODE);
        settings_request_save();
    }
}

bool angle_node_choose(int value)
{
    if (value == AN_SEARCH) {
        (void)wireless_ang_scan();
        return true;
    }
    if (value == AN_BOUND) {
        source_node();
        return false;
    }
    if (value < AN_NODE0 || value >= AN_NODE0 + (int)RNODE_FOUND_MAX) {
        return false;
    }
    /* The node of the address the entry was built from, in the view of the
     * release: the list may have changed under the finger. */
    const ang_view_t *v = wireless_ang_view();
    const char *addr = s_an.addr[value - AN_NODE0];
    for (int i = 0; i < (int)v->found_n && i < (int)RNODE_FOUND_MAX; ++i) {
        if (strcmp(v->found[i].addr, addr) != 0) {
            continue;
        }
        if (!is_bound(v, &v->found[i]) && !wireless_ang_bind((uint8_t)i)) {
            ui_router_set_alert(TR(NODE_BIND_SCANNING));
            return true;
        }
        source_node();
        return false;
    }
    ui_router_set_alert(TR(NODE_BIND_GONE));
    return true;
}

void angle_node_refused(int value, const char *label)
{
    if (value >= AN_NODE0) {
        ui_router_set_alert(TR(NODE_BIND_SCANNING));
    } else {
        ui_router_set_alert(label);
    }
}

bool angle_node_current(int value)
{
    if (enc_src() != SERVO_ANGLE_NODE) {
        return false;
    }
    if (value == AN_BOUND) {
        return true;
    }
    const ang_view_t *v = wireless_ang_view();
    return value >= AN_NODE0 && value - AN_NODE0 < (int)v->found_n
           && value - AN_NODE0 < (int)RNODE_FOUND_MAX
           && is_bound(v, &v->found[value - AN_NODE0]);
}

rdy_state_t angle_node_state(bool hard, const char **why)
{
    if (why != NULL) {
        *why = NULL;
    }
    if (enc_src() != SERVO_ANGLE_NODE) {
        return RDY_OK;
    }
    const ang_view_t *v = wireless_ang_view();
    const uint8_t l = v->link;
    const bool linked = settings_get_bool(SET_ANODE_EN)
                        && (l == (uint8_t)ANG_LINK_WAITING
                            || l == (uint8_t)ANG_LINK_QUIET
                            || l == (uint8_t)ANG_LINK_UP);
    const char *w = NULL;
    rdy_state_t st = RDY_OK;
    const uint16_t steep = (svs_told()->nod_axis == 1u) ? RCNODE_ANF_STEEP_Y
                                              : RCNODE_ANF_STEEP_X;
    if (!linked) {
        w = TR(RA_NODE_UNLINKED);
        st = hard ? RDY_BAD : RDY_WARN;
    } else if (v->fresh && (v->flags & steep) != 0u) {
        /* Under 0.50g the angle's noise and offset grow past 2x: no run
         * starts on it. */
        w = TR(RA_NODE_STEEP);
        st = RDY_BAD;
    } else if (v->fresh && (v->flags & RCNODE_ANF_UNCAL) != 0u) {
        /* An offset of up to 100mg: RUDDER AUTO writes no end point on
         * it (owner decision Q5). */
        w = TR(RA_NODE_UNCAL);
        st = hard ? RDY_BAD : RDY_WARN;
    } else if (v->fresh && (v->flags & RCNODE_ANF_WARMING) != 0u) {
        w = TR(RA_NODE_WARM);
        st = RDY_WARN;
    } else if (v->bat_known && (v->bat_flags & RCNODE_ST_BAT_LOW) != 0u) {
        w = TR(RA_NODE_BAT);
        st = RDY_WARN;
    }
    if (why != NULL) {
        *why = w;
    }
    return st;
}

const char *angle_node_hold_why(bool hard)
{
    const char *why = NULL;
    return angle_node_state(hard, &why) == RDY_BAD ? why : NULL;
}

bool angle_fixable(const char *why)
{
    return why != TR(RA_NODE_STEEP) && why != TR(RA_NODE_UNCAL);
}

void angle_node_row(rdy_row_t *r, bool hard)
{
    const char *why = NULL;
    const rdy_state_t st = angle_node_state(hard, &why);
    if (r == NULL || st == RDY_OK) {
        return;
    }
    r->st = (uint8_t)st;
    ready_set_why(r, why);
}
