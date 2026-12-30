/**
 * @file
 * @brief What the PLANE screen changes in the plane it holds: a servo's id
 *        and port, a group's angles, names, the target, a new plane.  Every
 *        refusal of plane.h is said in the band.  See plane_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_batch_int.h"
#include "plane_int.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "settings.h"
#include "servo_rudder_auto.h"

/** @brief Where the keyboard and the keypad draw: the body down to the
 *         alert band. */
#define KEYS_AREA gfx_rect_make(0, 0, UI_PANEL_W, UI_KEYS_FOOT + 4)
/** @brief The keypad, in the middle over the table. */
#define PAD_AREA gfx_rect_make(202, 8, 620, UI_KEYS_FOOT - 4)

/** @brief The plane is changed when what was chosen is another than before:
 *         the same servo, port, name or target again changes nothing.
 *  @param other Whether it is another. */
static void edited_if(bool other)
{
    if (other) {
        plane_ctl_edited();
    }
}

bool pl_set_servo(const char *id)
{
    const plane_pos_t *pos = plane_pos(plane_ctl_plane(), pl_v.chosen);
    const bool other = pos == NULL || strcmp(pos->servo, id) != 0;
    plane_key_t who = PLANE_K_NONE;
    const plane_err_t e = plane_set_servo(plane_ctl_edit(), pl_v.chosen, id,
                                          &who);
    if (e == PLANE_ERR_SERVO_TAKEN) {
        char name[48], buf[UI_ALERT_MAX];
        (void)snprintf(buf, sizeof(buf), TR(PL_ID_TAKEN), id,
                       pl_pos_name(plane_ctl_plane(), who, name,
                                   sizeof(name)));
        ui_action_refused(buf);
        return false;
    }
    if (e != PLANE_OK) {
        char buf[UI_ALERT_MAX];
        (void)snprintf(buf, sizeof(buf), TR(PL_BAD_LABEL), id);
        ui_action_refused(buf);
        return false;
    }
    edited_if(other);
    return true;
}

/** @brief The highest serial a servo of the plane has.
 *  @return It; SERVO_ID_NO_SERIAL without a servo. */
static uint32_t highest_serial(void)
{
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(plane_ctl_plane(), keys);
    uint32_t high = SERVO_ID_NO_SERIAL;
    for (size_t i = 0u; i < n; ++i) {
        const plane_pos_t *pos = plane_pos(plane_ctl_plane(), keys[i]);
        servo_id_t id;
        if (pos != NULL && servo_id_parse(pos->servo, &id)
            && (high == SERVO_ID_NO_SERIAL || id.serial > high)) {
            high = id.serial;
        }
    }
    return high;
}

void pl_new_id(void)
{
    const char *prefix = settings_text(SET_TEXT_SERVO_PREFIX);
    if (plane_ctl_new_id_busy()) {
        ui_action_refused(TR(SVL_NEW_BUSY));
    } else if (prefix[0] == '.') {
        ui_action_refused(TR(SVL_PREFIX_DOT));
    } else if (servo_id_prefix_check(prefix, NULL, 0u) != SERVO_ID_OK) {
        ui_action_refused(TR(SVL_PREFIX_BAD));
    } else {
        pl_v.new_for = pl_v.chosen;
        plane_ctl_ask_new_id(prefix, highest_serial());
    }
}

void plane_screen_new_id(plane_st_t st, const char *id)
{
    ++pl_v.rev;
    if (st == PLANE_ST_NO_ID) {
        ui_action_refused(TR(SVL_NO_FREE_ID));
        return;
    }
    if (st != PLANE_ST_OK) {
        ui_action_refused((st == PLANE_ST_NO_CARD) ? TR(PL_NO_CARD)
                          : (st == PLANE_ST_FULL)  ? TR(PL_NEW_FULL)
                                                   : TR(PL_NEW_FAILED));
        return;
    }
    /* For the servo it was asked for, whichever is chosen by now. */
    const plane_key_t now = pl_v.chosen;
    pl_v.chosen = pl_v.new_for;
    if (pl_set_servo(id)) {
        char name[48], buf[UI_ALERT_MAX];
        (void)snprintf(buf, sizeof(buf), TR(PL_NEW_MADE), id,
                       pl_pos_name(plane_ctl_plane(), pl_v.new_for, name,
                                   sizeof(name)));
        ui_router_set_success(buf);
    }
    pl_v.chosen = now;
}

