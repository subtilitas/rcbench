/**
 * @file
 * @brief SETUP > WIRELESS' split pane.  See wireless_pane.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "wireless_pane.h"
#include "wireless_pane_test.h"

#include <stdio.h>
#include <string.h>

#include "sensors_rows.h"
#include "wireless_ang.h"
#include "wireless_srv.h"
#include "wireless_bal.h"
#include "wireless_printer.h"
#include "settings_screen.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "wl_search.h"

/** @brief The entry the pane shows; SETUP's reset selects the first. */
static int s_selected = WL_ENTRY_IMU;
/** @brief The Dial as the panel last read it. */
static dial_view_t s_dial;
/** @brief The commands the queue holds at most. */
#define CMD_Q 4u
/** @brief The rows' commands, waiting for the panel, oldest first. */
static dial_cmd_t s_q[CMD_Q];
/** @brief The commands in s_q. */
static unsigned   s_q_n;

/** @brief The IMU's settings, the enable row first and ANGLE SOURCE
 *         second: both stand while the IMU is off, so the source can go
 *         back to the AS5600 without switching the IMU on.  The custom
 *         rows stand between ANGLE SOURCE and AXIS while it is on. */
static const setting_id_t k_imu[] = { SET_IMU_EN, SET_ANGLE_SOURCE,
                                      SET_IMU_AXIS, SET_IMU_SIGN,
                                      SET_IMU_RATE, SET_IMU_ALGO,
                                      SET_IMU_FILTER, SET_IMU_SETTLE,
                                      SET_IMU_PREC };
/** @brief The Dial's settings, the enable row first. */
static const setting_id_t k_dial[] = { SET_DIAL_EN, SET_DIAL_THR,
                                       SET_DIAL_SRV };
/** @brief The power node's settings, the enable row first and INA228
 *         SOURCE second: both stand while the node is off. */
static const setting_id_t k_pnode[] = { SET_PNODE_EN, SET_I228_SRC,
                                         SET_PNODE_UOHM };

/** @brief The IMU's settings above ADVANCED: the first four of k_imu. */
#define IMU_FIRST 4u

/** @brief The IMU's custom rows while it is on, LAST ERROR's place
 *         (third) kept only while there is an error. */
static const ui_setlist_custom_t *const k_imu_live[] = {
    &wireless_pane_imu_scan_row, &wireless_pane_imu_bind_row,
    &wireless_pane_imu_err_row, &wireless_pane_imu_x_row,
    &wireless_pane_imu_y_row, &wireless_pane_imu_z_row,
    &wireless_pane_imu_bat_row, &wireless_pane_imu_zero_row,
    &wireless_pane_imu_unzero_row, &wireless_pane_imu_cal_row,
};
/** @brief The IMU's last custom rows, after SIGN: the heading ADVANCED and
 *         the two readings over the rest of k_imu. */
static const ui_setlist_custom_t *const k_imu_rare[] = {
    &settings_head_advanced, &wireless_pane_imu_frames_row,
    &wireless_pane_imu_c6_row,
};

_Static_assert(sizeof(k_imu) / sizeof(k_imu[0])
                   + sizeof(k_imu_live) / sizeof(k_imu_live[0])
                   + sizeof(k_imu_rare) / sizeof(k_imu_rare[0])
                   <= WL_ENTRY_ROWS_MAX,
               "the IMU's rows fit an entry");

/**
 * @brief Queue a command; a full queue drops it.
 * @param kind The command.  @param arg Its argument.
 */
static void push(uint8_t kind, uint8_t arg)
{
    if (s_q_n < CMD_Q) {
        s_q[s_q_n].kind = kind;
        s_q[s_q_n].arg = arg;
        ++s_q_n;
    }
}

bool wireless_pane_take_dial(dial_cmd_t *out)
{
    if (s_q_n == 0u || out == NULL) {
        return false;
    }
    *out = s_q[0];
    --s_q_n;
    memmove(&s_q[0], &s_q[1], s_q_n * sizeof(s_q[0]));
    return true;
}

/* ------------------------------------------------- the DIAL entry's rows */

/** @brief SCAN FOR DIAL's value: what the last scan did. @param out The
 *         text. @param n Its size. */
