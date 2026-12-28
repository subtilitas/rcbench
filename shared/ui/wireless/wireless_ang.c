/**
 * @file
 * @brief SETUP > WIRELESS' ANGLE NODE entry.  See wireless_ang.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "wireless_ang.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "settings_screen.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "wireless_node.h"
#include "wl_search.h"

/** @brief The node as the panel last read it. */
static ang_view_t s_ang;
/** @brief The entry's texts on the band: every node entry's. */
static const wln_kind_t k_kind = {
    .scan_armed = TX_BNODE_SCAN_ARMED,
    .scan_off = TX_BNODE_SCAN_OFF,
    .cfg_none = TX_BNODE_CFG_NONE,
};
/** @brief The entry's frame: its queue and the frame's part of s_ang. */
static wln_t s_f = { .k = &k_kind, .v = &s_ang.rv };

bool wireless_pane_take_ang(ang_cmd_t *out)
{
    return wln_take(&s_f, out);
}

const ang_view_t *wireless_ang_view(void)
{
    return &s_ang;
}

bool wireless_ang_warming(void)
{
    return s_ang.fresh && (s_ang.flags & RCNODE_ANF_WARMING) != 0u;
}

bool wireless_ang_zero(void)
{
    return s_ang.fresh && !wireless_ang_warming()
           && wln_push(&s_f, ANG_CMD_ZERO, 0u);
}

bool wireless_ang_scan(void)
{
    return s_ang.link != (uint8_t)ANG_LINK_SCANNING
           && wln_push(&s_f, ANG_CMD_SCAN, 0u);
}

bool wireless_ang_bind(uint8_t i)
{
    return i < s_ang.found_n && i < RNODE_FOUND_MAX
           && s_ang.link != (uint8_t)ANG_LINK_SCANNING
           && wln_push(&s_f, ANG_CMD_BIND, i);
}

/* ------------------------------------------------ SCAN, BIND and SEARCH */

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
    (void)wireless_pane_ang_word(&s_ang, out->word, sizeof(out->word),
                                 &out->word_ink);
}

/** @brief SEARCH's bind of found node @p i, queued for the controller.
 *  @param i Its row. */
static void search_bind(uint8_t i)
{
    (void)wln_push(&s_f, ANG_CMD_BIND, i);
}

/** @brief SEARCH's UNBIND of the bound node, queued for the controller. */
static void search_unbind(void)
{
    (void)wln_push(&s_f, ANG_CMD_UNBIND, 0u);
}

