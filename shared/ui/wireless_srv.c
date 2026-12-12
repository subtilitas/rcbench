/**
 * @file
 * @brief SETUP > WIRELESS' SERVO NODE entry.  See wireless_srv.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "wireless_srv.h"

#include <stdio.h>
#include <string.h>

#include "settings_screen.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "wireless_node.h"
#include "wl_search.h"

/** @brief The node as the panel last read it. */
static srv_view_t s_srv;
/** @brief The entry's texts on the band: every node entry's. */
static const wln_kind_t k_kind = {
    .scan_armed = TX_BNODE_SCAN_ARMED,
    .scan_off = TX_BNODE_SCAN_OFF,
    .cfg_none = TX_BNODE_CFG_NONE,
};
/** @brief The entry's frame: its queue and the frame's part of s_srv. */
static wln_t s_f = { .k = &k_kind, .v = &s_srv.rv };

bool wireless_pane_take_srv(srv_cmd_t *out)
{
    return wln_take(&s_f, out);
}

const srv_view_t *wireless_srv_view(void)
{
    return &s_srv;
}

/* ------------------------------------------------ SCAN, BIND and SEARCH */

/** @brief SCAN FOR NODE's value.  @param out The text. @param n Its size. */
static void scan_value(char *out, size_t n)
{
    wln_scan_value(&s_f, out, n);
}

/** @brief A scan for SEARCH. */
static void scan_tap(void)
{
    wln_scan_tap(&s_f);
}

/** @brief BOUND NODE's value.  @param out The text. @param n Its size. */
static void bind_value(char *out, size_t n)
{
    wln_bind_value(&s_f, out, n);
}

/**
 * @brief SEARCH's view of the node: the frame's, and the link state.
 * @param out The view, zeroed.
 */
static void search_view(wls_view_t *out)
{
    wln_search_view(&s_f, out);
    (void)wireless_pane_srv_word(&s_srv, out->word, sizeof(out->word),
                                 &out->word_ink);
}

/** @brief SEARCH's bind of found node @p i.  @param i Its row. */
static void search_bind(uint8_t i)
{
    (void)wln_push(&s_f, SRV_CMD_BIND, i);
}

/** @brief SEARCH's UNBIND of the bound node. */
static void search_unbind(void)
{
    (void)wln_push(&s_f, SRV_CMD_UNBIND, 0u);
}

/** @brief The node's entry as SEARCH asks it. */
static const wls_device_t k_search = {
    .entry = WL_ENTRY_SRV,
    .kind = TX_SNODE_ENTRY,
    .bind_scanning = TX_NODE_BIND_SCANNING,
    .bind_gone = TX_NODE_BIND_GONE,
    .view = search_view,
    .scan = scan_tap,
    .bind = search_bind,
    .unbind = search_unbind,
};

/** @brief SCAN FOR NODE tapped: SEARCH opens and a scan is asked. */
static void scan_open(void)
{
    wl_search_open(&k_search, true);
}

/** @brief BOUND NODE tapped: SEARCH opens on the last scan's list. */
static void bind_open(void)
{
    wl_search_open(&k_search, false);
}

const ui_setlist_custom_t wireless_srv_scan_row = {
    .label = TX_BNODE_ROW_SCAN,
    .help = TX_SNODE_ROW_SCAN_HELP,
    .value_text = scan_value,
    .tap = scan_open,
};

const ui_setlist_custom_t wireless_srv_bind_row = {
    .label = TX_BNODE_ROW_BIND,
    .help = TX_BNODE_ROW_BIND_HELP,
    .value_text = bind_value,
    .tap = bind_open,
};

/* ------------------------------------------------------- the live values */

/**
 * @brief The node's view of the panel: the words of its own band.
 * @param panel RCNODE_SRV_*.
 * @return The word.
 */
static const char *panel_word(uint8_t panel)
{
    switch (panel) {
    case RCNODE_SRV_LINKED:  return "LINKED";
    case RCNODE_SRV_LOST:    return "PANEL LOST";
    case RCNODE_SRV_STOPPED: return "STOP";
    default:                 return "STANDALONE";
    }
}

/**
 * @brief The switch to ARMED as the node shows it.
 * @param arm RCNODE_SRV_*.
 * @return The word.
 */