static void scan_value(char *out, size_t n)
{
    if (s_dial.link == DIAL_LINK_SCANNING) {
        snprintf(out, n, "%s", TR(DIAL_SCAN_RUNS));
    } else if (!s_dial.scan_done) {
        snprintf(out, n, "%s", TR(DIAL_SCAN_GO));
    } else if (s_dial.scan_cut) {
        snprintf(out, n, "%s", TR(DIAL_SCAN_CUT));
    } else if (s_dial.found_n == 0u) {
        snprintf(out, n, "%s", TR(DIAL_SCAN_NONE));
    } else {
        snprintf(out, n, TR(DIAL_SCAN_FOUND), (unsigned)s_dial.found_n);
    }
}

/** @brief A scan for SEARCH: refused while ARMED or while a scan runs,
 *         each with its text on the band, else asked. */
static void scan_tap(void)
{
    if (ui_router_status()->armed) {
        ui_router_set_alert(TR(DIAL_SCAN_ARMED));
        return;
    }
    /* The controller refuses a second scan: say so, ask for none. */
    if (s_dial.link == DIAL_LINK_SCANNING) {
        ui_router_set_alert(TR(NODE_SCAN_RUNNING));
        return;
    }
    push(DIAL_CMD_SCAN, 0u);
}


/** @brief BOUND DIAL's value: the bound Dial's name, its address, or NONE.
 *  @param out The text. @param n Its size. */
static void bind_value(char *out, size_t n)
{
    if (s_dial.bound_name[0] != '\0') {
        snprintf(out, n, "%s", s_dial.bound_name);
    } else if (s_dial.bound_addr[0] != '\0') {
        snprintf(out, n, "%s", s_dial.bound_addr);
    } else {
        snprintf(out, n, "%s", TR(DIAL_BIND_NONE));
    }
}

/**
 * @brief SEARCH's view of the Dial: the scan, the found Dials, the bound
 *        one and the link state.
 * @param out The view, zeroed.
 */
static void search_view(wls_view_t *out)
{
    out->scanning = s_dial.link == DIAL_LINK_SCANNING;
    out->scan_left_s = s_dial.scan_left_s;
    out->scan_done = s_dial.scan_done;
    out->scan_cut = s_dial.scan_cut;
    const unsigned n = s_dial.found_n < DIAL_FOUND_MAX ? s_dial.found_n
                                                       : DIAL_FOUND_MAX;
    out->found_n = (uint8_t)n;
    for (unsigned i = 0u; i < n; ++i) {
        wl_search_put(out, i, s_dial.found[i].addr, s_dial.found[i].name,
                      s_dial.found[i].rssi);
    }
    snprintf(out->bound_addr, sizeof(out->bound_addr), "%s",
             s_dial.bound_addr);
    snprintf(out->bound_name, sizeof(out->bound_name), "%s",
             s_dial.bound_name);
    (void)wireless_pane_dial_word(&s_dial, out->word, sizeof(out->word),
                                  &out->word_ink);
}

/** @brief SEARCH's bind of found Dial @p i, queued for the controller.
 *  @param i Its row. */
static void search_bind(uint8_t i)
{
    push(DIAL_CMD_BIND, i);
}

/** @brief SEARCH's UNBIND of the bound Dial, queued for the controller. */
static void search_unbind(void)
{
    push(DIAL_CMD_UNBIND, 0u);
}

/** @brief The Dial's entry as SEARCH asks it. */
static const wls_device_t k_search = {
    .entry = WL_ENTRY_DIAL,
    .kind = TX_DIAL_ENTRY,
    .bind_scanning = TX_DIAL_BIND_SCANNING,
    .bind_gone = TX_DIAL_BIND_GONE,
    .view = search_view,
    .scan = scan_tap,
    .bind = search_bind,
    .unbind = search_unbind,
};

/** @brief SCAN FOR DIAL tapped: SEARCH opens and a scan is asked. */
static void scan_open(void)
{
    wl_search_open(&k_search, true);
}

/** @brief BOUND DIAL tapped: SEARCH opens on the last scan's list. */
static void bind_open(void)
{
    wl_search_open(&k_search, false);
}

/** @brief SCAN FOR DIAL: the last scan's result; a tap opens SEARCH and
 *         scans. */
const ui_setlist_custom_t wireless_pane_scan_row = {
    .label = TX_DIAL_ROW_SCAN,
    .help = TX_DIAL_ROW_SCAN_HELP,
    .value_text = scan_value,
    .tap = scan_open,
};

