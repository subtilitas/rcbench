/**
 * @file
 * @brief The PLANE screen's touches: a press is on one control, its release
 *        there acts.  See plane_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_end_ask.h"
#include "plane_int.h"

#include <string.h>

#include "plane_batch_int.h"
#include "settings_nav.h"
#include "wireless_pane.h"

/** @brief Short name for the state in this file. */
#define v pl_v

/**
 * @brief The gap between the parts of a choice.
 * @param id the control
 * @return the gap, px; 0 for a control that is no part of one
 */
static int seg_gap(uint8_t id)
{
    switch ((plane_ctl_id_t)id) {
    case PLANE_C_COUNT:
    case PLANE_C_VIEW:   return 4;
    case PLANE_C_PLUG:   return 6;
    case PLANE_C_WRITES:
    case PLANE_C_PULSES: return 8;
    default:             return 0;
    }
}

/**
 * @brief The control under a point; id NONE off every one.  The parts of a
 *        choice meet in the middle of the gap between them.
 * @param x the column, body pixels
 * @param y the line, body pixels
 * @return the first one there
 */
static plane_part_t part_at(int x, int y)
{
    plane_part_t all[PL_PARTS_MAX];
    const int n = pl_parts(all);
    for (int i = 0; i < n; ++i) {
        const int gap = seg_gap(all[i].id);
        if (gap != 0) {
            all[i].r = ui_seg_hit(all[i].r, gap);
        }
        if (gfx_rect_contains(all[i].r, x, y)) {
            return all[i];
        }
    }
    return (plane_part_t){ .id = (uint8_t)PLANE_C_NONE };
}

bool pl_pressed(plane_ctl_id_t id, int arg)
{
    return v.press && v.down.id == (uint8_t)id && v.down.arg == arg;
}

/**
 * @brief A plane of the list opens; a damaged one says why it does not.
 * @param row the row on the page, from 0; one past the last does nothing
 */
static void row_tapped(int row)
{
    uint8_t n = 0u;
    const plane_entry_t *e = plane_ctl_planes(&n);
    const int i = row;
    if (i >= (int)n || plane_ctl_opening()) {
        return;
    }
    if (e[i].err != (uint8_t)PLANE_FILE_OK) {
        ui_action_refused(pl_refused_text((plane_file_err_t)e[i].err));
        return;
    }
    plane_ctl_ask_open(e[i].name);
}

/**
 * @brief A list's page turned, round at either end.
 * @param page the page, from 0; it is moved
 * @param count the list's rows
 * @param rows the rows a page shows
 * @param by +1 or -1
 */
static void turn(int16_t *page, int count, int rows, int by)
{
    const int pages = (count + rows - 1) / rows;
    if (pages > 0) {
        *page = (int16_t)((*page + by + pages) % pages);
    }
}

/**
 * @brief A count's button.
 * @param arg plane_count_arg()'s: the count and its value
 */
static void count_tapped(int arg)
{
    plane_t *p = plane_ctl_edit();
    const plane_ask_t ask = (plane_ask_t)(arg / 8);
    const unsigned value = (unsigned)arg % 8u;
    if (p->count[ask] != value && plane_set_count(p, ask, value) == PLANE_OK) {
        plane_ctl_edited();
    }
}

/** @brief SELECT: the servos the card knows, read anew. */
static void select_open(void)
{
    if (!plane_ctl_mounted()) {
        ui_action_refused(TR(PL_NO_CARD));
        return;
    }
    plane_ctl_ask_servos();
    pl_pop_open(PLANE_POP_SERVOS);
}

/** @brief SAVE. */
static void save_tapped(void)
{
    if (!plane_ctl_dirty() || plane_ctl_saving() || plane_ctl_moving()) {
        return;
    }
    pl_save(false);
}