/** @brief The node's entry as SEARCH asks it. */
static const wls_device_t k_search = {
    .entry = WL_ENTRY_ANG,
    .kind = TX_ANODE_ENTRY,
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

const ui_setlist_custom_t wireless_ang_scan_row = {
    .label = TX_BNODE_ROW_SCAN,
    .help = TX_ANODE_ROW_SCAN_HELP,
    .value_text = scan_value,
    .tap = scan_open,
};

const ui_setlist_custom_t wireless_ang_bind_row = {
    .label = TX_BNODE_ROW_BIND,
    .help = TX_BNODE_ROW_BIND_HELP,
    .value_text = bind_value,
    .tap = bind_open,
};

/* -------------------------------------------------------------- NODE NAME */

/** @brief The node's INFO came on this link.  @return Whether it did. */
static bool info_seen(void)
{
    return s_ang.info_proto != 0u;
}

/** @brief NODE NAME's value (wln_name_value()).
 *  @param out The text. @param n Its size. */
static void name_value(char *out, size_t n)
{
    wln_name_value(&s_f, info_seen(), out, n);
}

/** @brief The keyboard's OK: the name to the node.  @param name It. */
static void name_typed(const char *name)
{
    wln_name_typed(&s_f, info_seen(), name);
}

/** @brief NODE NAME tapped: the keyboard on the node's own name. */
static void name_tap(void)
{
    wln_name_tap(&s_f, info_seen(), name_typed);
}

/** @brief The row's lock line while ARMED.  @return Why, or NULL. */
static const char *name_locked(void)
{
    return wln_locked();
}

const ui_setlist_custom_t wireless_ang_name_row = {
    .label = TX_PNODE_ROW_NAME,
    .help = TX_PNODE_ROW_NAME_HELP,
    .value_text = name_value,
    .tap = name_tap,
    .locked = name_locked,
};

/* ------------------------------------------------------- the live values */

/**
 * @brief An angle row's value: the angle from the zero and its q, the q
 *        alone with STEEP when the node refuses the axis, "--" without a
 *        current frame.
 * @param cdeg  The angle, 0.01°.
 * @param q     Its gravity, 0.0001g.
 * @param steep The node's RCNODE_ANF_STEEP_ flag of the axis is set.
 * @param out   The text.
 * @param n     Its size.
 */
static void angle_value(int16_t cdeg, uint16_t q, bool steep, char *out,
                        size_t n)
{
    if (!s_ang.fresh) {
        snprintf(out, n, "--");
        return;
    }
    const unsigned qc = ((unsigned)q + 50u) / 100u;   /* 0.01g */
    if (steep) {
        snprintf(out, n, TR(ANODE_STEEP), qc / 100u, qc % 100u);
        return;
    }
    const unsigned a = (unsigned)abs((int)cdeg);
    snprintf(out, n, "%c%u.%02u° q %u.%02ug", cdeg < 0 ? '-' : '+',
             a / 100u, a % 100u, qc / 100u, qc % 100u);
}

/** @brief ANGLE X's value. @param out The text. @param n Its size. */
static void x_value(char *out, size_t n)
{
    angle_value(s_ang.ang_x, s_ang.qx,
                (s_ang.flags & RCNODE_ANF_STEEP_X) != 0u, out, n);
}

/** @brief ANGLE Y's value. @param out The text. @param n Its size. */
static void y_value(char *out, size_t n)
{
    angle_value(s_ang.ang_y, s_ang.qy,
                (s_ang.flags & RCNODE_ANF_STEEP_Y) != 0u, out, n);
}

const ui_setlist_custom_t wireless_ang_x_row = {
    .label = TX_IMU_ROW_ANG_X,
    .help = TX_ANODE_ROW_ANGLE_HELP,
    .value_text = x_value,
    .live = true,
};

const ui_setlist_custom_t wireless_ang_y_row = {
    .label = TX_IMU_ROW_ANG_Y,
    .help = TX_ANODE_ROW_ANGLE_HELP,
    .value_text = y_value,
    .live = true,
};

/** @brief NODE BATTERY's value: the cell, LOW, NO READING, or "--" before a
 *         STATUS came on this link.
 *  @param out The text. @param n Its size. */
static void bat_value(char *out, size_t n)
{
    const unsigned v = s_ang.bat_mv / 1000u;
    const unsigned c = (s_ang.bat_mv % 1000u) / 10u;
    if (!s_ang.bat_known) {
        snprintf(out, n, "--");
    } else if ((s_ang.bat_flags & (RCNODE_ST_BAT_NONE | RCNODE_ST_BAT_ERR))
               != 0u) {
        snprintf(out, n, "%s", TR(BNODE_BAT_NONE));
    } else if ((s_ang.bat_flags & RCNODE_ST_BAT_LOW) != 0u) {
        snprintf(out, n, TR(BNODE_BAT_LOW), v, c);
    } else {
        snprintf(out, n, TR(BNODE_BAT_V), v, c);
    }
}

const ui_setlist_custom_t wireless_ang_bat_row = {
    .label = TX_BNODE_ROW_BAT,
    .help = TX_ANODE_ROW_BAT_HELP,
    .value_text = bat_value,
};

/** @brief CALIBRATION's value from the current frame's RCNODE_ANF_UNCAL.
 *  @param out The text. @param n Its size. */
static void cal_value(char *out, size_t n)
{
    if (!s_ang.fresh) {
        snprintf(out, n, "--");
    } else if ((s_ang.flags & RCNODE_ANF_UNCAL) != 0u) {
        snprintf(out, n, "%s", TR(ANODE_CAL_NO));
    } else {
        snprintf(out, n, "%s", TR(ANODE_CAL_YES));
    }
}

const ui_setlist_custom_t wireless_ang_cal_row = {
    .label = TX_ANODE_ROW_CAL,
    .help = TX_ANODE_ROW_CAL_HELP,
    .value_text = cal_value,
};

/**
 * @brief WARM-UP's value: WAIT and the rate while the node warms up
 *        (RCNODE_ANF_WARMING), DONE once it has, "--" without a current
 *        frame.
 * @param out The text. @param n Its size.
 */
static void warm_value(char *out, size_t n)
{
    if (!s_ang.fresh) {
        snprintf(out, n, "--");
    } else if (!wireless_ang_warming()) {
        snprintf(out, n, "%s", TR(ANODE_WARM_DONE));
    } else if (s_ang.warm == 0) {
        snprintf(out, n, "%s", TR(ANODE_WARM_WAIT));
    } else {
        const int a = s_ang.warm < 0 ? -(int)s_ang.warm : (int)s_ang.warm;
        char v[12];
        snprintf(v, sizeof(v), "%s%d.%d", s_ang.warm < 0 ? "-" : "+", a / 10,
                 a % 10);
        snprintf(out, n, TR(ANODE_WARM_RATE), v);
    }
}

const ui_setlist_custom_t wireless_ang_warm_row = {
    .label = TX_ANODE_ROW_WARM,
    .help = TX_ANODE_ROW_WARM_HELP,
    .value_text = warm_value,
    .live = true,
};

/* ------------------------------------------------------ ZERO, CLEAR ZERO */

/** @brief ZERO takes no tap without a current angle, nor while the node
 *         warms up.
 *  @return Why, NULL while it takes one. */
static const char *zero_locked(void)
{
    if (!s_ang.fresh) {
        return TR(ANODE_LOCK_NO_ANGLE);
    }
    return wireless_ang_warming() ? TR(ANODE_LOCK_WARMING) : NULL;
}

/** @brief ZERO's value: PANEL ONLY while the linked node refused ZERO,
 *         else none.
 *  @param out The text. @param n Its size. */
static void zero_value(char *out, size_t n)
{
    snprintf(out, n, "%s", s_ang.zero_none ? TR(ANODE_ZERO_PANEL) : "");
}

/** @brief ZERO tapped: queued for the controller. */
static void zero_tap(void)
{
    (void)wln_push(&s_f, ANG_CMD_ZERO, 0u);
}

const ui_setlist_custom_t wireless_ang_zero_row = {
    .label = TX_IMU_ROW_ZERO,
    .help = TX_ANODE_ROW_ZERO_HELP,
    .value_text = zero_value,
    .tap = zero_tap,
    .locked = zero_locked,
};

/** @brief CLEAR ZERO takes no tap while no zero is set.
 *  @return Why, NULL while it takes one. */
static const char *unzero_locked(void)
{
    return s_ang.zeroed ? NULL : TR(IMU_LOCK_NO_ZERO);
}

/** @brief CLEAR ZERO tapped: queued for the controller. */
static void unzero_tap(void)
{
    (void)wln_push(&s_f, ANG_CMD_UNZERO, 0u);
}

const ui_setlist_custom_t wireless_ang_unzero_row = {
    .label = TX_IMU_ROW_UNZERO,
    .help = TX_ANODE_ROW_UNZERO_HELP,
    .tap = unzero_tap,
    .locked = unzero_locked,
};

/* ------------------------------------------------- the entry on the pane */

/** @brief ANGLE SOURCE NODE's settings, under the node's live rows. */
static const setting_id_t k_src[] = { SET_NOD_AXIS, SET_NOD_SIGN,
                                      SET_NOD_FILTER, SET_NOD_SETTLE,
                                      SET_NOD_PREC };

int wireless_ang_rows(wl_row_t *out, int max)
{
    static const ui_setlist_custom_t *const k_rows[] = {
        &wireless_ang_scan_row, &wireless_ang_bind_row,
        &wireless_ang_name_row, &wireless_ang_role_row, &wireless_ang_x_row, &wireless_ang_y_row,
        &wireless_ang_bat_row, &wireless_ang_cal_row, &wireless_ang_warm_row,
        &wireless_ang_zero_row,
        &wireless_ang_unzero_row,
    };
    int n = 0;
    if (out != NULL && n < max) {
        out[n].id = SET_ANODE_EN;
        out[n].custom = NULL;
    }
    ++n;
    if (!settings_get_bool(SET_ANODE_EN)) {
        return n;
    }
    for (size_t i = 0; i < sizeof(k_rows) / sizeof(k_rows[0]); ++i, ++n) {
        if (out != NULL && n < max) {
            out[n].id = (setting_id_t)0;
            out[n].custom = k_rows[i];
        }
    }
    for (size_t i = 0; i < sizeof(k_src) / sizeof(k_src[0]); ++i, ++n) {
        if (k_src[i] == SET_NOD_FILTER) {
            if (out != NULL && n < max) {
                out[n].id = (setting_id_t)0;
                out[n].custom = &settings_head_advanced;
            }
            ++n;
        }
        if (out != NULL && n < max) {
            out[n].id = k_src[i];
            out[n].custom = NULL;
        }
    }
    return n;
}

bool wireless_ang_owns(setting_id_t id)
{
    for (size_t i = 0; i < sizeof(k_src) / sizeof(k_src[0]); ++i) {
        if (k_src[i] == id) {
            return true;
        }
    }
    return id == SET_ANODE_EN;
}

const char *wireless_pane_ang_word(const ang_view_t *v, char *buf, size_t n,
                                   gfx_color_t *ink)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    gfx_color_t col = UI_TEXT_DIM;
    const uint8_t link = v != NULL ? v->link : (uint8_t)ANG_LINK_OFF;
    switch (link) {
    case ANG_LINK_STARTING:   snprintf(buf, n, "%s", TR(IMU_ST_STARTING)); break;
    case ANG_LINK_NO_BT:
        snprintf(buf, n, "%s", TR(IMU_ST_NO_BT));
        col = UI_WARN;
        break;
    case ANG_LINK_C6_FAILED:
        snprintf(buf, n, "%s", settings_screen_c6_failed());
        col = UI_WARN;
        break;
    case ANG_LINK_NONE:       snprintf(buf, n, "%s", TR(BNODE_ST_NONE)); break;
    case ANG_LINK_SCANNING:   snprintf(buf, n, "%s", TR(IMU_ST_SCANNING)); break;
    case ANG_LINK_CONNECTING:
        snprintf(buf, n, "%s", TR(IMU_ST_CONNECTING));
        break;
    case ANG_LINK_NOT_NODE:
        snprintf(buf, n, "%s", TR(BNODE_ST_NOT_NODE));
        col = UI_WARN;
        break;
    case ANG_LINK_WAITING:    snprintf(buf, n, "%s", TR(BNODE_ST_WAITING)); break;
    case ANG_LINK_WRONG:
        snprintf(buf, n, TR(BNODE_ST_WRONG), (unsigned)v->info_role,
                 (unsigned)v->info_proto);
        col = UI_WARN;
        break;
    case ANG_LINK_BOARD:
        snprintf(buf, n, TR(ANODE_ST_BOARD), (unsigned)v->info_board);
        col = UI_WARN;
        break;
    case ANG_LINK_QUIET:
        snprintf(buf, n, "%s", TR(ANODE_ST_QUIET));
        col = UI_WARN;
        break;
    case ANG_LINK_UP:
        snprintf(buf, n, "%s", TR(ANODE_ST_UP));
        col = UI_OK;
        break;
    case ANG_LINK_OFF:
    default:                  snprintf(buf, n, "%s", TR(OFF)); break;
    }
    if (ink != NULL) {
        *ink = col;
    }
    return buf;
}