/** @brief BOUND DIAL: the bound Dial; a tap opens SEARCH on the last
 *         scan's list. */
const ui_setlist_custom_t wireless_pane_bind_row = {
    .label = TX_DIAL_ROW_BIND,
    .help = TX_DIAL_ROW_BIND_HELP,
    .value_text = bind_value,
    .tap = bind_open,
};

/** @brief DIAL MODEL's value: M5STACK DIAL or GUITION K518 from INFO,
 *         NOT LINKED before it.  @param out The text. @param n Its size. */
static void model_value(char *out, size_t n)
{
    switch (s_dial.hw) {
    case DK_HW_DIAL11:
        snprintf(out, n, "%s", TR(DIAL_MODEL_M5));
        break;
    case DK_HW_K518:
        snprintf(out, n, "%s", TR(DIAL_MODEL_K518));
        break;
    default:
        snprintf(out, n, "%s", TR(DIAL_NOT_LINKED));
        break;
    }
}

/** @brief DIAL MODEL: the linked Dial's board, read only. */
const ui_setlist_custom_t wireless_pane_dial_model_row = {
    .label = TX_DIAL_ROW_MODEL,
    .help = TX_DIAL_ROW_MODEL_HELP,
    .value_text = model_value,
    .live = true,
};

/** @brief DIAL BATTERY's value from the last STATUS: EMPTY, LOW or the
 *         cell's volts; USB while USB powers it and the cell is unknown;
 *         NOT MEASURED for an unknown cell on its own (the M5Stack Dial);
 *         NOT LINKED before a STATUS.  @param out The text. @param n Its
 *         size. */
static void batt_value(char *out, size_t n)
{
    const unsigned mv = s_dial.batt_mv;
    const uint8_t f = s_dial.st_flags;
    if (!s_dial.have_status) {
        snprintf(out, n, "%s", TR(DIAL_NOT_LINKED));
    } else if ((f & DK_ST_BATT_UNKNOWN) != 0u) {
        snprintf(out, n, "%s", (f & DK_ST_USB) != 0u ? TR(DIAL_BAT_USB)
                                                    : TR(DIAL_BAT_UNKNOWN));
    } else if ((f & DK_ST_BATT_EMPTY) != 0u) {
        snprintf(out, n, TR(DIAL_BAT_EMPTY), mv / 1000u, (mv % 1000u) / 10u);
    } else if ((f & DK_ST_BATT_LOW) != 0u) {
        snprintf(out, n, TR(DIAL_BAT_LOW), mv / 1000u, (mv % 1000u) / 10u);
    } else {
        snprintf(out, n, TR(DIAL_BAT_V), mv / 1000u, (mv % 1000u) / 10u);
    }
}

/** @brief DIAL BATTERY: the Dial's cell, read only. */
const ui_setlist_custom_t wireless_pane_dial_batt_row = {
    .label = TX_DIAL_ROW_BATT,
    .help = TX_DIAL_ROW_BATT_HELP,
    .value_text = batt_value,
    .live = true,
};

/* ------------------------------------------------------------- the pane */

int wireless_pane_selected(void)
{
    return s_selected;
}

void wireless_pane_select(int entry)
{
    if (entry >= 0 && entry < WL_ENTRY_COUNT) {
        const bool opened = entry == WL_ENTRY_PRINTER && s_selected != entry;
        s_selected = entry;
        if (opened) {
            wireless_printer_opened();
        }
    }
}

int wireless_pane_entry_of(setting_id_t id)
{
    for (size_t i = 0; i < sizeof(k_imu) / sizeof(k_imu[0]); ++i) {
        if (k_imu[i] == id) {
            return WL_ENTRY_IMU;
        }
    }
    for (size_t i = 0; i < sizeof(k_dial) / sizeof(k_dial[0]); ++i) {
        if (k_dial[i] == id) {
            return WL_ENTRY_DIAL;
        }
    }
    for (size_t i = 0; i < sizeof(k_pnode) / sizeof(k_pnode[0]); ++i) {
        if (k_pnode[i] == id) {
            return WL_ENTRY_PNODE;
        }
    }
    if (wireless_bal_owns(id)) {
        return WL_ENTRY_BAL;
    }
    if (wireless_ang_owns(id)) {
        return WL_ENTRY_ANG;
    }
    if (wireless_srv_owns(id)) {
        return WL_ENTRY_SRV;
    }
    return -1;
}

