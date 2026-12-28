/**
 * @file
 * @brief SETUP > WIRELESS' BALANCE NODE entry.  See wireless_bal.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "wireless_bal.h"
#include "wireless_bal_test.h"

#include <stdio.h>
#include <string.h>

#include "settings_screen.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "wireless_node.h"
#include "wl_search.h"

/** @brief The node as the panel last read it. */
static bal_view_t s_bal;
/** @brief The entry's texts on the band. */
static const wln_kind_t k_kind = {
    .scan_armed = TX_BNODE_SCAN_ARMED,
    .scan_off = TX_BNODE_SCAN_OFF,
    .cfg_none = TX_BNODE_CFG_NONE,
};
/** @brief The entry's frame: its queue and the frame's part of s_bal. */
static wln_t s_f = { .k = &k_kind, .v = &s_bal.rv };

/** @brief The entry's settings, the enable row first. */
static const setting_id_t k_bal[] = { SET_BNODE_EN, SET_BAL_TRIAL };

bool wireless_pane_take_bal(bal_cmd_t *out)
{
    return wln_take(&s_f, out);
}

/** @brief SCAN FOR NODE's value (wln_scan_value()).
 *  @param out The text. @param n Its size. */
static void scan_value(char *out, size_t n)
{
    wln_scan_value(&s_f, out, n);
}

/** @brief A scan for SEARCH (wln_scan_tap()). */
static void scan_tap(void)
{
    wln_scan_tap(&s_f);
}

/** @brief BOUND NODE's value (wln_bind_value()).
 *  @param out The text. @param n Its size. */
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
    (void)wireless_pane_bal_word(&s_bal, out->word, sizeof(out->word),
                                 &out->word_ink);
}

/** @brief SEARCH's bind of found node @p i, queued for the controller.
 *  @param i Its row. */
static void search_bind(uint8_t i)
{
    (void)wln_push(&s_f, BAL_CMD_BIND, i);
}

/** @brief SEARCH's UNBIND of the bound node, queued for the controller. */
static void search_unbind(void)
{
    (void)wln_push(&s_f, BAL_CMD_UNBIND, 0u);
}

