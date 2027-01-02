/**
 * @file
 * @brief SETUP's model for the bench-style screens (node_bui_int.h): the
 *        hub's tiles per role, their rows, the rows' values and choices,
 *        the keypad's and the keyboard's takes, the changes UNSAVED
 *        CHANGES lists, and the band's state.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_bui_int.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ncore_role.h"
#include "node_board_vals.h"
#include "node_setup.h"
#include "node_text.h"
#include "ui_theme.h"

/** @brief The cell of an empty and a full LiPo, mV: the battery's 0% and
 *         100%. @{ */
#define BATT_EMPTY_MV 3300
#define BATT_FULL_MV  4200 /**< full */
/** @} */
/** @brief A cell reading under this is no cell: USB, mV. */
#define BATT_NONE_MV 1000u
/** @brief The cell under this is low: amber, mV (NCORE_BAT_LOW's). */
#define BATT_LOW_MV 3500u
/** @brief RSSI at or above which 4, 3 and 2 link bars light, dBm. @{ */
#define RSSI_4 (-60)
#define RSSI_3 (-70) /**< 3 bars */
#define RSSI_2 (-80) /**< 2 bars */
/** @} */
/** @brief INA228 ADDRESS's choices: AUTO, then 0x40 to 0x4F. */
#define ADDR_OPTS 17u
/** @brief AUTO OFF's and DIM AFTER's choices. */
#define TIME_OPTS 4u
/** @brief AUTO OFF's choices, min, and DIM AFTER's, s. @{ */
static const uint8_t k_auto_off[TIME_OPTS] = { 0u, 5u, 10u, 30u };
static const uint8_t k_dim[TIME_OPTS] = { 0u, 10u, 30u, 60u }; /**< s */
/** @} */
/** @brief The keyboard's pages: 4, 5 and 5 keys in its rows. */
static const char *const k_kpages[NB_KPAGES] = {
    "ABCDEFGHIJKLMN", "OPQRSTUVWXYZ-_", "0123456789. ",
};

const char *nb_tx(uint8_t lang, dial_text_id_t id)
{
    return dial_text(lang == RCNODE_LANG_DE ? DK_LANG_DE : DK_LANG_EN, id);
}

const char *nb_role_word(uint8_t lang, uint8_t role)
{
    switch (role) {
    case RCNODE_ROLE_POWER:   return ns_text(lang, NS_TX_POWER);
    case RCNODE_ROLE_BALANCE: return ns_text(lang, NS_TX_R_BALANCE);
    case RCNODE_ROLE_SERVO:   return ns_text(lang, NS_TX_R_SERVO);
    case RCNODE_ROLE_ANGLE:   return ns_text(lang, NS_TX_R_ANGLE);
    default:                  return "?";
    }
}

unsigned nb_tiles(const nb_t *s, uint8_t *out)
{
    unsigned n = 0u;
    out[n++] = NB_T_NODE;
    if (s->role == RCNODE_ROLE_POWER) {
        out[n++] = NB_T_SENSOR;
        out[n++] = NB_T_LIGHT;
        out[n++] = NB_T_SCAN;
    } else if (s->role == RCNODE_ROLE_ANGLE) {
        out[n++] = NB_T_MOUNT;
        out[n++] = NB_T_SCREEN;
        out[n++] = NB_T_CAL;
    }
    if (s->geo == NUI_GEO_RECT) {
        out[n++] = NB_T_BATT;
    }
    return n;
}

unsigned nb_tile_rows(uint8_t tile, uint8_t *out)
{
    unsigned n = 0u;
    switch (tile) {
    case NB_T_NODE:
        out[n++] = NRF_ROW_ROLE;
        out[n++] = NRF_ROW_NAME;
        break;
    case NB_T_SENSOR:
        out[n++] = NRF_ROW_BOARD;
        out[n++] = NRF_ROW_ADDR;
        out[n++] = NRF_ROW_SHUNT;
        out[n++] = NRF_ROW_FACTOR;
        out[n++] = NRF_ROW_DIR;
        out[n++] = NRF_ROW_RANGE;
        break;
    case NB_T_LIGHT:
        out[n++] = NRF_ROW_LIGHT;
        break;
    case NB_T_MOUNT:
        out[n++] = NRF_ROW_AXIS;
        out[n++] = NRF_ROW_LEN;
        out[n++] = NRF_ROW_ARC;
        break;
    case NB_T_SCREEN:
        out[n++] = NRF_ROW_DIM;
        out[n++] = NRF_ROW_AUTO_OFF;
        break;
    default:
        break;
    }
    return n;
}