static const char *arm_word(uint8_t arm)
{
    switch (arm) {
    case RCNODE_SRV_ARM_WAIT:  return "ARM WAIT";
    case RCNODE_SRV_ARM_WRITE: return "ARM WRITE";
    case RCNODE_SRV_ARMED:     return "ARMED";
    default:                   return "SAFE";
    }
}

/**
 * @brief A voltage in mV as V with two decimals, no space before the unit.
 * @param mv  The voltage.
 * @param out The text. @param n Its size.
 */
static void volts(uint16_t mv, char *out, size_t n)
{
    snprintf(out, n, "%u.%02uV", (unsigned)(mv / 1000u),
             (unsigned)((mv % 1000u) / 10u));
}

/** @brief NODE LINK: the node's view of the panel and its heartbeat.
 *  @param out The text. @param n Its size. */
static void link_value(char *out, size_t n)
{
    if (!s_srv.fresh) {
        snprintf(out, n, "--");
        return;
    }
    if (s_srv.f.panel == RCNODE_SRV_LINKED
        && (s_srv.f.flags & RCNODE_SF_ACCEPTED) == 0u) {
        /* The node takes the panel's link only with an ARM held on it. */
        snprintf(out, n, "%s", TR(SNODE_LINK_FIRST));
        return;
    }
    snprintf(out, n, TR(SNODE_LINK_FMT), panel_word(s_srv.f.panel),
             (s_srv.f.flags & RCNODE_SF_BEAT) != 0u ? TR(SNODE_BEAT_ON)
                                                     : TR(SNODE_BEAT_OFF));
}

/** @brief IOMCU: the board behind the node and its protocol.
 *  @param out The text. @param n Its size. */
static void iomcu_value(char *out, size_t n)
{
    if (!s_srv.fresh) {
        snprintf(out, n, "--");
    } else if ((s_srv.f.flags & RCNODE_SF_IOMCU_LOST) != 0u) {
        snprintf(out, n, "%s", TR(SNODE_IOMCU_LOST));
    } else if ((s_srv.f.flags & RCNODE_SF_IOMCU) == 0u) {
        snprintf(out, n, "%s", TR(SNODE_IOMCU_NONE));
    } else {
        snprintf(out, n, TR(SNODE_IOMCU_FMT), (unsigned)s_srv.f.board,
                 s_srv.f.board == 4u ? "RSN9" : "CORE2350B",
                 (unsigned)s_srv.f.minor);
    }
}

/** @brief NODE STATE: SAFE, CONFIRM ON NODE (the node's ARM card), ARM WAIT, ARM WRITE or ARMED.
 *  @param out The text. @param n Its size. */
static void state_value(char *out, size_t n)
{
    if (s_srv.fresh && s_srv.f.arm == RCNODE_SRV_ARM_ASK) {
        snprintf(out, n, "%s", TR(SNODE_ASK_ROW));
        return;
    }
    snprintf(out, n, "%s", s_srv.fresh ? arm_word(s_srv.f.arm) : "--");
}

/** @brief RAIL: OFF, STARTING, ON with its voltage, or TRIPPED.
 *  @param out The text. @param n Its size. */
static void rail_value(char *out, size_t n)
{
    if (!s_srv.fresh) {
        snprintf(out, n, "--");
        return;
    }
    char v[12];
    volts(s_srv.f.rail_mv, v, sizeof(v));
    if (s_srv.f.tripped != 0u) {
        snprintf(out, n, TR(SNODE_RAIL_TRIPPED), (unsigned)s_srv.f.tripped);
    } else if ((s_srv.f.flags & RCNODE_SF_RAIL) != 0u) {
        snprintf(out, n, TR(SNODE_RAIL_ON), v);
    } else if ((s_srv.f.flags & RCNODE_SF_RAIL_BUSY) != 0u) {
        snprintf(out, n, "%s", TR(SNODE_RAIL_STARTING));
    } else {
        snprintf(out, n, "%s", TR(OFF));
    }
}

/** @brief INPUT: the voltage that feeds the rail, "--" unread.
 *  @param out The text. @param n Its size. */
