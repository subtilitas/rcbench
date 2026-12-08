/**
 * @file node_rface.c
 * @brief The round node's faces without hardware (node_rface.h): the
 *        boot face, METER, EXTREMES, the ANGLE face, SETUP, CALIBRATE, the
 *        update and the power messages as scenes of the round GUI; the
 *        ANGLE and power faces' drawing is node_aface.c's, METER's and
 *        EXTREMES' node_rmeter.c's.
 *
 * Rows of a scene are the M5 Dial's 240 x 240 rows, which dk518_draw.c
 * takes about the middle at 3/2 onto the 360 x 360 glass.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_rface.h"

#include <stdio.h>
#include <string.h>

#include "dial_text.h"
#include "ncore_role.h"
#include "node_setup.h"
#include "ui_theme.h"

/** @brief The cell voltage of an empty and a full LiPo cell, mV: the
 *         battery glyph's 0% and 100%, as the knob's. @{ */
#define BATT_EMPTY_MV 3300
#define BATT_FULL_MV  4200 /**< full */
/** @} */
/** @brief A cell reading under this is no cell: USB, mV. */
#define BATT_NONE_MV 1000u
/** @brief RSSI at or above which 4, 3 and 2 link bars light, dBm; below
 *         the last, 1; as the knob's. @{ */
#define RSSI_4 (-60)
#define RSSI_3 (-70) /**< 3 bars */
#define RSSI_2 (-80) /**< 2 bars */
/** @} */
/** @brief The INA228's shunt full scale, µV, at ADCRANGE 0 and 1. @{ */
#define FS0_UV 163840
#define FS1_UV 40960 /**< ADCRANGE 1 */
/** @} */
/** @brief The choices of INA228 ADDRESS: AUTO, then 0x40 to 0x4F. */
#define ADDR_OPTS 17u
/** @brief The choices of NODE AXIS, AUTO OFF and DIM AFTER. @{ */
#define AXIS_OPTS 2u
#define TIME_OPTS 4u /**< AUTO OFF, DIM AFTER */
/** @} */
/** @brief AUTO OFF's choices, min, and DIM AFTER's, s. @{ */
static const uint8_t k_auto_off[TIME_OPTS] = { 0u, 5u, 10u, 30u };
static const uint8_t k_dim[TIME_OPTS] = { 0u, 10u, 30u, 60u }; /**< s */
/** @} */

