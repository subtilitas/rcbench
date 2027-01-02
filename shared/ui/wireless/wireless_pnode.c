/**
 * @file
 * @brief SETUP > WIRELESS' POWER NODE entry: its custom rows, its state
 *        word and its commands.  See wireless_pane.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "wireless_pane.h"
#include "wireless_pane_test.h"

#include <stdio.h>
#include <string.h>

#include "ina228_board.h"
#include "settings.h"
#include "settings_screen.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "node_cfg_link.h"
#include "ui_textkey.h"
#include "ui_theme.h"
#include "wireless_node.h"
#include "wl_search.h"

_Static_assert(UI_TEXTKEY_NODE_MAX == RCNODE_UNAME_MAX,
               "the name keyboard types a node's whole name");

/** @brief The node as the panel last read it. */
static pnode_view_t s_node;
/** @brief The entry's texts on the band. */
static const wln_kind_t k_kind = {
    .scan_armed = TX_PNODE_SCAN_ARMED,
    .scan_off = TX_PNODE_SCAN_OFF,
    .cfg_none = TX_PNODE_CFG_NONE,
};
/** @brief The entry's frame: its queue and the frame's part of s_node. */
static wln_t s_f = { .k = &k_kind, .v = &s_node.rv };
/** @brief The INA228 ADDRESS last asked for, until the node echoes it. */
static uint8_t     s_addr_asked;
/** @brief s_addr_asked waits for its echo. */
static bool        s_addr_ask;
/** @brief The NODE RANGE last asked for, until the node echoes it. */
static uint8_t     s_range_asked;
/** @brief s_range_asked waits for its echo. */
static bool        s_range_ask;

/** @brief The board values last asked for, until the node echoes them. */
typedef struct {
    bool     on;       /**< they wait for their echo */
    uint16_t factor;   /**< the voltage factor, 0.001 steps */
    bool     reversed; /**< the direction */
    uint16_t uohm;     /**< the shunt a board's pick wrote, 0 none */
} front_ask_t;
/** @brief The request in flight. */
static front_ask_t s_front_ask;

bool wireless_pane_take_pnode(pnode_cmd_t *out)
{
    return wln_take(&s_f, out);
}

const pnode_view_t *wireless_pane_pnode(void)
{
    return &s_node;
}

/** @brief Two views alike, field by field: the struct has padding, so a
 *         byte compare could see a change where none is.
 *  @param a One. @param b The other.
 *  @return true when every field matches. */
static bool view_same(const pnode_view_t *a, const pnode_view_t *b)
{
    return rnode_view_same(&a->rv, &b->rv, true)
        && a->proto == b->proto
        && a->have_status == b->have_status && a->bat_low == b->bat_low
        && a->bat_none == b->bat_none && a->bat_err == b->bat_err
        && a->vbat_mv == b->vbat_mv
        && a->have_info == b->have_info && a->i228_addr == b->i228_addr
        && a->shunt_uohm == b->shunt_uohm && a->fs_ma == b->fs_ma
        && a->shunt_refused == b->shunt_refused
        && a->i228_set == b->i228_set && a->addr_unread == b->addr_unread
        && a->shunt_unread == b->shunt_unread
        && a->range_known == b->range_known && a->range_set == b->range_set
        && a->front_known == b->front_known && a->front_old == b->front_old
        && a->factor == b->factor && a->reversed == b->reversed
        && a->adopt_seq == b->adopt_seq;
}