/** @brief BATCH: the choice of the run, for a saved plane. */
static void batch_tapped(void)
{
    if (plane_ctl_moving()) {
        ui_action_refused(TR(PL_CREATING));
    } else if (plane_ctl_new_id_busy()) {
        /* Its answer sets a servo of the plane: not behind RUNS. */
        ui_action_refused(TR(SVL_NEW_BUSY));
    } else if (plane_ctl_dirty() || plane_ctl_saving()) {
        ui_action_refused(TR(PB_SAVE_FIRST));
    } else if (plane_batch_order(plane_ctl_plane(), PLANE_RUN_LIMIT_RUN,
                                 pl_ports(), NULL) == 0u) {
        ui_action_refused(TR(PB_NO_ONE));
    } else {
        pb_open_runs();
    }
}

/** @brief BIND A SERVO NODE: the node's entry in WIRELESS, whose home tag
 *         comes back here (ui_router_parent()); refused while the bench is
 *         ARMED.  The plane stays as it is in the panel. */
static void bind_open(void)
{
    pl_pop_close();
    if (ui_router_status()->armed) {
        ui_action_refused(TR(PL_BIND_ARMED));
        return;
    }
    ui_router_goto(SCREEN_SETUP);
    settings_screen_open_on(SET_CAT_WIRELESS, WL_ENTRY_SRV);
}

/**
 * @brief A row of the list that covers the page.
 * @param row the row on the page shown, from 0
 */
static void pop_row(int row)
{
    const int i = v.pop_page * pl_pop_page() + row;
    switch ((plane_pop_t)v.pop) {
    case PLANE_POP_PORTS: {
        const unsigned port = pl_pop_port(i);   /* read while it is open */
        pl_pop_close();
        pl_set_port(port);
        break;
    }
    case PLANE_POP_SERVOS: {
        uint8_t n = 0u;
        (void)plane_ctl_servos(&n, NULL);
        const int at = pl_servo_row(i);
        if (at < (int)n) {
            pl_pop_close();
            if (at == PL_ROW_NEW) {
                pl_new_id();
            } else {
                (void)pl_set_servo((at == PL_ROW_NONE)
                                       ? "" : plane_ctl_servos(NULL, NULL)[at]);
            }
        }
        break;
    }
    case PLANE_POP_TARGET:
        if (!pl_node_bound() && i == pl_pop_count() - 1) {
            bind_open();
        } else {
            pl_target_tapped(i);
        }
        break;
    default:
        break;
    }
}

/** @brief The middle button of a question: the changes go, and the plane
 *         with them, or it is read again. */
static void discard(void)
{
    if (v.pop == (uint8_t)PLANE_POP_CHANGED) {
        pl_pop_close();
        plane_ctl_ask_open(plane_ctl_name());
        return;
    }
    if (v.pop == (uint8_t)PLANE_POP_UNSAVED) {
        pl_go(PLANE_PAGE_PLANE);    /* the plane keeps it, unsaved */
        return;
    }
    pl_go_on_list();
}

/** @brief The right button of a question without a hold. */
static void keep(void)
{
    const uint8_t pop = v.pop;
    pl_pop_close();
    if (pop == (uint8_t)PLANE_POP_UNPLUG) {
        pl_target_pick(v.target);
    } else if (pop == (uint8_t)PLANE_POP_LOSE) {
        pl_ask_save(false);             /* leave_after as SAVE left it */
    } else if (pop == (uint8_t)PLANE_POP_UNSAVED) {
        pb.leave_after = true;
        pb_save_again();
    } else {
        pl_save(true);
    }
}

/**
 * @brief A control of the lists and the questions.
 * @param p the control tapped
 * @return false for one of the page's.
 */
static bool act_pop(const plane_part_t *p)
{
    switch ((plane_ctl_id_t)p->id) {
    case PLANE_C_POP_ROW:
        pop_row(p->arg);
        return true;
    case PLANE_C_POP_PREV:
        turn(&v.pop_page, pl_pop_count(), pl_pop_page(), -1);
        return true;
    case PLANE_C_POP_NEXT:
        turn(&v.pop_page, pl_pop_count(), pl_pop_page(), 1);
        return true;
    case PLANE_C_POP_CLOSE:
    case PLANE_C_STAY:
        pb.leave_after = false;
        v.leave_after = false;
        v.creating = false;
        v.want[0] = '\0';
        pl_pop_close();
        return true;
    case PLANE_C_DISCARD:
        discard();
        return true;
    case PLANE_C_KEEP:
        keep();
        return true;
    default:
        return false;
    }
}