void pl_set_port(unsigned port)
{
    const plane_pos_t *pos = plane_pos(plane_ctl_plane(), pl_v.chosen);
    const bool other = pos == NULL || pos->port != port;
    plane_key_t who = PLANE_K_NONE;
    const plane_err_t e = plane_set_port(plane_ctl_edit(), pl_v.chosen, port,
                                         &who);
    if (e == PLANE_ERR_PORT_TAKEN) {
        char name[48], text[12], buf[UI_ALERT_MAX];
        (void)snprintf(buf, sizeof(buf), TR(PL_PORT_TAKEN),
                       pl_port_text(plane_ctl_plane(), port, text,
                                    sizeof(text)),
                       pl_pos_name(plane_ctl_plane(), who, name,
                                   sizeof(name)));
        ui_action_refused(buf);
        return;
    }
    edited_if(e == PLANE_OK && other);
}

plane_key_t pl_next_open(bool servo_only)
{
    const plane_t *p = plane_ctl_plane();
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    size_t at = 0u;
    while (at < n && keys[at] != pl_v.chosen) {
        ++at;
    }
    for (size_t i = 1u; i <= n; ++i) {
        const plane_key_t k = keys[(at + i) % n];
        const plane_pos_t *pos = plane_pos(p, k);
        if (pos != NULL && (pos->servo[0] == '\0'
                            || (!servo_only && pos->port == PLANE_PORT_NONE))) {
            return k;
        }
    }
    return PLANE_K_NONE;
}

void pl_scan(bool on)
{
    if (on && !settings_get_bool(SET_SCANNER_ENABLE)) {
        ui_action_refused(TR(PL_SCAN_OFF));
        return;
    }
    pl_v.scan = on;
    pl_v.scan_have = false;
    ++pl_v.rev;
}

/* ------------------------------------------------------------- the angles */

/**
 * @brief The group of a cell's argument.
 * @param arg The cell's argument, plane_goal_arg().
 * @return The group
 */
static plane_group_t arg_group(int arg) { return (plane_group_t)(arg / 8); }

/**
 * @brief The cell of a cell's argument.
 * @param arg The cell's argument, plane_goal_arg().
 * @return The cell
 */
static plane_cell_t arg_cell(int arg) { return (plane_cell_t)(arg % 8); }

/** @brief A group's goals, or what a group without starts with: TOLERANCE
 *         and MARGIN of RUDDER AUTO's settings, no throw, no length.
 * @param g The group.
 * @return The group's goals; the settings' TOLERANCE and MARGIN where it has
 *         none
 */
static plane_goals_t goals_of(plane_group_t g)
{
    plane_goals_t o = {
        .reserve_pct = (uint8_t)settings_get_int(SET_RUDDER_MARGIN),
        .tol_ddeg = (uint8_t)lroundf(settings_get(SET_RUDDER_TOL) * 10.0f),
    };
    (void)plane_goals(plane_ctl_plane(), g, &o);
    return o;
}

void pl_goal_open(int arg)
{
    const plane_group_t g = arg_group(arg);
    const plane_cell_t cell = arg_cell(arg);
    plane_goals_t o;
    const bool have = plane_goals(plane_ctl_plane(), g, &o);
    if (!have && cell > PLANE_CELL_DOWN) {
        ui_action_refused(TR(PL_THROW_FIRST));
        return;
    }
    o = goals_of(g);
    char name[24], cellname[24], title[48];
    const bool side = g == PLANE_G_RUDDERS;
    static const ui_text_id_t k_cell[PLANE_CELLS] = {
        TX_PL_UP, TX_PL_DOWN, TX_PL_H_TOL, TX_PL_H_RESERVE, TX_PL_H_LENGTH,
    };
    ui_text_id_t word = k_cell[cell];
    if (side && cell <= PLANE_CELL_DOWN) {
        word = (cell == PLANE_CELL_UP) ? TX_PL_LEFT : TX_PL_RIGHT;
    }
    (void)snprintf(cellname, sizeof(cellname), "%s", ui_tr(word));
    (void)snprintf(title, sizeof(title), "%s: %s",
                   pl_group_name(g, name, sizeof(name)), cellname);
    pl_pop_open(PLANE_POP_PAD);
    pl_v.goal = (int16_t)arg;
    switch (cell) {
    case PLANE_CELL_UP:
    case PLANE_CELL_DOWN:
        ui_keypad_open(&pl_v.kp, PAD_AREA, title, "°",
                       (float)o.throw_ddeg[cell] / 10.0f,
                       (float)PLANE_THROW_MIN_DDEG / 10.0f,
                       (float)PLANE_THROW_MAX_DDEG / 10.0f, 1);
        break;
    case PLANE_CELL_TOL:
        ui_keypad_open(&pl_v.kp, PAD_AREA, title, "°",
                       (float)o.tol_ddeg / 10.0f,
                       (float)SERVO_RAUTO_TOL_MIN_DDEG / 10.0f,
                       (float)SERVO_RAUTO_TOL_MAX_DDEG / 10.0f, 1);
        break;
    case PLANE_CELL_RESERVE:
        ui_keypad_open(&pl_v.kp, PAD_AREA, title, "%", (float)o.reserve_pct,
                       0.0f, (float)SERVO_RAUTO_MARGIN_MAX, 0);
        break;
    case PLANE_CELL_LENGTH:
    default:
        ui_keypad_open(&pl_v.kp, PAD_AREA, title, "mm", (float)o.length_mm,
                       0.0f, (float)PLANE_LENGTH_MAX_MM, 0);
        break;
    }
}