/** @brief NAME's characters after END, in the order a detent steps. */
static const char k_set[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_. ";
/** @brief NAME's set: END and the characters. */
#define SET_N ((uint8_t)(sizeof k_set))
/** @brief NAME's END: the name ends at the place. */
#define SET_END 0u

/** @brief The faces' own words. */
typedef enum {
    TX_ROLE = 0,   /**< "ROLE" */
    TX_ANGLE,      /**< "ANGLE" */
    TX_BALANCE,    /**< "BALANCE" */
    TX_SERVO,      /**< "SERVO" */
    TX_PANEL,      /**< "PANEL": the pill while linked */
    TX_LOCAL,      /**< "LOCAL": the pill without a link */
    TX_PRESS_SETUP, /**< the boot face's offer */
    TX_END,        /**< NAME's END */
    TX_SPACE,      /**< NAME's space */
    TX_NEXT,       /**< NAME's hint */
    TX_DONE,       /**< NAME's hint on END */
    TX_AGAIN,      /**< I2C SCAN's hint */
    TX_UPD_HOLD,   /**< the update's accept */
    TX_UPD_WAIT,   /**< the update's refuse */
    TX_UPD_KEEP,   /**< the update's transfer */
    TX_COUNT
} tx_t;

/** @brief The words, English then German, in tx_t order. */
static const char *const k_text[TX_COUNT][2] = {
    { "ROLE",                "ROLLE" },
    { "ANGLE",               "WINKEL" },
    { "BALANCE",             "BALANCE" },
    { "SERVO",               "SERVO" },
    { "PANEL",               "PANEL" },
    { "LOCAL",               "LOKAL" },
    { "PRESS: SETUP",        "DRÜCKEN: SETUP" },
    { "END",                 "ENDE" },
    { "SPACE",               "LEER" },
    { "PRESS: NEXT",         "DRÜCKEN: WEITER" },
    { "PRESS: DONE",         "DRÜCKEN: FERTIG" },
    { "PRESS: AGAIN",        "DRÜCKEN: ERNEUT" },
    { "HOLD BOOT TO ACCEPT", "BOOT HALTEN: ANNEHMEN" },
    { "OR WAIT: REFUSED",    "ODER WARTEN: ABGELEHNT" },
    { "KEEP THE NODE ON",    "KNOTEN AN LASSEN" },
};

/** @brief A word.  @param lang RCNODE_LANG_* @param t tx_t
 *  @return the text */
static const char *tx(uint8_t lang, tx_t t)
{
    return k_text[t][lang == RCNODE_LANG_DE ? 1 : 0];
}

/** @brief The language as the dial texts take it.  @param lang
 *  RCNODE_LANG_* @return DK_LANG_* */
static uint8_t dk(uint8_t lang)
{
    return lang == RCNODE_LANG_DE ? DK_LANG_DE : DK_LANG_EN;
}

/** @brief A role's word.  @param lang RCNODE_LANG_* @param role
 *  RCNODE_ROLE_* @return the word; "?" for another */
static const char *role_word(uint8_t lang, uint8_t role)
{
    switch (role) {
    case RCNODE_ROLE_POWER:   return ns_text(lang, NS_TX_POWER);
    case RCNODE_ROLE_BALANCE: return tx(lang, TX_BALANCE);
    case RCNODE_ROLE_SERVO:   return tx(lang, TX_SERVO);
    case RCNODE_ROLE_ANGLE:   return tx(lang, TX_ANGLE);
    default:                  return "?";
    }
}

int32_t nrf_fs_ma(uint32_t shunt_uohm, uint8_t adcrange)
{
    if (shunt_uohm == 0u) {
        return 0;
    }
    const int64_t uv = adcrange != 0u ? FS1_UV : FS0_UV;
    return (int32_t)(uv * 1000 / (int64_t)shunt_uohm);
}

void nrf_init(nrf_t *s, const nst_vals_t *vals, uint8_t role,
              uint8_t offered, const nscan_part_t *parts, size_t n_parts,
              uint32_t now_ms)
{
    if (s == NULL || vals == NULL) {
        return;
    }
    memset(s, 0, sizeof *s);
    s->mode = NRF_BOOT;
    s->role = role;
    s->role_edit = role;
    for (uint8_t r = 1u; r < 8u && s->n_roles < NRF_ROLES; ++r) {
        if ((offered & NCORE_ROLE_BIT(r)) != 0u) {
            s->roles[s->n_roles++] = r;
        }
    }
    s->t_start = now_ms;
    s->t_input = now_ms;
    s->vals = *vals;
    s->edit = *vals;
    s->parts = parts;
    s->n_parts = n_parts;
    naf_set_default(&s->aset);
    s->aedit = s->aset;
}

void nrf_vals(nrf_t *s, const nst_vals_t *vals)
{
    if (s == NULL || vals == NULL || s->mode >= NRF_LIST) {
        return;
    }
    s->vals = *vals;
}

void nrf_aset(nrf_t *s, const naf_set_t *set)
{
    if (s == NULL || set == NULL || nrf_in_setup(s)) {
        return;
    }
    s->aset = *set;
}

void nrf_zero_done(nrf_t *s, naf_zero_t res, uint32_t now_ms)
{
    if (s == NULL) {
        return;
    }
    s->msg = true;
    s->zero = (uint8_t)res;
    s->msg_ms = now_ms;
}

void nrf_cal_taken(nrf_t *s, bool taken)
{
    if (s != NULL && s->mode == NRF_CAL && !s->cal.done) {
        s->cal.taken = taken;
    }
}

void nrf_cal_done(nrf_t *s, bool ok, const uint16_t g_mg[NAF_CAL_STEPS],
                  bool saved)
{
    if (s == NULL || s->mode != NRF_CAL) {
        return;
    }
    s->cal.done = true;
    s->cal.ok = ok;
    s->cal.saved = ok && saved;
    if (g_mg != NULL) {
        memcpy(s->cal.g_mg, g_mg, sizeof s->cal.g_mg);
    }
}

/** @brief Whether a row is one of the node's: its role's, ORIENTATION
 *  only where the screen turns.  @param s the state @param r nrf_row_t
 *  @return true when it is */
static bool row_of(const nrf_t *s, unsigned r)
{
    if (r == NRF_ROW_ROLE || r == NRF_ROW_NAME || r == NRF_ROW_SAVE) {
        return true;
    }
    if (s->role == RCNODE_ROLE_POWER) {
        return r <= NRF_ROW_SCAN;
    }
    return s->role == RCNODE_ROLE_ANGLE && r >= NRF_ROW_AXIS
           && r <= NRF_ROW_CAL && (r != NRF_ROW_TURN || s->turns);
}

void nrf_turns(nrf_t *s, bool on)
{
    if (s != NULL) {
        s->turns = on;
    }
}

unsigned nrf_rows(const nrf_t *s, uint8_t *out)
{
    unsigned n = 0;
    for (unsigned r = 0u; r < (unsigned)NRF_ROW_N; ++r) {
        if (row_of(s, r)) {
            out[n++] = (uint8_t)r;
        }
    }
    return n;
}

/** @brief The row the list's focus is on.  @param s the state
 *  @return nrf_row_t */
static uint8_t row_at(const nrf_t *s)
{
    uint8_t rows[NRF_ROW_N];
    const unsigned n = nrf_rows(s, rows);
    if (n == 0u) {
        return NRF_ROW_ROLE;   /* every role has ROLE: no list is empty */
    }
    return rows[s->row < n ? s->row : n - 1u];
}

/** @brief The face SETUP and the boot face go to: METER in the POWER
 *  role, the ANGLE face in the ANGLE role, else the boot face.
 *  @param s the state @return nrf_mode_t */
static uint8_t home(const nrf_t *s)
{
    return s->role == RCNODE_ROLE_POWER ? NRF_METER
           : s->role == RCNODE_ROLE_ANGLE ? NRF_ANGLE : NRF_BOOT;
}

bool nrf_in_setup(const nrf_t *s)
{
    return s != NULL && s->mode >= NRF_LIST;
}

nrf_act_t nrf_tick(nrf_t *s, uint32_t now_ms, bool linked)
{
    if (s == NULL) {
        return NRF_ACT_NONE;
    }
    if (s->msg && now_ms - s->msg_ms >= NAF_MSG_MS) {
        s->msg = false;
    }
    if (s->mode == NRF_BOOT) {
        if (linked || now_ms - s->t_start >= NRF_BOOT_MS) {
            s->mode = home(s);
        }
        return NRF_ACT_NONE;
    }
    /* CALIBRATE waits for the board to be turned: no idle end there. */
    const bool idle = s->mode != NRF_CAL
                      && now_ms - s->t_input >= NRF_IDLE_MS;
    if (nrf_in_setup(s) && (linked || idle)) {
        s->mode = home(s);
        return NRF_ACT_LEAVE;
    }
    return NRF_ACT_NONE;
}

/** @brief A value moved by detents and clamped.  @param v the value
 *  @param n the detents @param max the highest @return the value */
static uint8_t clamp_add(uint8_t v, int32_t n, unsigned max)
{
    int32_t x = (int32_t)v + n;
    x = x < 0 ? 0 : x > (int32_t)max ? (int32_t)max : x;
    return (uint8_t)x;
}

/** @brief SHUNT's step at a value.  @param v µΩ @return µΩ */
static uint16_t shunt_step(uint32_t v)
{
    return v < 200u ? 5u : v < 1000u ? 10u : v < 5000u ? 50u : 100u;
}

/** @brief SHUNT moved by detents: up by the step of the value, down by
 *  the step of the value below.  @param s the state @param n detents */
static void shunt_turn(nrf_t *s, int32_t n)
{
    uint32_t v = s->shunt;
    for (; n > 0 && v < RCNODE_SHUNT_MAX_UOHM; --n) {
        v += shunt_step(v);
    }
    for (; n < 0 && v > RCNODE_SHUNT_MIN_UOHM; ++n) {
        v -= shunt_step(v - 1u);
    }
    v = v < RCNODE_SHUNT_MIN_UOHM ? RCNODE_SHUNT_MIN_UOHM
        : v > RCNODE_SHUNT_MAX_UOHM ? RCNODE_SHUNT_MAX_UOHM : v;
    s->shunt = (uint16_t)v;
}

/** @brief The choices of the row the list's focus is on.  @param s the
 *  state @return their count */
static unsigned pick_count(const nrf_t *s)
{
    switch (row_at(s)) {
    case NRF_ROW_ROLE:  return s->n_roles;
    case NRF_ROW_ADDR:  return ADDR_OPTS;
    case NRF_ROW_RANGE:
    case NRF_ROW_LIGHT: return NST_LIGHT_N;  /* AUTO, FINE, COARSE too */
    case NRF_ROW_AXIS:  return AXIS_OPTS;
    case NRF_ROW_ARC:   return NAF_ARC_N;
    case NRF_ROW_AUTO_OFF:
    case NRF_ROW_DIM:   return TIME_OPTS;
    case NRF_ROW_TURN:  return NST_TURN_N;
    default:            return 0u;
    }
}

/** @brief A value's place in a list of choices.  @param v the value
 *  @param list the choices @param n their count @return the place; 0 for
 *  one not in the list */
static uint8_t place_of(unsigned v, const uint8_t *list, unsigned n)
{
    for (unsigned i = 0u; i < n; ++i) {
        if (list[i] == v) {
            return (uint8_t)i;
        }
    }
    return 0u;
}

/** @brief NAME's set index of a character.  @param c the character
 *  @return the index; SET_END for NUL or one not in the set */
static uint8_t set_of(char c)
{
    const char *p = c != '\0' ? strchr(k_set, c) : NULL;
    return p != NULL ? (uint8_t)(p - k_set + 1) : SET_END;
}

void nrf_turn(nrf_t *s, int32_t n, uint32_t now_ms)
{
    if (s == NULL || n == 0) {
        return;
    }
    s->t_input = now_ms;
    switch (s->mode) {
    case NRF_METER:
    case NRF_EXTREMES:
        if ((n & 1) != 0) {
            s->mode = s->mode == NRF_METER ? NRF_EXTREMES : NRF_METER;
        }
        break;
    case NRF_LIST: {
        uint8_t rows[NRF_ROW_N];
        s->row = clamp_add(s->row, n, nrf_rows(s, rows) - 1u);
        break;
    }
    case NRF_PICK:
        s->pick = clamp_add(s->pick, n, pick_count(s) - 1u);
        break;
    case NRF_SHUNT:
        shunt_turn(s, n);
        break;
    case NRF_NAME: {
        const int32_t m = ((int32_t)s->ch + n % SET_N + SET_N) % SET_N;
        s->ch = (uint8_t)m;
        break;
    }
    case NRF_SCAN:
        s->scan_row = clamp_add(s->scan_row, n,
                                s->scan.n > 0u ? s->scan.n - 1u : 0u);
        break;
    case NRF_LEN:
        s->len = naf_len_turn(s->len, n);
        break;
    default:
        break;
    }
}

/** @brief The choice in force of the focused row as the list's index.
 *  @param s the state @return the index */
static uint8_t pick_now(const nrf_t *s)
{
    switch (row_at(s)) {
    case NRF_ROW_ROLE:
        for (uint8_t i = 0u; i < s->n_roles; ++i) {
            if (s->roles[i] == s->role_edit) {
                return i;
            }
        }
        return 0u;
    case NRF_ROW_ADDR:
        return s->edit.i228 == RCNODE_I228_AUTO
                   ? 0u : (uint8_t)(s->edit.i228 - RCNODE_I228_MIN + 1u);
    case NRF_ROW_RANGE: return s->edit.range;
    case NRF_ROW_LIGHT: return s->edit.light;
    case NRF_ROW_AXIS:  return s->aedit.axis == NAF_AXIS_Y ? 1u : 0u;
    case NRF_ROW_ARC: {
        uint8_t arcs[NAF_ARC_N];
        for (unsigned i = 0u; i < NAF_ARC_N; ++i) {
            arcs[i] = naf_arc_deg(i);
        }
        return place_of(s->aedit.arc_deg, arcs, NAF_ARC_N);
    }
    case NRF_ROW_AUTO_OFF:
        return place_of(s->aedit.auto_off, k_auto_off, TIME_OPTS);
    case NRF_ROW_DIM:   return place_of(s->aedit.dim, k_dim, TIME_OPTS);
    case NRF_ROW_TURN:  return s->edit.turn < NST_TURN_N ? s->edit.turn : 0u;
    default:            return 0u;
    }
}

/** @brief Take the choice list's focus into the edited values.
 *  @param s the state */
static void pick_take(nrf_t *s)
{
    switch (row_at(s)) {
    case NRF_ROW_ROLE:
        s->role_edit = s->roles[s->pick];
        break;
    case NRF_ROW_ADDR:
        s->edit.i228 = s->pick == 0u ? RCNODE_I228_AUTO
                       : (uint8_t)(RCNODE_I228_MIN + s->pick - 1u);
        break;
    case NRF_ROW_RANGE:
        s->edit.range = s->pick;
        break;
    case NRF_ROW_LIGHT:
        s->edit.light = s->pick;
        break;
    case NRF_ROW_AXIS:
        s->aedit.axis = s->pick != 0u ? NAF_AXIS_Y : NAF_AXIS_X;
        break;
    case NRF_ROW_ARC:
        s->aedit.arc_deg = naf_arc_deg(s->pick);
        break;
    case NRF_ROW_AUTO_OFF:
        s->aedit.auto_off = k_auto_off[s->pick < TIME_OPTS ? s->pick : 0u];
        break;
    case NRF_ROW_DIM:
        s->aedit.dim = k_dim[s->pick < TIME_OPTS ? s->pick : 0u];
        break;
    case NRF_ROW_TURN:
        s->edit.turn = s->pick < NST_TURN_N ? s->pick : NST_TURN_NONE;
        break;
    default:
        break;
    }
}

/** @brief NAME's character at its place: the text's, END past its end.
 *  @param s the state */
static void name_char(nrf_t *s)
{
    s->ch = s->cur < strlen(s->name) ? set_of(s->name[s->cur]) : SET_END;
}

/** @brief NAME ends at its place: the spaces at either end dropped, the
 *  name taken when the node's rule takes it.  @param s the state */
static void name_end(nrf_t *s)
{
    char t[RCNODE_UNAME_MAX + 1u];
    size_t a = 0u;
    size_t b = s->cur;
    while (a < b && s->name[a] == ' ') {
        ++a;
    }
    while (b > a && s->name[b - 1u] == ' ') {
        --b;
    }
    memcpy(t, s->name + a, b - a);
    t[b - a] = '\0';
    if (rcnode_uname_ok(t)) {
        memcpy(s->edit.name, t, sizeof t);
    }
    s->mode = NRF_LIST;
}

/** @brief A PRESS on NAME.  @param s the state */
static void name_press(nrf_t *s)
{
    if (s->ch == SET_END) {
        name_end(s);
        return;
    }
    const size_t len = strlen(s->name);
    s->name[s->cur] = k_set[s->ch - 1u];
    if (s->cur >= len) {
        s->name[s->cur + 1u] = '\0';
    }
    ++s->cur;
    if (s->cur >= RCNODE_UNAME_MAX) {
        name_end(s);
        return;
    }
    name_char(s);
}

/** @brief A PRESS on the list: the focused row opens or acts.
 *  @param s the state @return what the caller does */
static nrf_act_t list_press(nrf_t *s)
{
    switch (row_at(s)) {
    case NRF_ROW_NAME:
        memcpy(s->name, s->edit.name, sizeof s->name);
        s->cur = 0u;
        name_char(s);
        s->mode = NRF_NAME;
        return NRF_ACT_NONE;
    case NRF_ROW_SHUNT:
        s->shunt = s->edit.shunt;
        s->mode = NRF_SHUNT;
        return NRF_ACT_NONE;
    case NRF_ROW_SCAN:
        s->scan_row = 0u;
        s->mode = NRF_SCAN;
        return NRF_ACT_SCAN;
    case NRF_ROW_LEN:
        s->len = s->aedit.len_mm;
        s->mode = NRF_LEN;
        return NRF_ACT_NONE;
    case NRF_ROW_CAL:
        memset(&s->cal, 0, sizeof s->cal);
        s->mode = NRF_CAL;
        return NRF_ACT_CAL;
    case NRF_ROW_SAVE:
        s->vals = s->edit;
        s->aset = s->aedit;
        s->mode = home(s);
        return NRF_ACT_SAVE;
    default:
        if (pick_count(s) > 0u) {
            s->pick = pick_now(s);
            s->mode = NRF_PICK;
        }
        return NRF_ACT_NONE;
    }
}

/** @brief A PRESS on CALIBRATE: on a face taken the next face, after the
 *  sixth the solve; on the result back to the list.  @param s the state
 *  @return what the caller does */
static nrf_act_t cal_press(nrf_t *s)
{
    if (s->cal.done) {
        s->mode = NRF_LIST;
        return NRF_ACT_NONE;
    }
    if (!s->cal.taken) {
        return NRF_ACT_NONE;
    }
    if (s->cal.step + 1u >= NAF_CAL_STEPS) {
        return NRF_ACT_CAL_SOLVE;
    }
    ++s->cal.step;
    s->cal.taken = false;
    return NRF_ACT_CAL;
}

nrf_act_t nrf_press(nrf_t *s, uint32_t now_ms, bool linked)
{
    if (s == NULL) {
        return NRF_ACT_NONE;
    }
    s->t_input = now_ms;
    switch (s->mode) {
    case NRF_BOOT:
    case NRF_ANGLE:
        if (!linked) {
            s->edit = s->vals;
            s->aedit = s->aset;
            s->role_edit = s->role;
            s->row = 0u;
            s->mode = NRF_LIST;
        }
        return NRF_ACT_NONE;
    case NRF_LEN:
        s->aedit.len_mm = s->len;
        s->mode = NRF_LIST;
        return NRF_ACT_NONE;
    case NRF_CAL:
        return cal_press(s);
    case NRF_EXTREMES:
        return NRF_ACT_RESET;
    case NRF_LIST:
        return list_press(s);
    case NRF_PICK:
        pick_take(s);
        s->mode = NRF_LIST;
        return NRF_ACT_NONE;
    case NRF_SHUNT:
        s->edit.shunt = s->shunt;
        s->mode = NRF_LIST;
        return NRF_ACT_NONE;
    case NRF_NAME:
        name_press(s);
        return NRF_ACT_NONE;
    case NRF_SCAN:
        return NRF_ACT_SCAN;
    default:
        return NRF_ACT_NONE;
    }
}

nrf_act_t nrf_hold(nrf_t *s, uint32_t now_ms)
{
    if (s == NULL) {
        return NRF_ACT_NONE;
    }
    s->t_input = now_ms;
    if (s->mode == NRF_ANGLE) {
        return NRF_ACT_ZERO;
    }
    if (s->mode == NRF_LIST) {
        s->mode = home(s);
        return NRF_ACT_LEAVE;
    }
    const bool cal = s->mode == NRF_CAL;
    if (s->mode > NRF_LIST) {
        s->mode = NRF_LIST;
    }
    return cal ? NRF_ACT_CAL_END : NRF_ACT_NONE;
}

void nrf_scan_done(nrf_t *s, const nscan_t *r)
{
    if (s != NULL && r != NULL) {
        s->scan = *r;
        s->scan_row = 0u;
    }
}

void nrf_scan_line(const nrf_t *s, const nscan_t *r, uint8_t addr, char *buf,
                   size_t n)
{
    const char *part = nscan_part(s->parts, s->n_parts, addr);
    if (part == NULL && nscan_is_ina228(r, addr)) {
        part = "INA228";
    } else if (part == NULL && nscan_is_tmp1075(r, addr)) {
        part = "TMP1075";
    }
    if (part != NULL) {
        snprintf(buf, n, "0x%02X %s", (unsigned)addr, part);
    } else {
        snprintf(buf, n, "0x%02X", (unsigned)addr);
    }
}

/* ------------------------------------------------------------ scenes */

/**
 * @brief Set a body block.
 * @param b     the block
 * @param text  the text
 * @param y     its middle row on the M5's 240 rows
 * @param font  DIAL_FONT_*
 * @param color ui_color_id_t
 * @param kind  DIAL_B_*
 */
static void block(dial_block_t *b, const char *text, int y, uint8_t font,
                  uint8_t color, uint8_t kind)
{
    dk_text_copy(b->text, sizeof b->text, text);
    b->y = (int16_t)y;
    b->font = font;
    b->color = color;
    b->lines = 1u;
    b->kind = kind;
}

/** @brief Set the two hints, the second in TEXT_FAINT.  @param s the
 *  scene @param a the first, NULL keeps it @param b the second, NULL
 *  keeps it @param color ui_color_id_t of the first */
static void hints(dial_scene_t *s, const char *a, const char *b,
                  uint8_t color)
{
    if (a != NULL) {
        block(&s->hint[0], a, 183, DIAL_FONT_FINE, color, DIAL_B_TEXT);
    }
    if (b != NULL) {
        block(&s->hint[1], b, 197, DIAL_FONT_FINE, UI_C_TEXT_FAINT,
              DIAL_B_TEXT);
    }
    s->hint[0].color = color;
}

/** @brief An arc's end for a share, 0 at or below 0.  @param num the part
 *  @param den the whole @return the end angle */
static uint32_t end_of(int64_t num, int64_t den)
{
    if (num <= 0 || den <= 0) {
        return 0u;
    }
    return gfx_ring_end((uint64_t)num, (uint64_t)den);
}

void nrf_title(const nrf_t *s, const nrf_live_t *l, char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return;
    }
    buf[0] = '\0';
    if (s == NULL || l == NULL) {
        return;
    }
    const char *word = role_word(l->lang, s->role);
    const size_t k = l->ble_name != NULL ? strlen(l->ble_name) : 0u;
    if (s->vals.name[0] != '\0') {
        snprintf(buf, n, "%s", s->vals.name);
    } else if (k >= 4u) {
        snprintf(buf, n, "%s-%s", word, l->ble_name + k - 4u);
    } else {
        snprintf(buf, n, "%s", word);
    }
}