/** @brief The node's entry as SEARCH asks it. */
static const wls_device_t k_search = {
    .entry = WL_ENTRY_BAL,
    .kind = TX_BNODE_ENTRY,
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

/** @brief SCAN FOR NODE: the last scan's result; a tap opens SEARCH and
 *         scans. */
const ui_setlist_custom_t wireless_bal_scan_row = {
    .label = TX_BNODE_ROW_SCAN,
    .help = TX_BNODE_ROW_SCAN_HELP,
    .value_text = scan_value,
    .tap = scan_open,
};

/** @brief BOUND NODE: the bound node; a tap opens SEARCH on the last
 *         scan's list. */
const ui_setlist_custom_t wireless_bal_bind_row = {
    .label = TX_BNODE_ROW_BIND,
    .help = TX_BNODE_ROW_BIND_HELP,
    .value_text = bind_value,
    .tap = bind_open,
};

/** @brief NODE BATTERY's value: the cell's voltage, LOW under 3.50V, NO
 *         READING, or "--" before a STATUS came on this link.
 *  @param out The text. @param n Its size. */
static void bat_value(char *out, size_t n)
{
    const unsigned v = s_bal.bat_mv / 1000u;
    const unsigned c = (s_bal.bat_mv % 1000u) / 10u;
    if (!s_bal.bat_known) {
        snprintf(out, n, "--");
    } else if ((s_bal.bat_flags & (RCNODE_ST_BAT_NONE | RCNODE_ST_BAT_ERR))
               != 0u) {
        snprintf(out, n, "%s", TR(BNODE_BAT_NONE));
    } else if ((s_bal.bat_flags & RCNODE_ST_BAT_LOW) != 0u) {
        snprintf(out, n, TR(BNODE_BAT_LOW), v, c);
    } else {
        snprintf(out, n, TR(BNODE_BAT_V), v, c);
    }
}

const ui_setlist_custom_t wireless_bal_bat_row = {
    .label = TX_BNODE_ROW_BAT,
    .help = TX_BNODE_ROW_BAT_HELP,
    .value_text = bat_value,
};

int wireless_bal_rows(wl_row_t *out, int max)
{
    int n = 0;
    const struct {
        setting_id_t id;
        const ui_setlist_custom_t *c;
    } rows[] = {
        { SET_BNODE_EN, NULL },
        { (setting_id_t)0, &wireless_bal_scan_row },
        { (setting_id_t)0, &wireless_bal_bind_row },
        { (setting_id_t)0, &wireless_bal_name_row },
        { (setting_id_t)0, &wireless_bal_role_row },
        { (setting_id_t)0, &wireless_bal_bat_row },
        { SET_BAL_TRIAL, NULL },
    };
    const int shown = settings_get_bool(SET_BNODE_EN)
                          ? (int)(sizeof(rows) / sizeof(rows[0])) : 1;
    for (int i = 0; i < shown; ++i, ++n) {
        if (out != NULL && n < max) {
            out[n].id = rows[i].id;
            out[n].custom = rows[i].c;
        }
    }
    return n;
}

bool wireless_bal_owns(setting_id_t id)
{
    return id == SET_BNODE_EN || id == SET_BAL_TRIAL;
}

const char *wireless_pane_bal_word(const bal_view_t *v, char *buf, size_t n,
                                   gfx_color_t *ink)
{
    gfx_color_t col = UI_TEXT_DIM;
    if (buf == NULL || n == 0u) {
        return "";
    }
    const uint8_t link = v != NULL ? v->link : (uint8_t)BAL_LINK_OFF;
    switch (link) {
    case BAL_LINK_STARTING:
        snprintf(buf, n, "%s", TR(IMU_ST_STARTING));
        break;
    case BAL_LINK_NO_BT:
        snprintf(buf, n, "%s", TR(IMU_ST_NO_BT));
        col = UI_WARN;
        break;
    case BAL_LINK_C6_FAILED:
        snprintf(buf, n, "%s", settings_screen_c6_failed());
        col = UI_WARN;
        break;
    case BAL_LINK_NONE:
        snprintf(buf, n, "%s", TR(BNODE_ST_NONE));
        break;
    case BAL_LINK_SCANNING:
        snprintf(buf, n, "%s", TR(IMU_ST_SCANNING));
        break;
    case BAL_LINK_CONNECTING:
        snprintf(buf, n, "%s", TR(IMU_ST_CONNECTING));
        break;
    case BAL_LINK_NOT_NODE:
        snprintf(buf, n, "%s", TR(BNODE_ST_NOT_NODE));
        col = UI_WARN;
        break;
    case BAL_LINK_WAITING:
        snprintf(buf, n, "%s", TR(BNODE_ST_WAITING));
        break;
    case BAL_LINK_WRONG:
        snprintf(buf, n, TR(BNODE_ST_WRONG), (unsigned)v->info_role,
                 (unsigned)v->info_proto);
        col = UI_WARN;
        break;
    case BAL_LINK_QUIET:
        snprintf(buf, n, "%s", TR(BNODE_ST_QUIET));
        col = UI_WARN;
        break;
    case BAL_LINK_UP:
        snprintf(buf, n, "%s", TR(BNODE_ST_UP));
        col = UI_OK;
        break;
    case BAL_LINK_OFF:
    default:
        snprintf(buf, n, "%s", TR(OFF));
        break;
    }
    if (ink != NULL) {
        *ink = col;
    }
    return buf;
}

const char *wireless_bal_state(char *buf, size_t n, gfx_color_t *ink)
{
    if (buf == NULL || n == 0u || ink == NULL) {
        return "";
    }
    *ink = UI_TEXT_DIM;
    if (!settings_get_bool(SET_BNODE_EN)) {
        snprintf(buf, n, "%s", TR(OFF));
        return buf;
    }
    return wireless_pane_bal_word(&s_bal, buf, n, ink);
}

void wireless_bal_reset(void)
{
    settings_reset_rows(k_bal, (int)(sizeof(k_bal) / sizeof(k_bal[0])));
}

/**
 * @brief Whether two views show the same.
 * @param a One.  @param b The other.
 * @return true when every member SETUP shows is equal.
 */
static bool same_view(const bal_view_t *a, const bal_view_t *b)
{
    return rnode_view_same(&a->rv, &b->rv, false)
        && a->info_role == b->info_role && a->info_proto == b->info_proto
        && a->bat_known == b->bat_known && a->bat_mv == b->bat_mv
        && a->bat_flags == b->bat_flags;
}

void wireless_pane_set_bal(const bal_view_t *v)
{
    bal_view_t next;
    if (v != NULL) {
        memcpy(&next, v, sizeof(next));
    } else {
        memset(&next, 0, sizeof(next));
    }
    if (same_view(&next, &s_bal)) {
        wln_role_follow(&s_f);
        return;
    }
    const rnode_view_t was = s_bal.rv;
    s_bal = next;
    settings_screen_invalidate();
    wln_alerts(&s_f, &was, v != NULL, NULL, s_bal.info_role != 0u);
    wln_role_follow(&s_f);
}

/* -------------------------------------------------------------- NODE NAME */

/** @brief NODE NAME's value (wln_name_value()).
 *  @param out The text. @param n Its size. */
static void name_value(char *out, size_t n)
{
    wln_name_value(&s_f, s_bal.info_proto != 0u, out, n);
}

/** @brief The keyboard's OK: the name to the node.  @param name It. */
static void name_typed(const char *name)
{
    wln_name_typed(&s_f, s_bal.info_proto != 0u, name);
}

/** @brief NODE NAME tapped: the keyboard on the node's own name, empty
 *         while it has none. */
static void name_tap(void)
{
    wln_name_tap(&s_f, s_bal.info_proto != 0u, name_typed);
}

/** @brief The row's lock line while ARMED.  @return Why, or NULL. */
static const char *name_locked(void)
{
    return wln_locked();
}

const ui_setlist_custom_t wireless_bal_name_row = {
    .label = TX_PNODE_ROW_NAME,
    .help = TX_PNODE_ROW_NAME_HELP,
    .value_text = name_value,
    .tap = name_tap,
    .locked = name_locked,
};

/* -------------------------------------------------------------- NODE ROLE */

/** @brief NODE ROLE's row (WLN_ROLE_ROW(), wireless_node.h). */
WLN_ROLE_ROW(wireless_bal_role_row, s_f);