void nb_tile_text(uint8_t lang, uint8_t tile, const char **name,
                  const char **line)
{
    switch (tile) {
    case NB_T_NODE:
        *name = nb_tx(lang, DIAL_N_TILE_NODE);
        *line = nb_tx(lang, DIAL_N_TILE_NODE_SUB);
        return;
    case NB_T_SENSOR:
        *name = nb_tx(lang, DIAL_N_TILE_SENSOR);
        *line = nb_tx(lang, DIAL_N_TILE_SENSOR_SUB);
        return;
    case NB_T_LIGHT:
        *name = ns_text(lang, NS_TX_LIGHT);
        *line = nb_tx(lang, DIAL_N_TILE_LIGHT_SUB);
        return;
    case NB_T_SCAN:
        *name = ns_text(lang, NS_TX_SCAN);
        *line = nb_tx(lang, DIAL_N_TILE_SCAN_SUB);
        return;
    case NB_T_MOUNT:
        *name = nb_tx(lang, DIAL_N_TILE_MOUNT);
        *line = nb_tx(lang, DIAL_N_TILE_MOUNT_SUB);
        return;
    case NB_T_SCREEN:
        *name = nb_tx(lang, DIAL_N_TILE_SCREEN);
        *line = nb_tx(lang, DIAL_N_TILE_SCREEN_SUB);
        return;
    case NB_T_BATT:
        *name = nb_tx(lang, DIAL_N_TILE_BATT);
        *line = "";
        return;
    default:
        *name = nb_tx(lang, DIAL_N_CALIBRATE);
        *line = "";
        return;
    }
}

const char *nb_row_name(uint8_t lang, uint8_t row)
{
    switch (row) {
    case NRF_ROW_ROLE:     return nb_tx(lang, DIAL_N_ROLE);
    case NRF_ROW_NAME:     return ns_text(lang, NS_TX_NAME);
    case NRF_ROW_ADDR:     return ns_text(lang, NS_TX_ADDR);
    case NRF_ROW_SHUNT:    return ns_text(lang, NS_TX_SHUNT);
    case NRF_ROW_RANGE:    return ns_text(lang, NS_TX_INA_RANGE);
    case NRF_ROW_BOARD:    return ns_text(lang, NS_TX_BOARD);
    case NRF_ROW_FACTOR:   return ns_text(lang, NS_TX_FACTOR);
    case NRF_ROW_DIR:      return ns_text(lang, NS_TX_DIR);
    case NRF_ROW_LIGHT:    return ns_text(lang, NS_TX_LIGHT);
    case NRF_ROW_SCAN:     return ns_text(lang, NS_TX_SCAN);
    case NRF_ROW_AXIS:     return naf_row_axis(lang);
    case NRF_ROW_LEN:      return naf_row_len(lang);
    case NRF_ROW_ARC:      return naf_row_arc(lang);
    case NRF_ROW_AUTO_OFF: return naf_row_auto_off(lang);
    case NRF_ROW_DIM:      return naf_row_dim(lang);
    case NRF_ROW_CAL:      return naf_row_cal(lang);
    default:               return ns_text(lang, NS_TX_SAVE);
    }
}

uint8_t nb_row_kind(uint8_t row)
{
    return row == NRF_ROW_NAME ? NB_RK_KEYS
           : row == NRF_ROW_SHUNT || row == NRF_ROW_LEN
                     || row == NRF_ROW_FACTOR ? NB_RK_PAD : NB_RK_PICK;
}