const char *wireless_ang_state(char *buf, size_t n, gfx_color_t *ink)
{
    if (buf == NULL || n == 0u || ink == NULL) {
        return "";
    }
    *ink = UI_TEXT_DIM;
    if (!settings_get_bool(SET_ANODE_EN)) {
        snprintf(buf, n, "%s", TR(OFF));
        return buf;
    }
    return wireless_pane_ang_word(&s_ang, buf, n, ink);
}

void wireless_ang_reset(void)
{
    static const setting_id_t k_ids[] = { SET_ANODE_EN, SET_NOD_AXIS,
                                          SET_NOD_SIGN, SET_NOD_FILTER,
                                          SET_NOD_SETTLE, SET_NOD_PREC };
    settings_reset_rows(k_ids, (int)(sizeof(k_ids) / sizeof(k_ids[0])));
}

/**
 * @brief Whether two views show the same but for the live values.
 * @param a One.  @param b The other.
 * @return true when every member SETUP draws outside the live boxes is
 *         equal.
 */
static bool same_frame(const ang_view_t *a, const ang_view_t *b)
{
    return rnode_view_same(&a->rv, &b->rv, false)
        && a->info_role == b->info_role && a->info_proto == b->info_proto
        && a->info_board == b->info_board && a->bat_known == b->bat_known
        && a->bat_mv == b->bat_mv && a->bat_flags == b->bat_flags
        && a->fresh == b->fresh && a->zeroed == b->zeroed
        && a->zero_none == b->zero_none && a->zero_refused == b->zero_refused
        && (a->flags & RCNODE_ANF_UNCAL) == (b->flags & RCNODE_ANF_UNCAL)
        && (a->flags & RCNODE_ANF_WARMING) == (b->flags & RCNODE_ANF_WARMING);
}