void pl_goal_take(float val)
{
    const plane_group_t g = arg_group(pl_v.goal);
    const plane_cell_t cell = arg_cell(pl_v.goal);
    plane_goals_t was;
    const bool have = plane_goals(plane_ctl_plane(), g, &was);
    plane_goals_t o = goals_of(g);
    const long tenth = lroundf(val * 10.0f);
    switch (cell) {
    case PLANE_CELL_UP:
    case PLANE_CELL_DOWN:
        o.throw_ddeg[cell] = (uint16_t)tenth;
        if (!have) {            /* the first throw stands for both sides */
            o.throw_ddeg[1 - (int)cell] = (uint16_t)tenth;
        }
        break;
    case PLANE_CELL_TOL:
        o.tol_ddeg = (uint8_t)tenth;
        break;
    case PLANE_CELL_RESERVE:
        o.reserve_pct = (uint8_t)lroundf(val);
        break;
    case PLANE_CELL_LENGTH:
    default:
        o.length_mm = (uint16_t)lroundf(val);
        break;
    }
    const plane_err_t e = plane_set_goals(plane_ctl_edit(), g, &o);
    if (e != PLANE_OK) {
        ui_keypad_refuse_why(&pl_v.kp, pl_rule_text(e));
        return;
    }
    if (!have || memcmp(&was, &o, sizeof(o)) != 0) {
        plane_ctl_edited();
    }
    pl_pop_close();
}

/* -------------------------------------------------------------- the names */

void pl_keys_open(plane_keys_t what)
{
    pl_pop_open(PLANE_POP_KEYS);
    pl_v.keys = (uint8_t)what;
    const plane_pos_t *pos = plane_pos(plane_ctl_plane(), pl_v.chosen);
    if (what == PL_KEYS_ID) {
        char start[SERVO_ID_SIZE];
        if (pos != NULL && pos->servo[0] != '\0') {
            (void)snprintf(start, sizeof(start), "%s", pos->servo);
        } else if (pl_v.prefix[0] != '\0') {
            (void)snprintf(start, sizeof(start), "%s", pl_v.prefix);
        } else {
            (void)snprintf(start, sizeof(start), "%.*s-",
                           (int)SERVO_ID_PREFIX_MAX,
                           settings_text(SET_TEXT_SERVO_PREFIX));
        }
        ui_textkey_open_servo_id(&pl_v.tk, KEYS_AREA, TR(PL_ID_TITLE), start);
        return;
    }
    const bool plane = what == PL_KEYS_PLANE || what == PL_KEYS_RENAME;
    ui_textkey_open_file(&pl_v.tk, KEYS_AREA,
                         plane ? TR(PL_NAME_TITLE) : TR(PL_OWN_TITLE),
                         plane ? plane_ctl_name()
                               : (pos != NULL) ? pos->name : "");
    pl_v.tk.max_len = (int)PLANE_POS_NAME_SIZE - 1;
}

/** @brief Whether an output is on or not known, or the bench ARMED.
 *  @return true when an output is on or not known, or the bench ARMED. */
static bool output_on(void)
{
    const ui_bench_status_t *st = ui_router_status();
    return st->armed || band_supply_shown(st->supply);
}

/** @brief Whether the plane's folder may be renamed or deleted now; the band
 *         says why not.  Asked at the tap and once more at what does it.
 *  @param name RENAME, which wants every change on the card.
 *  @return true when it may. */
static bool may_move(bool name)
{
    if (!plane_ctl_mounted()) {
        ui_action_refused(TR(PL_NO_CARD));
    } else if (pl_locked() || plane_ctl_saving()) {
        ui_action_refused(TR(PL_CREATING));
    } else if (output_on() || pb_driven()) {
        ui_action_refused(TR(PL_MOVE_ON));
    } else if (pb_unsaved() || (name && plane_ctl_dirty())) {
        ui_action_refused(TR(PB_SAVE_FIRST));
    } else {
        return true;
    }
    return false;
}