unsigned nb_opts(const nb_t *s, uint8_t row)
{
    switch (row) {
    case NRF_ROW_ROLE:     return s->n_roles;
    case NRF_ROW_ADDR:     return ADDR_OPTS;
    case NRF_ROW_RANGE:
    case NRF_ROW_LIGHT:    return NST_LIGHT_N;  /* AUTO, FINE, COARSE too */
    case NRF_ROW_AXIS:     return 2u;
    case NRF_ROW_BOARD:    return NBV_BOARDS;
    case NRF_ROW_DIR:      return NBV_DIRS;
    case NRF_ROW_ARC:      return NAF_ARC_N;
    case NRF_ROW_AUTO_OFF:
    case NRF_ROW_DIM:      return TIME_OPTS;
    default:               return 0u;
    }
}

/** @brief A value's place in a list of choices.  @param v the value
 *  @param list the choices @param n their count @return the place; 0 for
 *  one not in the list */
static unsigned place_of(unsigned v, const uint8_t *list, unsigned n)
{
    for (unsigned i = 0u; i < n; ++i) {
        if (list[i] == v) {
            return i;
        }
    }
    return 0u;
}

/**
 * @brief The choice values hold.
 * @param s    the state: the roles
 * @param row  nrf_row_t
 * @param role the role
 * @param v    the node's values
 * @param a    the ANGLE settings
 * @return its index
 */
static unsigned opt_of(const nb_t *s, uint8_t row, uint8_t role,
                       const nst_vals_t *v, const naf_set_t *a)
{
    switch (row) {
    case NRF_ROW_ROLE:
        for (unsigned i = 0u; i < s->n_roles; ++i) {
            if (s->roles[i] == role) {
                return i;
            }
        }
        return 0u;
    case NRF_ROW_ADDR:
        return v->i228 == NST_I228_UNREAD    ? ADDR_OPTS   /* none of them */
               : v->i228 == RCNODE_I228_AUTO ? 0u
               : (unsigned)(v->i228 - RCNODE_I228_MIN + 1u);
    case NRF_ROW_RANGE:    return v->range;
    case NRF_ROW_BOARD:    return nbv_board(v);
    case NRF_ROW_DIR:      return v->reversed ? 1u : 0u;
    case NRF_ROW_LIGHT:    return v->light;
    case NRF_ROW_AXIS:     return a->axis;   /* UNREAD: no choice of the two */
    case NRF_ROW_ARC: {
        uint8_t arcs[NAF_ARC_N];
        for (unsigned i = 0u; i < NAF_ARC_N; ++i) {
            arcs[i] = naf_arc_deg(i);
        }
        return place_of(a->arc_deg, arcs, NAF_ARC_N);
    }
    case NRF_ROW_AUTO_OFF: return place_of(a->auto_off, k_auto_off, TIME_OPTS);
    case NRF_ROW_DIM:      return place_of(a->dim, k_dim, TIME_OPTS);
    default:               return 0u;
    }
}

unsigned nb_opt_now(const nb_t *s, uint8_t row)
{
    return opt_of(s, row, s->role_edit, &s->edit, &s->aedit);
}

const char *nb_opt_label(const nb_t *s, uint8_t lang, uint8_t row,
                         unsigned i, char *buf, size_t n)
{
    static const int k_range[3] = { NS_TX_AUTO, NS_TX_FINE, NS_TX_COARSE };
    static const int k_light[NST_LIGHT_N] = { NS_TX_OFF, NS_TX_POWER,
                                              NS_TX_TEMP };
    switch (row) {
    case NRF_ROW_ROLE:
        return nb_role_word(lang, i < s->n_roles ? s->roles[i] : 0u);
    case NRF_ROW_ADDR:
        if (i == 0u) {
            return ns_text(lang, NS_TX_AUTO);
        }
        if (i >= ADDR_OPTS) {
            return ns_text(lang, NS_TX_NOT_READ);
        }
        snprintf(buf, n, "0x%02X", (unsigned)(RCNODE_I228_MIN + i - 1u));
        return buf;
    case NRF_ROW_BOARD:
        return nbv_board_name(lang, i);
    case NRF_ROW_DIR:
        return nbv_dir_name(lang, i == 1u);
    case NRF_ROW_RANGE:
        return ns_text(lang, k_range[i < 3u ? i : 0u]);
    case NRF_ROW_LIGHT:
        return ns_text(lang, k_light[i < NST_LIGHT_N ? i : 0u]);
    case NRF_ROW_AXIS:
        naf_value(lang, 'a', i, buf, n);
        return buf;
    case NRF_ROW_ARC:
        naf_value(lang, 'r', naf_arc_deg(i), buf, n);
        return buf;
    case NRF_ROW_AUTO_OFF:
        naf_value(lang, 'o', k_auto_off[i < TIME_OPTS ? i : 0u], buf, n);
        return buf;
    case NRF_ROW_DIM:
        naf_value(lang, 'd', k_dim[i < TIME_OPTS ? i : 0u], buf, n);
        return buf;
    default:
        return "";
    }
}