/**
 * @brief Whether the live values read the same.
 * @param a One.  @param b The other.
 * @return true when the angles, their q, the flags and the temperature's
 *         rate are equal.
 */
static bool same_live(const ang_view_t *a, const ang_view_t *b)
{
    return a->ang_x == b->ang_x && a->ang_y == b->ang_y && a->qx == b->qx
        && a->qy == b->qy && a->flags == b->flags && a->warm == b->warm;
}

void wireless_pane_set_ang(const ang_view_t *v)
{
    ang_view_t next;
    if (v != NULL) {
        memcpy(&next, v, sizeof(next));
    } else {
        memset(&next, 0, sizeof(next));
    }
    const bool frame = same_frame(&next, &s_ang);
    if (frame && same_live(&next, &s_ang)) {
        wln_role_follow(&s_f);
        return;
    }
    const rnode_view_t was = s_ang.rv;
    const bool zero_no = v != NULL && next.zero_refused != s_ang.zero_refused;
    s_ang = next;
    if (!frame) {
        settings_screen_invalidate();
        wln_alerts(&s_f, &was, v != NULL, zero_no ? TR(ANODE_ZERO_OLD) : NULL,
                   info_seen());
    } else {
        settings_screen_live();
    }
    wln_role_follow(&s_f);
}

/* -------------------------------------------------------------- NODE ROLE */

/** @brief NODE ROLE's row (WLN_ROLE_ROW(), wireless_node.h). */
WLN_ROLE_ROW(wireless_ang_role_row, s_f);