void pl_keys_take(const char *text)
{
    const plane_keys_t what = (plane_keys_t)pl_v.keys;
    pl_pop_close();
    if (what == PL_KEYS_ID) {
        servo_id_t id;
        if (servo_id_parse(text, &id) && pl_set_servo(id.text)) {
            (void)snprintf(pl_v.prefix, sizeof(pl_v.prefix), "%s-",
                           id.prefix);
            plane_ctl_add_id(id.text);
        }
        return;
    }
    if (what == PL_KEYS_POS) {
        const plane_pos_t *pos = plane_pos(plane_ctl_plane(), pl_v.chosen);
        const bool other = pos == NULL || strcmp(pos->name, text) != 0;
        const plane_err_t e = plane_set_name(plane_ctl_edit(), pl_v.chosen,
                                             text);
        if (e != PLANE_OK) {
            ui_action_refused(pl_rule_text(e));
            return;
        }
        edited_if(other);
        return;
    }
    char dir[PLANE_DIR_SIZE];
    const fm_name_t e = plane_dir(dir, sizeof(dir), text);
    if (e != FM_NAME_OK) {
        ui_action_refused(pl_name_text(e));
        return;
    }
    if (what != PL_KEYS_RENAME) {
        plane_ctl_set_name(text);
    } else if (strcmp(text, plane_ctl_name()) != 0 && may_move(true)) {
        plane_ctl_ask_rename(text);
    }
}

void pl_move_tapped(plane_ctl_id_t what)
{
    const bool name = what == PLANE_C_RENAME;
    if (!may_move(name)) {
        return;
    }
    if (name) {
        pl_keys_open(PL_KEYS_RENAME);
    } else {
        pl_pop_open(PLANE_POP_DELETE);
    }
}

void pl_delete(void)
{
    if (may_move(false)) {
        plane_ctl_ask_delete();
    }
}

void pl_ask_save(bool force)
{
    if (!pb_save_plane(force)) {
        plane_ctl_ask_save(force);
    }
}

void pl_save(bool leave)
{
    if (plane_hidden(plane_ctl_plane(), NULL, NULL)) {
        pl_pop_open(PLANE_POP_LOSE);
        pl_v.leave_after = leave;
        return;
    }
    pl_v.leave_after = leave;
    pl_ask_save(false);
}

void pl_create(void)
{
    if (!plane_ctl_fresh()) {
        pl_go(PLANE_PAGE_PLANE);
        return;
    }
    char dir[PLANE_DIR_SIZE];
    const fm_name_t e = plane_dir(dir, sizeof(dir), plane_ctl_name());
    if (e != FM_NAME_OK) {
        ui_action_refused(pl_name_text(e));
        return;
    }
    if (plane_ctl_saving()) {
        ui_action_refused(TR(PL_CREATING));
    } else {
        pl_v.creating = true;
        pl_save(false);
    }
}

/**
 * @brief Ports set, those of hidden positions too.
 * @return The number of positions with a port, 0 for none
 */
static unsigned ports_set(void)
{
    unsigned n = 0u;
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        n += plane_ctl_plane()->pos[k].port != PLANE_PORT_NONE ? 1u : 0u;
    }
    return n;
}

void pl_target_tapped(int i)
{
    const bool node = plane_ctl_plane()->target == (uint8_t)PLANE_ON_NODE;
    if (node != (i != 0) && ports_set() > 0u) {
        pl_pop_open(PLANE_POP_UNPLUG);
        pl_v.target = (int8_t)i;
        return;
    }
    pl_target_pick(i);
}

void pl_target_pick(int i)
{
    plane_t *p = plane_ctl_edit();
    plane_err_t e = PLANE_OK;
    char addr[PLANE_ADDR_SIZE], name[PLANE_NODE_NAME_SIZE];
    memcpy(addr, p->node_addr, sizeof(addr));
    memcpy(name, p->node_name, sizeof(name));
    const uint8_t target = p->target;
    if (i == 0) {
        e = plane_set_bench(p);
    } else if (i == 1 && pl_node_bound()) {
        e = plane_set_node(p, settings_text(SET_TEXT_SNODE_ADDR),
                           settings_text(SET_TEXT_SNODE_NAME));
    }                           /* else the plane's own node, as it is */
    pl_pop_close();
    if (e != PLANE_OK) {
        ui_action_refused(pl_rule_text(e));
        return;
    }
    edited_if(target != p->target || strcmp(addr, p->node_addr) != 0
              || strcmp(name, p->node_name) != 0);
}