void nb_opt_take(nb_t *s, uint8_t row, unsigned i)
{
    if (i >= nb_opts(s, row)) {
        return;
    }
    switch (row) {
    case NRF_ROW_ROLE:
        s->role_edit = s->roles[i];
        break;
    case NRF_ROW_ADDR:
        s->edit.i228 = i == 0u ? RCNODE_I228_AUTO
                       : (uint8_t)(RCNODE_I228_MIN + i - 1u);
        break;
    case NRF_ROW_BOARD:
        nbv_board_take(&s->edit, i);
        break;
    case NRF_ROW_DIR:
        s->edit.reversed = i == 1u;
        break;
    case NRF_ROW_RANGE:
        s->edit.range = (uint8_t)i;
        break;
    case NRF_ROW_LIGHT:
        s->edit.light = (uint8_t)i;
        break;
    case NRF_ROW_AXIS:
        s->aedit.axis = i != 0u ? NAF_AXIS_Y : NAF_AXIS_X;
        break;
    case NRF_ROW_ARC:
        s->aedit.arc_deg = naf_arc_deg(i);
        break;
    case NRF_ROW_AUTO_OFF:
        s->aedit.auto_off = k_auto_off[i];
        break;
    case NRF_ROW_DIM:
        s->aedit.dim = k_dim[i];
        break;
    default:
        break;
    }
}

/**
 * @brief A row's value from given values.
 * @param s    the state: the roles
 * @param lang RCNODE_LANG_*
 * @param row  nrf_row_t
 * @param role the role
 * @param v    the node's values
 * @param a    the ANGLE settings
 * @param buf  receives it
 * @param n    its size
 */
static void value_of(const nb_t *s, uint8_t lang, uint8_t row, uint8_t role,
                     const nst_vals_t *v, const naf_set_t *a, char *buf,
                     size_t n)
{
    char t[16];
    buf[0] = '\0';
    switch (row) {
    case NRF_ROW_NAME:
        snprintf(buf, n, "%s", v->name[0] != '\0' ? v->name
                                                  : ns_text(lang, NS_TX_NONE));
        return;
    case NRF_ROW_SHUNT:
        if (v->shunt == NST_SHUNT_UNREAD) {
            snprintf(buf, n, "%s", ns_text(lang, NS_TX_NOT_READ));
        } else {
            snprintf(buf, n, "%uu\xCE\xA9", (unsigned)v->shunt);
        }
        return;
    case NRF_ROW_FACTOR:
        nbv_factor(lang, v->factor, buf, n);
        return;
    case NRF_ROW_LEN:
        naf_value(lang, 'l', a->len_mm, buf, n);
        return;
    default:
        if (nb_opts(s, row) > 0u) {
            snprintf(buf, n, "%s",
                     nb_opt_label(s, lang, row,
                                  opt_of(s, row, role, v, a), t, sizeof t));
        }
        return;
    }
}

void nb_row_value(const nb_t *s, uint8_t lang, uint8_t row, char *buf,
                  size_t n)
{
    value_of(s, lang, row, s->role_edit, &s->edit, &s->aedit, buf, n);
}

void nb_row_saved(const nb_t *s, uint8_t lang, uint8_t row, char *buf,
                  size_t n)
{
    value_of(s, lang, row, s->role, &s->vals, &s->aset, buf, n);
}