static void vin_value(char *out, size_t n)
{
    if (!s_srv.fresh || s_srv.f.vin_mv == 0u) {
        snprintf(out, n, "--");
        return;
    }
    volts(s_srv.f.vin_mv, out, n);
}

/** @brief PORTS ON: the ports POWER reads on, S1 to S9, NONE.
 *  @param out The text. @param n Its size. */
static void ports_value(char *out, size_t n)
{
    if (!s_srv.fresh) {
        snprintf(out, n, "--");
        return;
    }
    size_t at = 0u;
    out[0] = '\0';
    for (unsigned k = 0u; k < 9u && at + 4u < n; ++k) {
        if ((s_srv.f.port_on & (1u << k)) != 0u) {
            const int w = snprintf(out + at, n - at, "%sS%u",
                                   at == 0u ? "" : " ", k + 1u);
            at += w > 0 ? (size_t)w : 0u;
        }
    }
    if (at == 0u) {
        snprintf(out, n, "%s", TR(SNODE_PORTS_NONE));
    }
}

/** @brief FAULTS: the IOmcu's STATUS FAULTS, NONE for 0.
 *  @param out The text. @param n Its size. */
static void faults_value(char *out, size_t n)
{
    if (!s_srv.fresh) {
        snprintf(out, n, "--");
    } else if (s_srv.f.faults == 0u) {
        snprintf(out, n, "%s", TR(SNODE_PORTS_NONE));
    } else {
        snprintf(out, n, "0x%04X", (unsigned)s_srv.f.faults);
    }
}

const ui_setlist_custom_t wireless_srv_link_row = {
    .label = TX_SNODE_ROW_LINK,
    .help = TX_SNODE_ROW_LINK_HELP,
    .value_text = link_value,
    .live = true,
};

const ui_setlist_custom_t wireless_srv_iomcu_row = {
    .label = TX_SNODE_ROW_IOMCU,
    .help = TX_SNODE_ROW_IOMCU_HELP,
    .value_text = iomcu_value,
    .live = true,
};

const ui_setlist_custom_t wireless_srv_state_row = {
    .label = TX_SNODE_ROW_STATE,
    .help = TX_SNODE_ROW_STATE_HELP,
    .value_text = state_value,
    .live = true,
};

const ui_setlist_custom_t wireless_srv_rail_row = {
    .label = TX_SNODE_ROW_RAIL,
    .help = TX_SNODE_ROW_RAIL_HELP,
    .value_text = rail_value,
    .live = true,
};

const ui_setlist_custom_t wireless_srv_vin_row = {
    .label = TX_SNODE_ROW_VIN,
    .help = TX_SNODE_ROW_VIN_HELP,
    .value_text = vin_value,
    .live = true,
};

const ui_setlist_custom_t wireless_srv_ports_row = {
    .label = TX_SNODE_ROW_PORTS,
    .help = TX_SNODE_ROW_PORTS_HELP,
    .value_text = ports_value,
    .live = true,
};

const ui_setlist_custom_t wireless_srv_faults_row = {
    .label = TX_SNODE_ROW_FAULTS,
    .help = TX_SNODE_ROW_FAULTS_HELP,
    .value_text = faults_value,
    .live = true,
};

/* ------------------------------------------------------ ARM and SAFE */

/** @brief ARM NODE takes no hold without a current frame or while the
 *         panel stands stopped.  @return Why, NULL while it takes one. */
static const char *arm_locked(void)
{
    if (!s_srv.fresh) {
        return TR(SNODE_LOCK_NO_STATE);
    }
    if (s_srv.stopped) {
        return TR(SNODE_LOCK_STOPPED);
    }
    return NULL;
}

/** @brief ARM NODE's button.  @param out The text. @param n Its size. */
static void arm_value(char *out, size_t n)
{
    snprintf(out, n, "%s", s_srv.fresh && s_srv.f.arm == RCNODE_SRV_ARM_ASK
                               ? TR(SNODE_ASK_ROW) : TR(SNODE_ARM_HOLD));
}

/** @brief ARM NODE's 2s hold reached: queued for the controller. */
static void arm_held(void)
{
    (void)wln_push(&s_f, SRV_CMD_ARM, 0u);
}

/** @brief SAFE NODE tapped: queued for the controller. */
static void safe_tap(void)
{
    (void)wln_push(&s_f, SRV_CMD_SAFE, 0u);
}