/** @brief The title: the NAME, else the role's word and the BLE name's
 *  last 4 characters.  @param s the scene @param st the state
 *  @param l the readings */
static void title_of(dial_scene_t *s, const nrf_t *st, const nrf_live_t *l)
{
    char t[32];
    nrf_title(st, l, t, sizeof t);
    s->has_title = true;
    dk_text_copy(s->title, sizeof s->title, t);
}

/** @brief The ANGLE face's title: the node's title and the axis's tag,
 *  "ANGLE-3A10 X", the title cut so the tag stays.  @param s the scene
 *  @param st the state @param l the readings */
static void angle_title(dial_scene_t *s, const nrf_t *st,
                        const nrf_live_t *l)
{
    char t[32];
    char u[DK_TITLE_MAX + 1u];
    nrf_title(st, l, t, sizeof t);
    /* The title cut to leave room for " X". */
    snprintf(u, sizeof u, "%.*s %c", (int)(DK_TITLE_MAX - 2u), t,
             st->aset.axis == NAF_AXIS_Y ? 'Y' : 'X');
    s->has_title = true;
    dk_text_copy(s->title, sizeof s->title, u);
}

/** @brief The pill, the link bars and the battery.  @param s the scene
 *  @param l the readings */
static void furniture(dial_scene_t *s, const nrf_live_t *l)
{
    s->pill = DIAL_PILL_WORD;
    dk_text_copy(s->pill_text, sizeof s->pill_text,
                 tx(l->lang, l->linked ? TX_PANEL : TX_LOCAL));
    s->bars = 0u;
    if (l->linked && l->rssi_ok) {
        s->bars = l->rssi >= RSSI_4 ? 4u : l->rssi >= RSSI_3 ? 3u
                  : l->rssi >= RSSI_2 ? 2u : 1u;
    }
    s->bars_color = UI_C_OK;
    s->batt_known = l->batt_mv >= BATT_NONE_MV;
    s->usb = !s->batt_known;
    if (s->batt_known) {
        const int pct = ((int)l->batt_mv - BATT_EMPTY_MV) * 100
                        / (BATT_FULL_MV - BATT_EMPTY_MV);
        s->batt_pct = (uint8_t)(pct < 0 ? 0 : pct > 100 ? 100 : pct);
    }
}