/**
 * @brief Whether a control changes the plane of SETUP, drops it or leaves
 *         it while the card has it in hand.
 * @param id the control, a plane_ctl_id_t
 * @return true when it is refused then
 */
static bool changes_new(uint8_t id)
{
    return id == (uint8_t)PLANE_C_NAME || id == (uint8_t)PLANE_C_COUNT
           || id == (uint8_t)PLANE_C_TARGET || id == (uint8_t)PLANE_C_CANCEL
           || id == (uint8_t)PLANE_C_RENAME || id == (uint8_t)PLANE_C_DELETE
           || (id == (uint8_t)PLANE_C_CREATE && plane_ctl_moving());
}

/**
 * @brief A control of LIST, TYPE and SETUP.
 * @param p the control tapped
 * @return false for another's.
 */
static bool act_new(const plane_part_t *p)
{
    if (pl_locked() && changes_new(p->id)) {
        ui_action_refused(TR(PL_CREATING));
        return true;
    }
    switch ((plane_ctl_id_t)p->id) {
    case PLANE_C_ROW:
        row_tapped(p->arg);
        return true;
    case PLANE_C_NEW:
        if (!plane_ctl_mounted()) {
            ui_action_refused(TR(PL_NO_CARD));
            return true;
        }
        pl_go(PLANE_PAGE_TYPE);
        return true;
    case PLANE_C_PREV:
        plane_ctl_turn_list(false);
        return true;
    case PLANE_C_NEXT:
        plane_ctl_turn_list(true);
        return true;
    case PLANE_C_TYPE:
        plane_ctl_new((plane_type_t)p->arg);
        pl_go(PLANE_PAGE_SETUP);
        return true;
    case PLANE_C_CANCEL:
        plane_ctl_drop();
        pl_go(PLANE_PAGE_LIST);
        return true;
    case PLANE_C_NAME:
        pl_keys_open(PL_KEYS_PLANE);
        return true;
    case PLANE_C_COUNT:
        count_tapped(p->arg);
        return true;
    case PLANE_C_TARGET:
        pl_pop_open(PLANE_POP_TARGET);
        return true;
    case PLANE_C_RENAME:
    case PLANE_C_DELETE:
        pl_move_tapped((plane_ctl_id_t)p->id);
        return true;
    case PLANE_C_CREATE:
        pl_create();
        return true;
    default:
        return false;
    }
}

/**
 * @brief A control of PLANE and ANGLES.
 * @param p the control tapped; another page's does nothing
 */
static void act_plane(const plane_part_t *p)
{
    switch ((plane_ctl_id_t)p->id) {
    case PLANE_C_DOT:
        v.chosen = (plane_key_t)p->arg;
        break;
    case PLANE_C_SURFACES:
        pl_go(PLANE_PAGE_SETUP);
        break;
    case PLANE_C_SCAN:
        pl_scan(true);
        break;
    case PLANE_C_SCAN_END:
        pl_scan(false);
        break;
    case PLANE_C_SELECT:
        select_open();
        break;
    case PLANE_C_TYPE_ID:
        pl_keys_open(PL_KEYS_ID);
        break;
    case PLANE_C_PORT:
        pl_pop_open(PLANE_POP_PORTS);
        break;
    case PLANE_C_ANGLES:
        pl_go(PLANE_PAGE_ANGLES);
        break;
    case PLANE_C_POS_NAME:
        pl_keys_open(PL_KEYS_POS);
        break;
    case PLANE_C_NEXT_OPEN: {
        const plane_key_t next = pl_next_open(false);
        v.chosen = (next != PLANE_K_NONE) ? next : v.chosen;
        break;
    }
    case PLANE_C_SAVE:
        save_tapped();
        break;
    case PLANE_C_GOAL:
        pl_goal_open(p->arg);
        break;
    case PLANE_C_DONE:
        pl_go(PLANE_PAGE_PLANE);
        break;
    case PLANE_C_BATCH:
        batch_tapped();
        break;
    default:
        break;
    }
}