const ui_setlist_custom_t wireless_srv_arm_row = {
    .label = TX_SNODE_ROW_ARM,
    .help = TX_SNODE_ROW_ARM_HELP,
    .value_text = arm_value,
    .locked = arm_locked,
    .held = arm_held,
    .hold_hint = TX_HOLD_HINT_ARM,
};

const ui_setlist_custom_t wireless_srv_safe_row = {
    .label = TX_SNODE_ROW_SAFE,
    .help = TX_SNODE_ROW_SAFE_HELP,
    .tap = safe_tap,
    .stop = true,
};

/* ------------------------------------------------- the entry on the pane */

int wireless_srv_rows(wl_row_t *out, int max)
{
    static const ui_setlist_custom_t *const k_rows[] = {
        &wireless_srv_scan_row, &wireless_srv_bind_row,
        &wireless_srv_link_row, &wireless_srv_iomcu_row,
        &wireless_srv_state_row, &wireless_srv_rail_row,
        &wireless_srv_vin_row, &wireless_srv_ports_row,
        &wireless_srv_faults_row, &wireless_srv_arm_row,
        &wireless_srv_safe_row,
    };
    int n = 0;
    if (out != NULL && n < max) {
        out[n].id = SET_SNODE_EN;
        out[n].custom = NULL;
    }
    ++n;
    if (!settings_get_bool(SET_SNODE_EN)) {
        return n;
    }
    for (size_t i = 0; i < sizeof(k_rows) / sizeof(k_rows[0]); ++i, ++n) {
        if (out != NULL && n < max) {
            out[n].id = (setting_id_t)0;
            out[n].custom = k_rows[i];
        }
    }
    return n;
}

bool wireless_srv_owns(setting_id_t id)
{
    return id == SET_SNODE_EN;
}

/**
 * @brief The word of a node with a current frame: what is live first.
 * @param v   The view, fresh.
 * @param buf The text.  @param n Its size.
 * @return Its colour.
 */
static gfx_color_t live_word(const srv_view_t *v, char *buf, size_t n)
{
    if (v->f.arm == RCNODE_SRV_ARM_ASK) {
        snprintf(buf, n, "%s", TR(SNODE_ASK));
        return UI_WARN;
    }
    if (v->f.arm != RCNODE_SRV_SAFE) {
        snprintf(buf, n, "%s", arm_word(v->f.arm));
        return UI_DANGER;
    }
    if ((v->f.flags & (RCNODE_SF_RAIL | RCNODE_SF_RAIL_BUSY)) != 0u) {
        snprintf(buf, n, "%s", TR(SNODE_ST_RAIL_ON));
        return UI_WARN;
    }
    if ((v->f.port_on & 0x01FFu) != 0u) {
        snprintf(buf, n, "%s", TR(SNODE_ST_PORTS_ON));
        return UI_WARN;
    }
    snprintf(buf, n, "%s", panel_word(v->f.panel));
    return v->f.panel == RCNODE_SRV_LINKED ? UI_OK : UI_WARN;
}