unsigned nb_changed(const nb_t *s, uint8_t *out)
{
    uint8_t tiles[NB_T_N];
    uint8_t rows[NB_ROWS];
    unsigned k = 0u;
    const unsigned nt = nb_tiles(s, tiles);
    for (unsigned t = 0u; t < nt; ++t) {
        const unsigned nr = nb_tile_rows(tiles[t], rows);
        for (unsigned r = 0u; r < nr; ++r) {
            char a[NUI_TXT];
            char b[NUI_TXT];
            nb_row_value(s, RCNODE_LANG_EN, rows[r], a, sizeof a);
            nb_row_saved(s, RCNODE_LANG_EN, rows[r], b, sizeof b);
            if (strcmp(a, b) != 0) {
                out[k++] = rows[r];
            }
        }
    }
    return k;
}

void nb_pad_range(uint8_t lang, uint8_t row, char *buf, size_t n)
{
    char lo[16];
    char hi[16];
    if (row == NRF_ROW_SHUNT) {
        snprintf(lo, sizeof lo, "%u", (unsigned)RCNODE_SHUNT_MIN_UOHM);
        snprintf(hi, sizeof hi, "%uu\xCE\xA9",
                 (unsigned)RCNODE_SHUNT_MAX_UOHM);
    } else if (row == NRF_ROW_FACTOR) {
        nbv_factor(lang, RCNODE_FACTOR_MIN, lo, sizeof lo);
        nbv_factor(lang, RCNODE_FACTOR_MAX, hi, sizeof hi);
    } else {
        snprintf(lo, sizeof lo, "0, %u", (unsigned)NAF_LEN_MIN);
        snprintf(hi, sizeof hi, "%umm", (unsigned)NAF_LEN_MAX);
    }
    snprintf(buf, n, nb_tx(lang, DIAL_RANGE), lo, hi);
}

void nb_pad_text(const nb_t *s, char *buf, size_t n)
{
    if (s->row == NRF_ROW_FACTOR) {
        nbv_typed(s->buf, buf, n);
    } else {
        snprintf(buf, n, "%s%s", s->buf,
                 s->row == NRF_ROW_SHUNT ? "u\xCE\xA9" : "mm");
    }
}

unsigned nb_pad_now(const nb_t *s)
{
    if (s->row == NRF_ROW_FACTOR) {
        return s->edit.factor == NST_FACTOR_UNREAD ? RCNODE_FACTOR_ONE
                                                   : s->edit.factor;
    }
    if (s->row == NRF_ROW_SHUNT) {
        return s->edit.shunt == NST_SHUNT_UNREAD ? RCNODE_SHUNT_DEF_UOHM
                                                 : s->edit.shunt;
    }
    return s->aedit.len_mm;
}

/** @brief VOLTAGE FACTOR's step, 0.001 steps: 0.010. */
#define FACTOR_STEP 10u

/** @brief SHUNT's step at a value.  @param v µΩ @return µΩ */
static uint32_t shunt_step(uint32_t v)
{
    return v < 200u ? 5u : v < 1000u ? 10u : v < 5000u ? 50u : 100u;
}

void nb_pad_step(nb_t *s, int n)
{
    uint32_t v = (uint32_t)strtoul(s->buf, NULL, 10);
    if (s->row == NRF_ROW_SHUNT) {
        v = v < RCNODE_SHUNT_MIN_UOHM ? RCNODE_SHUNT_MIN_UOHM
            : v > RCNODE_SHUNT_MAX_UOHM ? RCNODE_SHUNT_MAX_UOHM : v;
        if (n > 0 && v < RCNODE_SHUNT_MAX_UOHM) {
            v += shunt_step(v);
        } else if (n < 0 && v > RCNODE_SHUNT_MIN_UOHM) {
            v -= shunt_step(v - 1u);
        }
        v = v < RCNODE_SHUNT_MIN_UOHM ? RCNODE_SHUNT_MIN_UOHM
            : v > RCNODE_SHUNT_MAX_UOHM ? RCNODE_SHUNT_MAX_UOHM : v;
    } else if (s->row == NRF_ROW_FACTOR) {
        v = n > 0 ? v + FACTOR_STEP : v > FACTOR_STEP ? v - FACTOR_STEP : 0u;
        v = v < RCNODE_FACTOR_MIN ? RCNODE_FACTOR_MIN
            : v > RCNODE_FACTOR_MAX ? RCNODE_FACTOR_MAX : v;
    } else {
        v = naf_len_turn((uint16_t)(v > NAF_LEN_MAX ? NAF_LEN_MAX : v), n);
    }
    snprintf(s->buf, sizeof s->buf, "%lu", (unsigned long)v);
}