/** @brief The boot face.  @param s the scene @param st the state
 *  @param l the readings @param now_ms the clock */
static void boot(dial_scene_t *s, const nrf_t *st, const nrf_live_t *l,
                 uint32_t now_ms)
{
    char b[DIAL_TXT];
    const uint32_t gone = now_ms - st->t_start;
    /* The time left in steps of 100ms, rounded up: the ring moves 10
     * times a second, not at every draw. */
    const uint32_t left = gone < NRF_BOOT_MS
                              ? (NRF_BOOT_MS - gone + 99u) / 100u * 100u
                              : 0u;
    s->face = DIAL_FACE_OTHER;
    s->has_title = true;
    dk_text_copy(s->title, sizeof s->title, "rcbench");
    block(&s->block[0], l->board != NULL ? l->board : "", 86,
          DIAL_FONT_FINE, UI_C_TEXT_DIM, DIAL_B_TEXT);
    block(&s->block[1], role_word(l->lang, st->role), 106, DIAL_FONT_BIG,
          UI_C_TEXT, DIAL_B_TEXT);
    block(&s->block[2], l->ble_name != NULL ? l->ble_name : "", 128,
          DIAL_FONT_SMALL, UI_C_ACCENT, DIAL_B_TEXT);
    b[0] = '\0';
    if (l->version != NULL && l->version[0] != '\0') {
        snprintf(b, sizeof b, "v%s", l->version);
    }
    block(&s->block[3], b, 144, DIAL_FONT_FINE, UI_C_TEXT_DIM, DIAL_B_TEXT);
    block(&s->block[4], "JuWi made", 160, DIAL_FONT_FINE, UI_C_TEXT_FAINT,
          DIAL_B_TEXT);
    b[0] = '\0';
    if (left > 0u) {
        snprintf(b, sizeof b, "%lus", (unsigned long)((left + 999u) / 1000u));
        s->ring[0].used = true;
        s->ring[0].color = UI_C_ACCENT;
        s->ring[0].end = end_of(left, NRF_BOOT_MS);
    }
    hints(s, l->linked ? "" : tx(l->lang, TX_PRESS_SETUP), b, UI_C_ACCENT);
}