void wireless_pane_set_pnode(const pnode_view_t *v)
{
    pnode_view_t next;
    if (v != NULL) {
        memcpy(&next, v, sizeof(next));
    } else {
        memset(&next, 0, sizeof(next));
    }
    if (view_same(&next, &s_node)) {
        wln_role_follow(&s_f);
        return;
    }
    const bool shunt_no = v != NULL
                          && next.shunt_refused != s_node.shunt_refused;
    const bool cfg_no = v != NULL && next.cfg_refused != s_node.cfg_refused;
    const bool req_no = v != NULL && next.cfg_req_no != s_node.cfg_req_no;
    const bool dropped = v != NULL && next.cfg_dropped != s_node.cfg_dropped;
    /* AUTO in the CONFIG of an address not readable is no echo of AUTO. */
    const bool echo = next.i228_set == s_addr_asked && !next.addr_unread;
    if (v == NULL || !next.have_cfg || echo
        || next.i228_set != s_node.i228_set || cfg_no || req_no || dropped) {
        s_addr_ask = false;     /* the node's echo or answer, a refusal, a
                                   drop, or no link: steps go from CONFIG */
    }
    if (v == NULL || !next.range_known || next.range_set == s_range_asked
        || next.range_set != s_node.range_set || cfg_no || req_no || dropped) {
        s_range_ask = false;
    }
    const bool front_echo = next.factor == s_front_ask.factor
                            && next.reversed == s_front_ask.reversed
                            && (s_front_ask.uohm == 0u
                                || next.shunt_uohm == s_front_ask.uohm
                                || settings_get_int(SET_PNODE_UOHM)
                                       != (int)s_front_ask.uohm);
    if (v == NULL || !next.front_known || front_echo || cfg_no || req_no
        || dropped || shunt_no) {
        s_front_ask.on = false;
    }
    const rnode_view_t was = s_node.rv;
    s_node = next;
    settings_screen_invalidate();
    wln_alerts(&s_f, &was, v != NULL,
               shunt_no ? TR(PNODE_SHUNT_REFUSED) : NULL, s_node.have_info);
    wln_role_follow(&s_f);
}

/* ---------------------------------------------------------- SCAN FOR NODE */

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

/* ------------------------------------------------------------- BOUND NODE */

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
    (void)wireless_pane_pnode_word(&s_node, out->word, sizeof(out->word),
                                   &out->word_ink);
}

/** @brief SEARCH's bind of found node @p i, queued for the controller.
 *  @param i Its row. */
static void search_bind(uint8_t i)
{
    (void)wln_push(&s_f, PNODE_CMD_BIND, i);
}

/** @brief SEARCH's UNBIND of the bound node, queued for the controller. */
static void search_unbind(void)
{
    (void)wln_push(&s_f, PNODE_CMD_UNBIND, 0u);
}