void nb_name_step(nb_t *s, int n)
{
    char set[3u * NB_KPAGE_KEYS + 1u];
    set[0] = '\0';
    for (unsigned k = 0u; k < NB_KPAGES; ++k) {
        strncat(set, nb_kpage(k), sizeof set - strlen(set) - 1u);
    }
    const size_t m = strlen(set);
    const size_t len = strlen(s->buf);
    if (m == 0u || s->cur > len || s->cur >= RCNODE_UNAME_MAX) {
        return;
    }
    size_t i = 0u;
    if (s->cur == len) {
        i = n > 0 ? 0u : m - 1u;   /* a new character: A, or SPACE */
        s->buf[len + 1u] = '\0';
    } else {
        const char *at = strchr(set, s->buf[s->cur]);
        const size_t was = at != NULL ? (size_t)(at - set) : 0u;
        i = (was + m + (size_t)(n > 0 ? 1 : m - 1u)) % m;
    }
    s->buf[s->cur] = set[i];
}

bool nb_pad_take(nb_t *s)
{
    if (s->buf[0] == '\0') {
        return false;
    }
    const unsigned long v = strtoul(s->buf, NULL, 10);
    if (s->row == NRF_ROW_SHUNT) {
        if (v < RCNODE_SHUNT_MIN_UOHM || v > RCNODE_SHUNT_MAX_UOHM) {
            return false;
        }
        s->edit.shunt = (uint16_t)v;
        return true;
    }
    if (s->row == NRF_ROW_FACTOR) {
        if (v < RCNODE_FACTOR_MIN || v > RCNODE_FACTOR_MAX) {
            return false;
        }
        s->edit.factor = (uint16_t)v;
        return true;
    }
    if (v != 0u && (v < NAF_LEN_MIN || v > NAF_LEN_MAX)) {
        return false;
    }
    s->aedit.len_mm = (uint16_t)v;
    return true;
}

bool nb_name_take(nb_t *s)
{
    char t[RCNODE_UNAME_MAX + 1u];
    size_t a = 0u;
    size_t b = strlen(s->buf);
    while (a < b && s->buf[a] == ' ') {
        ++a;
    }
    while (b > a && s->buf[b - 1u] == ' ') {
        --b;
    }
    memcpy(t, s->buf + a, b - a);
    t[b - a] = '\0';
    if (t[0] != '\0' && !rcnode_uname_ok(t)) {
        return false;
    }
    memcpy(s->edit.name, t, sizeof t);
    return true;
}

const char *nb_kpage(unsigned page)
{
    return k_kpages[page < NB_KPAGES ? page : 0u];
}

void nb_state_of(const nb_live_t *l, const char **word, nui_state_t *st)
{
    memset(st, 0, sizeof *st);
    *word = ns_text(l->lang, l->linked ? NS_TX_PANEL : NS_TX_LOCAL);
    st->word = *word;
    st->linked = l->linked;
    st->bars = -1;
    if (l->linked && l->rssi_ok) {
        st->bars = l->rssi >= RSSI_4 ? 4 : l->rssi >= RSSI_3 ? 3
                   : l->rssi >= RSSI_2 ? 2 : 1;
    }
    if (l->batt_mv < BATT_NONE_MV) {
        st->batt_pct = -1;
        return;
    }
    const int pct = ((int)l->batt_mv - BATT_EMPTY_MV) * 100
                    / (BATT_FULL_MV - BATT_EMPTY_MV);
    st->batt_pct = (int16_t)(pct < 0 ? 0 : pct > 100 ? 100 : pct);
    st->batt_low = l->batt_mv < BATT_LOW_MV;
}