/** @brief A row's name.  @param lang RCNODE_LANG_* @param row nrf_row_t
 *  @return the name */
static const char *row_name(uint8_t lang, uint8_t row)
{
    switch (row) {
    case NRF_ROW_ROLE:  return tx(lang, TX_ROLE);
    case NRF_ROW_NAME:  return ns_text(lang, NS_TX_NAME);
    case NRF_ROW_ADDR:  return ns_text(lang, NS_TX_ADDR);
    case NRF_ROW_SHUNT: return ns_text(lang, NS_TX_SHUNT);
    case NRF_ROW_RANGE: return ns_text(lang, NS_TX_INA_RANGE);
    case NRF_ROW_LIGHT: return ns_text(lang, NS_TX_LIGHT);
    case NRF_ROW_SCAN:  return ns_text(lang, NS_TX_SCAN);
    case NRF_ROW_AXIS:  return naf_row_axis(lang);
    case NRF_ROW_LEN:   return naf_row_len(lang);
    case NRF_ROW_ARC:   return naf_row_arc(lang);
    case NRF_ROW_AUTO_OFF: return naf_row_auto_off(lang);
    case NRF_ROW_DIM:   return naf_row_dim(lang);
    case NRF_ROW_TURN:  return naf_row_turn(lang);
    case NRF_ROW_CAL:   return naf_row_cal(lang);
    default:            return ns_text(lang, NS_TX_SAVE);
    }
}