/** @brief The node's entry as SEARCH asks it. */
static const wls_device_t k_search = {
    .entry = WL_ENTRY_PNODE,
    .kind = TX_PNODE_ENTRY,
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
const ui_setlist_custom_t wireless_pane_pnode_scan_row = {
    .label = TX_PNODE_ROW_SCAN,
    .help = TX_PNODE_ROW_SCAN_HELP,
    .value_text = scan_value,
    .tap = scan_open,
};

/** @brief BOUND NODE: the bound node; a tap opens SEARCH on the last
 *         scan's list. */
const ui_setlist_custom_t wireless_pane_pnode_bind_row = {
    .label = TX_PNODE_ROW_BIND,
    .help = TX_PNODE_ROW_BIND_HELP,
    .value_text = bind_value,
    .tap = bind_open,
};

/* ----------------------------------------------------------- NODE BATTERY */

/** @brief NODE BATTERY's value: the cell from the last STATUS, LOW under
 *         3.5V, NO CELL on USB alone, READ FAILED, or NOT LINKED.
 *  @param out The text. @param n Its size. */
static void bat_value(char *out, size_t n)
{
    const unsigned mv = s_node.vbat_mv;
    if (!s_node.have_status) {
        snprintf(out, n, "%s", TR(PNODE_BAT_UNKNOWN));
    } else if (s_node.bat_err) {
        snprintf(out, n, "%s", TR(PNODE_BAT_ERR));
    } else if (s_node.bat_none) {
        snprintf(out, n, "%s", TR(PNODE_BAT_NONE));
    } else if (s_node.bat_low) {
        snprintf(out, n, TR(PNODE_BAT_LOW), mv / 1000u, (mv % 1000u) / 10u);
    } else {
        snprintf(out, n, TR(PNODE_BAT_V), mv / 1000u, (mv % 1000u) / 10u);
    }
}

/** @brief NODE BATTERY: the node's cell, read only. */
const ui_setlist_custom_t wireless_pane_pnode_bat_row = {
    .label = TX_PNODE_ROW_BAT,
    .help = TX_PNODE_ROW_BAT_HELP,
    .value_text = bat_value,
};

/* ------------------------------------------------------------ NODE INA228 */

/** @brief Whether the node names a voltage factor it cannot read.
 *  @return true while it does. */
static bool front_unread(void)
{
    return s_node.front_known && s_node.factor == RCNODE_FACTOR_NONE;
}

/** @brief NODE INA228's value: "0x40, 125uΩ 1310A" from INFO, the
 *         address, the shunt and the full scale of INFO's ADCRANGE over it
 *         in whole A rounded down; NOT FOUND when the node names no
 *         address, NOT LINKED before INFO; the address or the shunt named as
 *         not readable, NOT READABLE for both, and a voltage factor that is
 *         not before either.
 *  @param out The text. @param n Its size. */
static void i228_value(char *out, size_t n)
{
    if (!s_node.have_info) {
        snprintf(out, n, "%s", TR(PNODE_BAT_UNKNOWN));
    } else if (front_unread()) {
        snprintf(out, n, "%s", TR(PNODE_I228_NO_FACTOR));
    } else if (s_node.shunt_unread || s_node.addr_unread) {
        /* INFO names the default the node measures with, or the part that
         * AUTO finds: no setting of the node. */
        snprintf(out, n, "%s", !s_node.addr_unread    ? TR(PNODE_I228_NO_SHUNT)
                               : !s_node.shunt_unread ? TR(PNODE_I228_NO_ADDR)
                                                      : TR(PNODE_I228_UNREAD));
    } else if (s_node.i228_addr == 0u) {
        snprintf(out, n, "%s", TR(PNODE_I228_NONE));
    } else {
        snprintf(out, n, TR(PNODE_I228_AT), (unsigned)s_node.i228_addr,
                 (unsigned)s_node.shunt_uohm,
                 (unsigned)(s_node.fs_ma / 1000u));
    }
}

/** @brief NODE INA228: the node's part and shunt, read only. */
const ui_setlist_custom_t wireless_pane_pnode_i228_row = {
    .label = TX_PNODE_ROW_I228,
    .help = TX_PNODE_ROW_I228_HELP,
    .value_text = i228_value,
};

/* ------------------------------------------------- NODE NAME, ADDRESS */

/**
 * @brief Whether a node setting may change now (wln_cfg_may()).
 * @return true while SAFE with the node's settings known.
 */
static bool cfg_may(void)
{
    return wln_cfg_may(&s_f, s_node.have_info);
}

/** @brief The rows' lock line while ARMED.  @return Why, or NULL. */
static const char *cfg_locked(void)
{
    return wln_locked();
}

/** @brief A value of the node's settings before they are known
 *         (wln_cfg_unknown()).
 *  @param out The text. @param n Its size. */
static void cfg_unknown(char *out, size_t n)
{
    wln_cfg_unknown(s_node.have_info, out, n);
}

/** @brief NODE NAME's value: the node's name.
 *  @param out The text. @param n Its size. */
static void name_value(char *out, size_t n)
{
    wln_name_value(&s_f, s_node.have_info, out, n);
}

/** @brief The keyboard's OK: the name to the node.  @param name It. */
static void name_typed(const char *name)
{
    wln_name_typed(&s_f, s_node.have_info, name);
}

/** @brief NODE NAME tapped: the keyboard on the node's own name, empty
 *         while it has none. */
static void name_tap(void)
{
    wln_name_tap(&s_f, s_node.have_info, name_typed);
}

/** @brief NODE NAME: the node's own name, kept on the node; a tap types
 *         it while SAFE. */
const ui_setlist_custom_t wireless_pane_pnode_name_row = {
    .label = TX_PNODE_ROW_NAME,
    .help = TX_PNODE_ROW_NAME_HELP,
    .value_text = name_value,
    .tap = name_tap,
    .locked = cfg_locked,
};

/** @brief INA228 ADDRESS's value: AUTO or the fixed address.
 *  @param out The text. @param n Its size. */
static void addr_value(char *out, size_t n)
{
    if (!s_node.have_cfg) {
        cfg_unknown(out, n);
    } else if (s_node.addr_unread) {
        snprintf(out, n, "%s", TR(PNODE_I228_UNREAD));
    } else if (s_node.i228_set == RCNODE_I228_AUTO) {
        snprintf(out, n, "%s", TR(PNODE_ADDR_AUTO));
    } else {
        snprintf(out, n, "0x%02X", (unsigned)s_node.i228_set);
    }
}

uint8_t wireless_pane_pnode_addr_next(uint8_t from, int dir)
{
    /* Index 0 is AUTO, 1 to 16 are 0x40 to 0x4F. */
    int i = from == RCNODE_I228_AUTO ? 0 : (int)from - (int)RCNODE_I228_MIN + 1;
    if (i < 0 || i > 16) {
        i = 0;
    }
    i = (i + (dir < 0 ? 16 : 1)) % 17;
    return i == 0 ? (uint8_t)RCNODE_I228_AUTO
                  : (uint8_t)(RCNODE_I228_MIN + (unsigned)i - 1u);
}

/** @brief A step of INA228 ADDRESS: the next setting to the node.
 *  @param dir -1 or +1. */
static void addr_step(int dir)
{
    if (cfg_may()) {
        /* From the value last asked for until the node's CONFIG echoes
         * it, so two quick steps go two addresses on. */
        const uint8_t from = s_addr_ask ? s_addr_asked : s_node.i228_set;
        /* A setting that cannot be read has no next one: AUTO first. */
        const bool none = !s_addr_ask && s_node.addr_unread;
        s_addr_asked = none ? (uint8_t)RCNODE_I228_AUTO
                            : wireless_pane_pnode_addr_next(from, dir);
        s_addr_ask = true;
        (void)wln_push(&s_f, PNODE_CMD_I228, s_addr_asked);
    }
}

/** @brief INA228 ADDRESS: AUTO or a fixed address, written to the node at
 *         each step while SAFE. */
const ui_setlist_custom_t wireless_pane_pnode_addr_row = {
    .label = TX_PNODE_ROW_ADDR,
    .help = TX_PNODE_ROW_ADDR_HELP,
    .cycles = true,
    .value_text = addr_value,
    .step = addr_step,
    .locked = cfg_locked,
};

/* -------------------------------------------------------------- NODE RANGE */

/** @brief NODE RANGE's value: AUTO, FINE or COARSE from CONFIG; NOT LINKED,
 *         or OLD FIRMWARE for a node that keeps no range choice (it runs
 *         ADCRANGE 1, which NODE INA228 shows).
 *  @param out The text. @param n Its size. */
static void range_value(char *out, size_t n)
{
    if (!s_node.have_cfg || !s_node.range_known) {
        cfg_unknown(out, n);
    } else if (s_node.range_set == RCNODE_RANGE_FINE) {
        snprintf(out, n, "%s", TR(PNODE_RANGE_FINE));
    } else if (s_node.range_set == RCNODE_RANGE_COARSE) {
        snprintf(out, n, "%s", TR(PNODE_RANGE_COARSE));
    } else {
        snprintf(out, n, "%s", TR(PNODE_ADDR_AUTO));
    }
}

uint8_t wireless_pane_pnode_range_next(uint8_t from, int dir)
{
    const unsigned n = RCNODE_RANGE_COARSE + 1u;
    const unsigned i = rcnode_range_ok(from) ? from : RCNODE_RANGE_AUTO;
    return (uint8_t)((i + (dir < 0 ? n - 1u : 1u)) % n);
}

/** @brief A step of NODE RANGE: the next choice to the node.
 *  @param dir -1 or +1. */
static void range_step(int dir)
{
    if (!cfg_may()) {
        return;
    }
    if (!s_node.range_known) {
        ui_router_set_alert(TR(PNODE_RANGE_NONE));
        return;
    }
    const uint8_t from = s_range_ask ? s_range_asked : s_node.range_set;
    s_range_asked = wireless_pane_pnode_range_next(from, dir);
    s_range_ask = true;
    (void)wln_push(&s_f, PNODE_CMD_RANGE, s_range_asked);
}

/** @brief NODE RANGE: AUTO, FINE or COARSE, kept on the node, written at
 *         each step while SAFE. */
const ui_setlist_custom_t wireless_pane_pnode_range_row = {
    .label = TX_PNODE_ROW_RANGE,
    .help = TX_PNODE_ROW_RANGE_HELP,
    .cycles = true,
    .value_text = range_value,
    .step = range_step,
    .locked = cfg_locked,
};

/* ------------------------- BOARD, VOLTAGE FACTOR, CURRENT DIRECTION */

/** @brief The board values the rows show: the ones asked for until the node
 *         echoes them, else the node's.
 *  @param uohm Receives the shunt, µΩ.  @return The factor and direction. */
static ina228_front_t board_now(uint16_t *uohm)
{
    const ina228_front_t f = {
        .factor_milli = s_front_ask.on ? s_front_ask.factor : s_node.factor,
        .reversed = s_front_ask.on ? s_front_ask.reversed : s_node.reversed,
    };
    *uohm = s_front_ask.on && s_front_ask.uohm != 0u ? s_front_ask.uohm
                                                     : s_node.shunt_uohm;
    return f;
}

/** @brief Whether the board values stand on this link and a pick may go.
 *  @return true while SAFE with the node's values known. */
static bool board_may(void)
{
    return s_node.have_cfg && s_node.front_known && cfg_locked() == NULL;
}

/** @brief A row's value while the node's is not known: NOT LINKED, READING
 *         until the node answered, NODE NEEDS UPDATE from a node built before
 *         the values, NOT READABLE.
 *  @param out The text. @param n Its size.
 *  @return true when it wrote one: the value is not known. */
static bool board_unknown(char *out, size_t n)
{
    if (!s_node.have_info) {
        snprintf(out, n, "%s", TR(PNODE_BAT_UNKNOWN));
    } else if (s_node.front_old || !s_node.have_cfg) {
        snprintf(out, n, "%s", TR(PNODE_FRONT_OLD));
    } else if (!s_node.front_known) {
        snprintf(out, n, "%s", TR(PNODE_FRONT_WAIT));
    } else if (!s_front_ask.on && s_node.factor == RCNODE_FACTOR_NONE) {
        snprintf(out, n, "%s", TR(PNODE_I228_UNREAD));
    } else {
        return false;
    }
    return true;
}

/** @brief A tap on one of the three rows that takes no value: the band says
 *         why. */
static void board_tap_no(void)
{
    if (s_node.have_info && cfg_locked() == NULL
        && (s_node.front_old || !s_node.have_cfg)) {
        ui_router_set_alert(TR(PNODE_FRONT_NONE));
    } else if (cfg_may() && !s_node.front_known) {
        ui_router_set_alert(TR(PNODE_FRONT_ASKED));
    }
}

/**
 * @brief The factor and the direction to the node, in one write.
 * @param f    The factor (1000 to 10000) and the direction to send.
 * @param uohm The shunt that goes with them, 0 for none.
 */
static void board_send(const ina228_front_t *f, uint16_t uohm)
{
    if (!wln_push_num(&s_f, PNODE_CMD_FRONT, f->reversed ? 1u : 0u,
                      f->factor_milli)) {
        return;
    }
    if (uohm != 0u || !s_front_ask.on) {
        s_front_ask.uohm = uohm;
    }
    s_front_ask.on = true;
    s_front_ask.factor = f->factor_milli;
    s_front_ask.reversed = f->reversed;
    settings_screen_invalidate();
}

/** @brief A board's name. @param b A choice's number, 0 to 2.
 *  @return The word, the OWN VALUES one for any other number. */
static const char *board_name(int b)
{
    return b == (int)INA228_BOARD_MATEK  ? TR(I228_BOARD_MATEK)
           : b == (int)INA228_BOARD_XT90 ? TR(I228_BOARD_XT90)
                                         : TR(I228_BOARD_OWN);
}

/** @brief BOARD in force. @return ina228_board_t. */
static int board_chosen(void)
{
    uint16_t uohm = 0u;
    const ina228_front_t f = board_now(&uohm);
    const bool none = f.factor_milli == RCNODE_FACTOR_NONE
                      || (s_node.shunt_unread && !s_front_ask.on);
    return none ? -1 : (int)ina228_board_of(uohm, &f);
}

/** @brief BOARD's value.  @param out The text. @param n Its size. */
static void board_value(char *out, size_t n)
{
    if (board_unknown(out, n)) {
        return;
    }
    if (s_node.shunt_unread && !s_front_ask.on) {
        /* INFO names a default's shunt: no board can be told by it. */
        snprintf(out, n, "%s", TR(PNODE_I228_NO_SHUNT));
        return;
    }
    snprintf(out, n, "%s", board_name(board_chosen()));
}

/** @brief BOARD's choices. @return Their count; 0 sends a tap to
 *  board_tap_no(). */
static int board_choices(void)
{
    return board_may() ? (int)INA228_BOARD_COUNT : 0;
}

/** @brief A board picked: its three values, the shunt as NODE SHUNT with a
 *         save asked, the others to the node.  OWN VALUES changes nothing and
 *         the band names the rows to set.
 *  @param i The choice's number, 0 to 2. */
static void board_pick(int i)
{
    const ina228_board_values_t *v = ina228_board_values((ina228_board_t)i);
    if (v == NULL) {
        ui_router_set_notice(TR(I228_BOARD_OWN_HINT));
        return;
    }
    if (settings_get_int(SET_PNODE_UOHM) != (int)v->shunt_uohm) {
        settings_set(SET_PNODE_UOHM, (float)v->shunt_uohm);
        /* Kept at once: the node keeps its half of the board, and NODE SHUNT
         * from before the pick would go out to it after a restart. */
        settings_request_save();
    }
    board_send(&v->front, v->shunt_uohm);
}

/** @brief BOARD: a pick writes shunt, voltage factor and direction. */
const ui_setlist_custom_t wireless_pane_pnode_board_row = {
    .label = TX_I228_BOARD,
    .help = TX_I228_BOARD_HELP,
    .value_text = board_value,
    .tap = board_tap_no,
    .choices = board_choices,
    .choice = board_name,
    .chosen = board_chosen,
    .pick = board_pick,
    .locked = cfg_locked,
};

/** @brief VOLTAGE FACTOR's value, "4.030".
 *  @param out The text. @param n Its size. */
static void factor_value(char *out, size_t n)
{
    if (!board_unknown(out, n)) {
        uint16_t uohm = 0u;
        const unsigned f = board_now(&uohm).factor_milli;
        snprintf(out, n, "%u.%03u", f / 1000u, f % 1000u);
    }
}

/** @brief The keypad's OK: the factor to the node, the direction as it is.
 *  @param v 1.000 to 10.000. */
static void factor_typed(float v)
{
    if (!board_may()) {
        board_tap_no();
        return;
    }
    uint16_t uohm = 0u;
    ina228_front_t f = board_now(&uohm);
    f.factor_milli = (uint16_t)(v * 1000.0f + 0.5f);
    board_send(&f, 0u);
}

/** @brief VOLTAGE FACTOR tapped: the keypad, or why not. */
static void factor_tap(void)
{
    if (!board_may()) {
        board_tap_no();
        return;
    }
    uint16_t uohm = 0u;
    const unsigned f = board_now(&uohm).factor_milli;
    settings_screen_type_number(TR(I228_FACTOR), (float)f / 1000.0f,
                                (float)RCNODE_FACTOR_MIN / 1000.0f,
                                (float)RCNODE_FACTOR_MAX / 1000.0f, 3,
                                factor_typed);
}

/** @brief VOLTAGE FACTOR: typed on the keypad, kept on the node. */
const ui_setlist_custom_t wireless_pane_pnode_factor_row = {
    .label = TX_I228_FACTOR,
    .help = TX_I228_FACTOR_HELP,
    .value_text = factor_value,
    .tap = factor_tap,
    .locked = cfg_locked,
};

/** @brief CURRENT DIRECTION's choice @p i.
 *  @param i 0 NORMAL, 1 REVERSED. @return Its text. */
static const char *dir_name(int i)
{
    return i == 1 ? TR(I228_DIR_REV) : TR(I228_DIR_NORMAL);
}

/** @brief CURRENT DIRECTION in force. @return 0 NORMAL, 1 REVERSED. */
static int dir_chosen(void)
{
    uint16_t uohm = 0u;
    return board_now(&uohm).reversed ? 1 : 0;
}

/** @brief CURRENT DIRECTION's value.  @param out The text. @param n Its
 *  size. */
static void dir_value(char *out, size_t n)
{
    if (!board_unknown(out, n)) {
        snprintf(out, n, "%s", dir_name(dir_chosen()));
    }
}

/** @brief CURRENT DIRECTION's choices. @return 2; 0 sends a tap to
 *  dir_tap(). */
static int dir_choices(void)
{
    return board_may() && !front_unread() ? 2 : 0;
}

/** @brief CURRENT DIRECTION tapped without choices: the band says why; a
 *         node without a readable factor takes a board or a factor first. */
static void dir_tap(void)
{
    if (board_may() && front_unread()) {
        ui_router_set_alert(TR(PNODE_FRONT_FIRST));
    } else {
        board_tap_no();
    }
}

/** @brief A direction picked: to the node with the factor in force.
 *  @param i 0 NORMAL, 1 REVERSED. */
static void dir_pick(int i)
{
    uint16_t uohm = 0u;
    ina228_front_t f = board_now(&uohm);
    f.reversed = i == 1;
    board_send(&f, 0u);
}

/** @brief CURRENT DIRECTION: NORMAL or REVERSED, kept on the node. */
const ui_setlist_custom_t wireless_pane_pnode_dir_row = {
    .label = TX_I228_DIR,
    .help = TX_I228_DIR_HELP,
    .value_text = dir_value,
    .tap = dir_tap,
    .choices = dir_choices,
    .choice = dir_name,
    .chosen = dir_chosen,
    .pick = dir_pick,
    .locked = cfg_locked,
};

/* ------------------------------------------------------------- the word */

/**
 * @brief The words of one link state and their colour.
 * @param link The state (pnode_link_t).
 * @param ink  Takes the colour.
 * @return The text, or NULL for OTHER PROTOCOL, which takes a number.
 */
static const char *word_of(uint8_t link, gfx_color_t *ink)
{
    *ink = UI_TEXT_DIM;
    switch (link) {
    case PNODE_LINK_STARTING:   return TR(IMU_ST_STARTING);
    case PNODE_LINK_NO_BT:      *ink = UI_WARN; return TR(IMU_ST_NO_BT);
    case PNODE_LINK_C6_FAILED:  *ink = UI_WARN; return settings_screen_c6_failed();
    case PNODE_LINK_NONE:       return TR(PNODE_ST_NONE);
    case PNODE_LINK_SCANNING:   return TR(IMU_ST_SCANNING);
    case PNODE_LINK_CONNECTING: return TR(IMU_ST_CONNECTING);
    case PNODE_LINK_NOT_NODE:   *ink = UI_WARN; return TR(PNODE_ST_NOT_NODE);
    case PNODE_LINK_WAITING:    return TR(PNODE_ST_WAITING);
    case PNODE_LINK_PROTO:      *ink = UI_WARN; return NULL;
    case PNODE_LINK_SETUP:      *ink = UI_WARN; return TR(PNODE_ST_SETUP);
    case PNODE_LINK_NO_SENSOR:  *ink = UI_WARN; return TR(PNODE_ST_NO_SENSOR);
    case PNODE_LINK_UNREAD:     *ink = UI_WARN; return TR(PNODE_ST_UNREAD);
    case PNODE_LINK_UP:         *ink = UI_OK;   return TR(DIAL_ST_UP);
    case PNODE_LINK_STALE:      *ink = UI_WARN; return TR(PNODE_ST_STALE);
    case PNODE_LINK_LOST:       *ink = UI_WARN; return TR(PNODE_ST_LOST);
    case PNODE_LINK_OFF:
    default:                    return TR(OFF);
    }
}

const char *wireless_pane_pnode_word(const pnode_view_t *v, char *buf,
                                     size_t n, gfx_color_t *ink)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    gfx_color_t col;
    const uint8_t link = v != NULL ? v->link : (uint8_t)PNODE_LINK_OFF;
    const char *w = word_of(link, &col);
    if (w == NULL) {
        /* Only a view's PNODE_LINK_PROTO gets here; v is not NULL. */
        snprintf(buf, n, TR(DIAL_ST_PROTO), v != NULL ? (unsigned)v->proto : 0u);
    } else {
        snprintf(buf, n, "%s", w);
    }
    if (ink != NULL) {
        *ink = col;
    }
    return buf;
}

/* -------------------------------------------------------------- NODE ROLE */

/** @brief NODE ROLE's row (WLN_ROLE_ROW(), wireless_node.h). */
WLN_ROLE_ROW(wireless_pane_pnode_role_row, s_f);