/**
 * @brief Append a setting row.
 * @param out The rows, NULL to count.  @param max Their room.
 * @param n The count so far.  @param id The setting.
 * @return The count after it.
 */
static int add_id(wl_row_t *out, int max, int n, setting_id_t id)
{
    if (out != NULL && n < max) {
        out[n].id = id;
        out[n].custom = NULL;
    }
    return n + 1;
}

/**
 * @brief Append a custom row.
 * @param out The rows, NULL to count.  @param max Their room.
 * @param n The count so far.  @param c The row.
 * @return The count after it.
 */
static int add_custom(wl_row_t *out, int max, int n,
                      const ui_setlist_custom_t *c)
{
    if (out != NULL && n < max) {
        out[n].id = (setting_id_t)0;
        out[n].custom = c;
    }
    return n + 1;
}

int wireless_pane_rows(int entry, wl_row_t *out, int max)
{
    int n = 0;
    if (entry == WL_ENTRY_IMU) {
        /* Off: IMU and ANGLE SOURCE. */
        n = add_id(out, max, n, k_imu[0]);
        n = add_id(out, max, n, k_imu[1]);
        if (settings_get_bool(SET_IMU_EN)) {
            for (size_t i = 0; i < sizeof(k_imu_live) / sizeof(k_imu_live[0]);
                 ++i) {
                if (k_imu_live[i] != &wireless_pane_imu_err_row
                    || wireless_pane_imu_err()) {
                    n = add_custom(out, max, n, k_imu_live[i]);
                }
            }
            for (size_t i = 2; i < IMU_FIRST; ++i) {
                n = add_id(out, max, n, k_imu[i]);
            }
            for (size_t i = 0; i < sizeof(k_imu_rare) / sizeof(k_imu_rare[0]);
                 ++i) {
                n = add_custom(out, max, n, k_imu_rare[i]);
            }
            for (size_t i = IMU_FIRST; i < sizeof(k_imu) / sizeof(k_imu[0]);
                 ++i) {
                n = add_id(out, max, n, k_imu[i]);
            }
        }
    } else if (entry == WL_ENTRY_DIAL) {
        n = add_id(out, max, n, SET_DIAL_EN);
        if (settings_get_bool(SET_DIAL_EN)) {
            n = add_custom(out, max, n, &wireless_pane_scan_row);
            n = add_custom(out, max, n, &wireless_pane_bind_row);
            n = add_custom(out, max, n, &wireless_pane_dial_model_row);
            n = add_custom(out, max, n, &wireless_pane_dial_batt_row);
            n = add_id(out, max, n, SET_DIAL_THR);
            n = add_id(out, max, n, SET_DIAL_SRV);
        }
    } else if (entry == WL_ENTRY_PNODE) {
        /* Off: Power node and INA228 SOURCE. */
        n = add_id(out, max, n, SET_PNODE_EN);
        n = add_id(out, max, n, SET_I228_SRC);
        if (settings_get_bool(SET_PNODE_EN)) {
            n = add_custom(out, max, n, &wireless_pane_pnode_scan_row);
            n = add_custom(out, max, n, &wireless_pane_pnode_bind_row);
            n = add_custom(out, max, n, &wireless_pane_pnode_name_row);
            n = add_custom(out, max, n, &wireless_pane_pnode_role_row);
            n = add_custom(out, max, n, &wireless_pane_pnode_bat_row);
            n = add_custom(out, max, n, &wireless_pane_pnode_i228_row);
            n = add_custom(out, max, n, &wireless_pane_pnode_addr_row);
            n = add_custom(out, max, n, &wireless_pane_pnode_board_row);
            n = add_id(out, max, n, SET_PNODE_UOHM);
            n = add_custom(out, max, n, &settings_head_advanced);
            n = add_custom(out, max, n, &wireless_pane_pnode_factor_row);
            n = add_custom(out, max, n, &wireless_pane_pnode_dir_row);
            n = add_custom(out, max, n, &wireless_pane_pnode_range_row);
        }
    } else if (entry == WL_ENTRY_BAL) {
        n = wireless_bal_rows(out, max);
    } else if (entry == WL_ENTRY_PRINTER) {
        n = wireless_printer_rows(out, max);
    } else if (entry == WL_ENTRY_ANG) {
        n = wireless_ang_rows(out, max);
    } else if (entry == WL_ENTRY_SRV) {
        n = wireless_srv_rows(out, max);
    }
    return n;
}