/** @brief A choice's label.  @param st the state @param lang
 *  RCNODE_LANG_* @param i the choice @param buf a buffer for the address
 *  @param n its size @return the label */
static const char *pick_label(const nrf_t *st, uint8_t lang, unsigned i,
                              char *buf, size_t n)
{
    static const int k_range[3] = { NS_TX_AUTO, NS_TX_FINE, NS_TX_COARSE };
    static const int k_light[NST_LIGHT_N] = { NS_TX_OFF, NS_TX_POWER,
                                              NS_TX_TEMP };
    switch (row_at(st)) {
    case NRF_ROW_ROLE:
        return role_word(lang, st->roles[i]);
    case NRF_ROW_ADDR:
        if (i == 0u) {
            return ns_text(lang, NS_TX_AUTO);
        }
        snprintf(buf, n, "0x%02X", (unsigned)(RCNODE_I228_MIN + i - 1u));
        return buf;
    case NRF_ROW_RANGE:
        return ns_text(lang, k_range[i]);
    case NRF_ROW_AXIS:
        naf_value(lang, 'a', i != 0u ? NAF_AXIS_Y : NAF_AXIS_X, buf, n);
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
    case NRF_ROW_TURN:
        naf_value(lang, 't', i, buf, n);
        return buf;
    default:
        return ns_text(lang, k_light[i]);
    }
}