/**
 * @brief An event for the keyboard or the keypad.
 * @param evt the event, body pixels
 * @return Whether one is open.
 */
static bool keys_event(const touch_event_t *evt)
{
    if (v.pop == (uint8_t)PLANE_POP_KEYS) {
        char text[FM_NAME_BUF] = "";
        const ui_textkey_result_t r = ui_textkey_event(&v.tk, evt, text,
                                                       sizeof(text));
        if (r == UI_TEXTKEY_OK) {
            pl_keys_take(text);
        } else if (r == UI_TEXTKEY_CANCELLED) {
            pl_pop_close();
        }
        return true;
    }
    if (v.pop == (uint8_t)PLANE_POP_PAD) {
        float val = 0.0f;
        const ui_keypad_result_t r = ui_keypad_event(&v.kp, evt, &val);
        if (r == UI_KEYPAD_OK) {
            pl_goal_take(val);
        } else if (r == UI_KEYPAD_CANCEL) {
            pl_pop_close();
        }
        return true;
    }
    return false;
}

void pl_event(const touch_event_t *evt)
{
    if (evt == NULL || keys_event(evt)) {
        return;
    }
    const int x = evt->point.x, y = evt->point.y;
    if (evt->type == TOUCH_EVENT_DOWN && pl_stops_at(x, y) && pb_stop()) {
        /* A run stops on the press, whatever other fingers hold. */
        ++v.rev;
        return;
    }
    /* LIMIT RUN's question on an end, over the drawing. */
    if (pb.ask && pb.asked.kind == SERVO_ASK_END && !v.press
        && ea_event(evt, pb_ask_area())) {
        ++v.rev;
        return;
    }
    if (evt->type == TOUCH_EVENT_DOWN) {
        pb_fine_touch();
        if (v.press && evt->point.id != v.press_id) {
            return;                 /* one contact at a time; a DOWN of its
                                       own means that its UP went missing */
        }
        v.down = part_at(x, y);
        if (v.down.id == (uint8_t)PLANE_C_NONE) {
            return;
        }
        v.press = true;
        v.press_id = evt->point.id;
        if (v.down.id == (uint8_t)PLANE_C_HOLD) {
            (void)pb_press();
        }
        pb_fine_press(v.down.id);
        if (v.down.id == (uint8_t)PLANE_C_KEEP && pl_asks_hold()) {
            ui_hold_begin(&v.hold, v.pop == (uint8_t)PLANE_POP_DELETE
                                       ? TX_PL_HINT_DELETE
                                       : TX_PL_HINT_OVERWRITE);
        }
        ++v.rev;
        return;
    }
    if (!v.press || evt->point.id != v.press_id) {
        return;
    }
    const bool on = gfx_rect_contains(v.down.r, x, y);
    if (evt->type == TOUCH_EVENT_MOVE) {
        if (!on) {
            (void)ui_hold_leave(&v.hold);
            (void)ui_hold_leave(&pb.hold);
            pb_fine_leave();
        }
        return;
    }
    if (evt->type != TOUCH_EVENT_UP) {
        return;
    }
    const plane_part_t p = v.down;
    const bool held = p.id == (uint8_t)PLANE_C_KEEP && pl_asks_hold();
    v.press = false;
    v.down.id = (uint8_t)PLANE_C_NONE;
    ++v.rev;
    if (held) {
        (void)ui_hold_end(&v.hold, evt, p.r);
        return;
    }
    if (p.id == (uint8_t)PLANE_C_HOLD) {
        (void)ui_hold_end(&pb.hold, evt, p.r);
        return;
    }
    if (pb_fine_up(&p, evt)) {
        return;
    }
    if (on && touch_event_is_tap_up(evt) && !act_pop(&p) && !pb_act(&p)
        && !act_new(&p)) {
        act_plane(&p);
    }
}

void pl_cancel(void)
{
    ui_textkey_cancel_press(&v.tk);
    ui_keypad_cancel_press(&v.kp);
    (void)ui_hold_left(&v.hold);
    pb_cancel();
    v.press = false;
    v.down.id = (uint8_t)PLANE_C_NONE;
    ++v.rev;
}