const char *wireless_pane_name(int entry, char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    buf[0] = '\0';
    if (entry == WL_ENTRY_IMU) {
        snprintf(buf, n, "%s", TR(IMU_ENTRY));
    } else if (entry == WL_ENTRY_DIAL) {
        snprintf(buf, n, "%s", TR(DIAL_ENTRY));
    } else if (entry == WL_ENTRY_PNODE) {
        snprintf(buf, n, "%s", TR(PNODE_ENTRY));
    } else if (entry == WL_ENTRY_BAL) {
        snprintf(buf, n, "%s", TR(BNODE_ENTRY));
    } else if (entry == WL_ENTRY_PRINTER) {
        snprintf(buf, n, "%s", TR(PRN_ENTRY));
    } else if (entry == WL_ENTRY_ANG) {
        snprintf(buf, n, "%s", TR(ANODE_ENTRY));
    } else if (entry == WL_ENTRY_SRV) {
        snprintf(buf, n, "%s", TR(SNODE_ENTRY));
    }
    return buf;
}

const char *wireless_pane_dial_word(const dial_view_t *v, char *buf,
                                    size_t n, gfx_color_t *ink)
{
    gfx_color_t col = UI_TEXT_DIM;
    if (buf == NULL || n == 0u) {
        return "";
    }
    const uint8_t link = v != NULL ? v->link : (uint8_t)DIAL_LINK_OFF;
    switch (link) {
    case DIAL_LINK_STARTING:
        snprintf(buf, n, "%s", TR(IMU_ST_STARTING));
        break;
    case DIAL_LINK_NO_BT:
        snprintf(buf, n, "%s", TR(IMU_ST_NO_BT));
        col = UI_WARN;
        break;
    case DIAL_LINK_C6_FAILED:
        snprintf(buf, n, "%s", settings_screen_c6_failed());
        col = UI_WARN;
        break;
    case DIAL_LINK_NONE:
        snprintf(buf, n, "%s", TR(DIAL_ST_NONE));
        break;
    case DIAL_LINK_SCANNING:
        snprintf(buf, n, "%s", TR(IMU_ST_SCANNING));
        break;
    case DIAL_LINK_CONNECTING:
        snprintf(buf, n, "%s", TR(IMU_ST_CONNECTING));
        break;
    case DIAL_LINK_NOT_DIAL:
        snprintf(buf, n, "%s", TR(DIAL_ST_NOT_DIAL));
        col = UI_WARN;
        break;
    case DIAL_LINK_WAITING:
        snprintf(buf, n, "%s", TR(DIAL_ST_WAITING));
        break;
    case DIAL_LINK_PROTO:
        snprintf(buf, n, TR(DIAL_ST_PROTO), (unsigned)v->proto);
        col = UI_WARN;
        break;
    case DIAL_LINK_UP:
        snprintf(buf, n, "%s", TR(DIAL_ST_UP));
        col = UI_OK;
        break;
    case DIAL_LINK_DEGRADED:
        snprintf(buf, n, "%s", TR(DIAL_ST_DEGRADED));
        col = UI_WARN;
        break;
    case DIAL_LINK_LOST:
        snprintf(buf, n, "%s", TR(DIAL_ST_LOST));
        col = UI_WARN;
        break;
    case DIAL_LINK_OFF:
    default:
        snprintf(buf, n, "%s", TR(OFF));
        break;
    }
    if (ink != NULL) {
        *ink = col;
    }
    return buf;
}