/** @brief The focused row's value as the list shows it.  @param st the
 *  state @param l the readings @param buf the text @param n its size */
static void row_value(const nrf_t *st, const nrf_live_t *l, char *buf,
                      size_t n)
{
    char a[16];
    const uint8_t lang = l->lang;
    const uint8_t row = row_at(st);
    buf[0] = '\0';
    if (row == NRF_ROW_LEN) {
        naf_value(lang, 'l', st->aedit.len_mm, buf, n);
    } else if (row == NRF_ROW_CAL) {
        naf_value(lang, 'c', l->ang.cal ? 1u : 0u, buf, n);
    } else if (row == NRF_ROW_NAME) {
        snprintf(buf, n, "%s", st->edit.name[0] != '\0'
                 ? st->edit.name : ns_text(lang, NS_TX_NONE));
    } else if (row == NRF_ROW_SHUNT) {
        snprintf(buf, n, "%uu\xCE\xA9", (unsigned)st->edit.shunt);
    } else if (row == NRF_ROW_SCAN) {
        if (st->scan.done) {
            snprintf(buf, n, ns_text(lang, NS_TX_FOUND),
                     (unsigned)st->scan.n);
        }
    } else if (row != NRF_ROW_SAVE) {
        snprintf(buf, n, "%s", pick_label(st, lang, pick_now(st), a,
                                          sizeof a));
    }
}

/** @brief SETUP's list.  @param s the scene @param st the state
 *  @param l the readings */
static void setup_list(dial_scene_t *s, const nrf_t *st, const nrf_live_t *l)
{
    const uint8_t lang = l->lang;
    uint8_t rows[NRF_ROW_N];
    char v[DIAL_TXT];
    const unsigned n = nrf_rows(st, rows);
    const unsigned i = st->row < n ? st->row : n - 1u;
    const dial_list_t list = {
        { i > 0u ? row_name(lang, rows[i - 1u]) : NULL,
          row_name(lang, rows[i]),
          i + 1u < n ? row_name(lang, rows[i + 1u]) : NULL },
        i, n,
    };
    dial_scene_list(s, dk(lang), &list);
    row_value(st, l, v, sizeof v);
    block(&s->block[3], v, 166, DIAL_FONT_SMALL, UI_C_ACCENT, DIAL_B_TEXT);
}

/** @brief A row's choice list.  @param s the scene @param st the state
 *  @param lang RCNODE_LANG_* */
static void setup_pick(dial_scene_t *s, const nrf_t *st, uint8_t lang)
{
    char a[3][16];
    const unsigned n = pick_count(st);
    const unsigned i = st->pick;
    const dial_list_t l = {
        { i > 0u ? pick_label(st, lang, i - 1u, a[0], sizeof a[0]) : NULL,
          pick_label(st, lang, i, a[1], sizeof a[1]),
          i + 1u < n ? pick_label(st, lang, i + 1u, a[2], sizeof a[2])
                     : NULL },
        i, n,
    };
    dial_scene_list(s, dk(lang), &l);
    hints(s, dial_text(dk(lang), DIAL_PRESS_SET),
          dial_text(dk(lang), DIAL_HOLD_BACK), UI_C_TEXT_FAINT);
}

/** @brief SHUNT's value face.  @param s the scene @param st the state
 *  @param lang RCNODE_LANG_* */
static void setup_shunt(dial_scene_t *s, const nrf_t *st, uint8_t lang)
{
    const dial_value_t v = {
        .have = true,
        .value = st->shunt,
        .min = RCNODE_SHUNT_MIN_UOHM,
        .max = RCNODE_SHUNT_MAX_UOHM,
        .step = shunt_step(st->shunt),
        .was = st->edit.shunt,
        .decimals = 0u,
        .unit = "u\xCE\xA9",
        .limit = st->shunt <= RCNODE_SHUNT_MIN_UOHM
                 || st->shunt >= RCNODE_SHUNT_MAX_UOHM,
        .set = false,
    };
    dial_scene_value(s, dk(lang), &v);
}

/** @brief NAME's face: the name so far, the character, the place.
 *  @param s the scene @param st the state @param lang RCNODE_LANG_* */
static void setup_name(dial_scene_t *s, const nrf_t *st, uint8_t lang)
{
    char b[DIAL_TXT];
    s->face = DIAL_FACE_VALUE;
    snprintf(b, sizeof b, "%.*s_", (int)st->cur, st->name);
    block(&s->block[0], b, 90, DIAL_FONT_SMALL, UI_C_TEXT, DIAL_B_TEXT);
    if (st->ch == SET_END) {
        snprintf(b, sizeof b, "%s", tx(lang, TX_END));
    } else if (k_set[st->ch - 1u] == ' ') {
        snprintf(b, sizeof b, "%s", tx(lang, TX_SPACE));
    } else {
        snprintf(b, sizeof b, "%c", k_set[st->ch - 1u]);
    }
    block(&s->block[1], b, 120, DIAL_FONT_BIG, UI_C_TEXT, DIAL_B_FOCUS);
    snprintf(b, sizeof b, "%u / %u", (unsigned)st->cur + 1u,
             (unsigned)RCNODE_UNAME_MAX);
    block(&s->block[2], b, 152, DIAL_FONT_SMALL, UI_C_TEXT_DIM, DIAL_B_TEXT);
    hints(s, tx(lang, st->ch == SET_END ? TX_DONE : TX_NEXT),
          dial_text(dk(lang), DIAL_HOLD_CANCEL), UI_C_TEXT_FAINT);
}