const char *wireless_pane_srv_word(const srv_view_t *v, char *buf, size_t n,
                                   gfx_color_t *ink)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    gfx_color_t col = UI_TEXT_DIM;
    const uint8_t link = v != NULL ? v->link : (uint8_t)SRV_LINK_OFF;
    switch (link) {
    case SRV_LINK_STARTING:   snprintf(buf, n, "%s", TR(IMU_ST_STARTING)); break;
    case SRV_LINK_NO_BT:
        snprintf(buf, n, "%s", TR(IMU_ST_NO_BT));
        col = UI_WARN;
        break;
    case SRV_LINK_C6_FAILED:
        snprintf(buf, n, "%s", TR(IMU_ST_C6_FAILED));
        col = UI_WARN;
        break;
    case SRV_LINK_NONE:       snprintf(buf, n, "%s", TR(BNODE_ST_NONE)); break;
    case SRV_LINK_SCANNING:   snprintf(buf, n, "%s", TR(IMU_ST_SCANNING)); break;
    case SRV_LINK_CONNECTING:
        snprintf(buf, n, "%s", TR(IMU_ST_CONNECTING));
        break;
    case SRV_LINK_NOT_NODE:
        snprintf(buf, n, "%s", TR(BNODE_ST_NOT_NODE));
        col = UI_WARN;
        break;
    case SRV_LINK_WAITING:    snprintf(buf, n, "%s", TR(BNODE_ST_WAITING)); break;
    case SRV_LINK_WRONG:
        snprintf(buf, n, TR(BNODE_ST_WRONG), (unsigned)v->info_role,
                 (unsigned)v->info_proto);
        col = UI_WARN;
        break;
    case SRV_LINK_BOARD:
        snprintf(buf, n, TR(SNODE_ST_BOARD), (unsigned)v->info_board);
        col = UI_WARN;
        break;
    case SRV_LINK_QUIET:
        snprintf(buf, n, "%s", TR(SNODE_ST_QUIET));
        col = UI_WARN;
        break;
    case SRV_LINK_UP:
        col = live_word(v, buf, n);
        break;
    case SRV_LINK_OFF:
    default:                  snprintf(buf, n, "%s", TR(OFF)); break;
    }
    if (ink != NULL) {
        *ink = col;
    }
    return buf;
}

const char *wireless_srv_state(char *buf, size_t n, gfx_color_t *ink)
{
    if (buf == NULL || n == 0u || ink == NULL) {
        return "";
    }
    *ink = UI_TEXT_DIM;
    if (!settings_get_bool(SET_SNODE_EN)) {
        snprintf(buf, n, "%s", TR(OFF));
        return buf;
    }
    return wireless_pane_srv_word(&s_srv, buf, n, ink);
}

void wireless_srv_reset(void)
{
    static const setting_id_t k_ids[] = { SET_SNODE_EN };
    settings_reset_rows(k_ids, 1);
}

/**
 * @brief Whether two views show the same.
 * @param a One.  @param b The other.
 * @return true when every member SETUP draws is equal.
 */
static bool same(const srv_view_t *a, const srv_view_t *b)
{
    return rnode_view_same(&a->rv, &b->rv, false)
        && a->info_role == b->info_role && a->info_proto == b->info_proto
        && a->info_board == b->info_board && a->fresh == b->fresh
        && a->stopped == b->stopped && a->arm_refused == b->arm_refused
        && a->f.panel == b->f.panel && a->f.arm == b->f.arm
        && a->f.flags == b->f.flags && a->f.board == b->f.board
        && a->f.minor == b->f.minor && a->f.faults == b->f.faults
        && a->f.tripped == b->f.tripped && a->f.port_on == b->f.port_on
        && a->f.rail_mv / 10u == b->f.rail_mv / 10u
        && a->f.vin_mv / 10u == b->f.vin_mv / 10u;
}

void wireless_pane_set_srv(const srv_view_t *v)
{
    /* Static: the frame task's stack holds no copy of the view. */
    static srv_view_t next;
    if (v != NULL) {
        memcpy(&next, v, sizeof(next));
    } else {
        memset(&next, 0, sizeof(next));
    }
    if (same(&next, &s_srv)) {
        return;
    }
    const rnode_view_t was = s_srv.rv;
    const bool arm_no = v != NULL && next.arm_refused != s_srv.arm_refused;
    /* The node's ARM card: opened, or closed without its hold. */
    const bool was_ask = s_srv.fresh && s_srv.f.arm == RCNODE_SRV_ARM_ASK;
    const bool is_ask = next.fresh && next.f.arm == RCNODE_SRV_ARM_ASK;
    const bool ask_end = v != NULL && was_ask && next.fresh && next.f.arm == RCNODE_SRV_SAFE;
    s_srv = next;
    settings_screen_invalidate();
    wln_alerts(&s_f, &was, v != NULL, NULL, s_srv.info_proto != 0u);
    if (arm_no) {
        ui_router_set_alert(next.arm_why == SRV_ARM_STOPPED
                                ? TR(SNODE_ARM_STOPPED)
                                : TR(SNODE_ARM_NO_NODE));
    } else if (is_ask && !was_ask) {
        ui_router_set_alert(TR(SNODE_ASK_ALERT));
    } else if (ask_end) {
        ui_router_set_alert(TR(SNODE_ASK_ENDED));
    }
}