const char *wireless_pane_state(int entry, char *buf, size_t n,
                                gfx_color_t *ink)
{
    if (buf == NULL || n == 0u || ink == NULL) {
        return "";
    }
    buf[0] = '\0';
    *ink = UI_TEXT_DIM;
    if (entry == WL_ENTRY_IMU) {
        if (!settings_get_bool(SET_IMU_EN)) {
            snprintf(buf, n, "%s", TR(OFF));
        } else {
            (void)sensors_rows_imu_state(buf, n, ink);
        }
    } else if (entry == WL_ENTRY_DIAL) {
        if (!settings_get_bool(SET_DIAL_EN)) {
            snprintf(buf, n, "%s", TR(OFF));
        } else {
            (void)wireless_pane_dial_word(&s_dial, buf, n, ink);
        }
    } else if (entry == WL_ENTRY_PNODE) {
        if (!settings_get_bool(SET_PNODE_EN)) {
            snprintf(buf, n, "%s", TR(OFF));
        } else {
            (void)wireless_pane_pnode_word(wireless_pane_pnode(), buf, n,
                                           ink);
        }
    } else if (entry == WL_ENTRY_BAL) {
        (void)wireless_bal_state(buf, n, ink);
    } else if (entry == WL_ENTRY_PRINTER) {
        (void)wireless_printer_state(buf, n, ink);
    } else if (entry == WL_ENTRY_ANG) {
        (void)wireless_ang_state(buf, n, ink);
    } else if (entry == WL_ENTRY_SRV) {
        (void)wireless_srv_state(buf, n, ink);
    }
    return buf;
}

bool wireless_pane_on(int entry)
{
    return entry == WL_ENTRY_SRV && wireless_srv_state_on();
}

void wireless_pane_reset(int entry)
{
    if (entry == WL_ENTRY_IMU) {
        settings_reset_rows(k_imu, (int)(sizeof(k_imu) / sizeof(k_imu[0])));
    } else if (entry == WL_ENTRY_DIAL) {
        settings_reset_rows(k_dial,
                            (int)(sizeof(k_dial) / sizeof(k_dial[0])));
    } else if (entry == WL_ENTRY_PNODE) {
        settings_reset_rows(k_pnode,
                            (int)(sizeof(k_pnode) / sizeof(k_pnode[0])));
    } else if (entry == WL_ENTRY_BAL) {
        wireless_bal_reset();
    } else if (entry == WL_ENTRY_ANG) {
        wireless_ang_reset();
    } else if (entry == WL_ENTRY_SRV) {
        wireless_srv_reset();
    }
}

/**
 * @brief Whether two found Dials read the same.
 * @param a One.
 * @param b The other.
 * @return true when every field is equal.
 */
static bool dev_eq(const dial_dev_t *a, const dial_dev_t *b)
{
    return memcmp(a->addr, b->addr, sizeof(a->addr)) == 0
        && memcmp(a->name, b->name, sizeof(a->name)) == 0
        && a->rssi == b->rssi;
}

/**
 * @brief Whether two views of the controller read the same, field by
 *        field: the struct has padding, so its bytes are no measure.
 * @param a One.
 * @param b The other.
 * @return true when every field is equal.
 */
static bool view_eq(const dial_view_t *a, const dial_view_t *b)
{
    if (a->link != b->link || a->scan_done != b->scan_done
        || a->scan_cut != b->scan_cut || a->found_n != b->found_n
        || a->scan_left_s != b->scan_left_s
        || a->hidden != b->hidden || a->proto != b->proto
        || a->bind_refused != b->bind_refused || a->hw != b->hw
        || a->have_status != b->have_status || a->batt_mv != b->batt_mv
        || a->st_flags != b->st_flags
        || memcmp(a->bound_addr, b->bound_addr, sizeof(a->bound_addr)) != 0
        || memcmp(a->bound_name, b->bound_name, sizeof(a->bound_name)) != 0) {
        return false;
    }
    for (size_t i = 0; i < DIAL_FOUND_MAX; ++i) {
        if (!dev_eq(&a->found[i], &b->found[i])) {
            return false;
        }
    }
    return true;
}

void wireless_pane_set_dial(const dial_view_t *v)
{
    dial_view_t next;
    if (v != NULL) {
        memcpy(&next, v, sizeof(next));
    } else {
        memset(&next, 0, sizeof(next));
    }
    if (view_eq(&next, &s_dial)) {
        return;
    }
    /* A bind the controller refused after the pick queued it: a scan that
     * started first, or a list that changed under it. */
    const bool refused = v != NULL && next.bind_refused != s_dial.bind_refused;
    s_dial = next;
    settings_screen_invalidate();
    if (refused) {
        ui_router_set_alert(s_dial.link == DIAL_LINK_SCANNING
                                ? TR(DIAL_BIND_SCANNING) : TR(DIAL_BIND_GONE));
    }
}