/** @brief I2C SCAN's answers.  @param s the scene @param st the state
 *  @param lang RCNODE_LANG_* */
static void setup_scan(dial_scene_t *s, const nrf_t *st, uint8_t lang)
{
    char a[3][24];
    char v[DIAL_TXT];
    const unsigned n = st->scan.n;
    const unsigned i = st->scan_row;
    dial_list_t l = { { NULL, ns_text(lang, NS_TX_NONE), NULL }, 0u, 0u };
    for (int k = 0; k < 3 && n > 0u; ++k) {
        const unsigned at = i + (unsigned)k;
        if (at >= 1u && at <= n) {
            nrf_scan_line(st, &st->scan, nscan_at(&st->scan, at - 1u, false),
                          a[k], sizeof a[k]);
            l.row[k] = a[k];
        }
    }
    if (n > 0u) {
        l.index = i;
        l.count = n;
        snprintf(v, sizeof v, ns_text(lang, NS_TX_FOUND), n);
    } else {
        snprintf(v, sizeof v, "%s", ns_text(lang, NS_TX_NO_ANSWER));
    }
    dial_scene_list(s, dk(lang), &l);
    block(&s->block[3], v, 166, DIAL_FONT_SMALL, UI_C_TEXT_DIM, DIAL_B_TEXT);
    hints(s, tx(lang, TX_AGAIN), dial_text(dk(lang), DIAL_HOLD_BACK),
          UI_C_TEXT_FAINT);
}

/** @brief A SETUP face's title: the row's name when the tag holds it,
 *  else SETUP.  @param s the scene @param st the state @param lang
 *  RCNODE_LANG_* */
static void setup_title(dial_scene_t *s, const nrf_t *st, uint8_t lang)
{
    const char *t = ns_text(lang, NS_TX_SETUP);
    if (st->mode != NRF_LIST) {
        const char *r = row_name(lang, row_at(st));
        t = strlen(r) <= DK_TITLE_MAX ? r : t;
    }
    s->has_title = true;
    dk_text_copy(s->title, sizeof s->title, t);
}

void nrf_scene(const nrf_t *s, const nrf_live_t *l, uint32_t now_ms,
               dial_scene_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof *out);
    if (s == NULL || l == NULL) {
        return;
    }
    out->lang = dk(l->lang);
    furniture(out, l);
    switch (s->mode) {
    case NRF_BOOT:
        boot(out, s, l, now_ms);
        return;
    case NRF_METER:
        title_of(out, s, l);
        nrf_meter(out, l);
        return;
    case NRF_EXTREMES:
        title_of(out, s, l);
        nrf_extremes(out, l);
        return;
    case NRF_ANGLE: {
        const naf_face_t f = {
            .axis = s->aset.axis, .arc_deg = s->aset.arc_deg,
            .linked = l->linked, .hold_ms = l->hold_ms, .msg = s->msg,
            .zero = s->zero, .batt_mv = l->batt_mv,
        };
        angle_title(out, s, l);
        naf_angle(out, l->lang, &f, &l->ang);
        naf_hold_ring(out, l->hold_ms);
        return;
    }
    case NRF_CAL:
        naf_cal(out, l->lang, &s->cal, &l->ang);
        naf_hold_ring(out, l->hold_ms);
        return;
    case NRF_LEN:
        naf_len_face(out, l->lang, s->len, s->aedit.len_mm);
        break;
    case NRF_LIST:
        setup_list(out, s, l);
        break;
    case NRF_PICK:
        setup_pick(out, s, l->lang);
        break;
    case NRF_SHUNT:
        setup_shunt(out, s, l->lang);
        break;
    case NRF_NAME:
        setup_name(out, s, l->lang);
        break;
    default:
        setup_scan(out, s, l->lang);
        break;
    }
    setup_title(out, s, l->lang);
    naf_hold_ring(out, l->hold_ms);
}

void nrf_scene_power(dial_scene_t *out, const nrf_t *s, const nrf_live_t *l,
                     const ncore_latch_out_t *o, uint32_t now_ms)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof *out);
    if (s == NULL || l == NULL || o == NULL) {
        return;
    }
    char t[32];
    out->lang = dk(l->lang);
    furniture(out, l);
    nrf_title(s, l, t, sizeof t);
    naf_power(out, l->lang, o, t, l->batt_mv, now_ms);
}

void nrf_scene_update(dial_scene_t *out, uint8_t lang,
                      const dial_face_view_t *v)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof *out);
    if (v == NULL) {
        return;
    }
    dial_scene_update(out, dk(lang), v);
    if (v->upd == DIAL_UPD_ASK) {
        dk_text_copy(out->block[1].text, sizeof out->block[1].text,
                     tx(lang, TX_UPD_HOLD));
        hints(out, tx(lang, TX_UPD_WAIT), NULL, UI_C_WARN);
    } else if (v->upd == DIAL_UPD_SEND) {
        dk_text_copy(out->block[2].text, sizeof out->block[2].text,
                     tx(lang, TX_UPD_KEEP));
    }
}
