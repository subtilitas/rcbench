/**
 * @file
 * @brief The ESC signal-wire session's presses: one at a time, a tap acts on its
 *        release, ABORT on the press.  See esc_wire_int.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>

#include "esc_abort_int.h"
#include "esc_wire_int.h"
#include "link_pages_esc.h"
#include "port_name.h"

/**
 * @brief Where a press shows.
 * @param what What it is on.
 * @param i    Its row.
 * @return The button.
 */
static gfx_rect_t press_rect(int what, int i)
{
    switch (what) {
    case EWP_P_BACK:
        return esc_wire_panel_back_rect();
    case EWP_P_ROW:
    case EWP_P_CONNECT_ROW:
        return ewp_value_rect(i);
    case EWP_P_ACT:
        return ewp_action_rect(i);
    case EWP_P_HOLD:
        return esc_wire_panel_hold_rect();
    case EWP_P_CANCEL:
        return esc_wire_panel_cancel_rect();
    case EWP_P_NEXT:
        return esc_wire_panel_next_rect();
    case EWP_P_PREV:
        return esc_wire_panel_prev_rect();
    case EWP_P_CHOICE:
        return ewp_choice_rect(i);
    default:
        return ewp_choice_cancel_rect();
    }
}

/**
 * @brief The press taken.  A button is the operator's next action, so what the screen
 *        said goes; a press inside an open keypad is not on one yet.
 * @param evt  The event.
 * @param what What it is on.
 * @param i    Its row.
 */
static void take(const touch_event_t *evt, int what, int i)
{
    if (what != EWP_P_KEYPAD) {
        ewp_words_clear();
    }
    ewp_s.have = true;
    ewp_s.id = evt->point.id;
    ewp_s.pressed = what;
    ewp_s.which = i;
    /* Only the button changes, in the pressed colour: the rest of the page stands. */
    if (what == EWP_P_TAB || what == EWP_P_KEYPAD) {
        ++ewp_s.rev;
    } else {
        ewp_s.touched = press_rect(what, i);
        ++ewp_s.hold_rev;
    }
}

/** @brief The press ended. */
static void let_go(void)
{
    ewp_s.have = false;
    ewp_s.pressed = EWP_P_NONE;
}

bool ewp_abort_shows(void)
{
    const ewp_stage_t st = ewp_stage();

    return st == ESC_WIRE_ENTERING || st == ESC_WIRE_HAND || st == ESC_WIRE_RUNNING;
}

bool ewp_safe_at(int x, int y)
{
    return esc_abort_at(ewp_s.open, ewp_abort_shows(), ewp_action_rect(0), x, y);
}

/**
 * @brief The action row's button @p i tapped.
 * @param i The button.
 */
static void action(int i)
{
    esc_prog_t *m = &ewp_s.prog;
    const uint16_t flags = m->f.rd.flags;

    switch (ewp_stage()) {
    case ESC_WIRE_HAND:
        if (i == 1) {
            (void)esc_prog_powered(m);
        }
        break;
    case ESC_WIRE_SESSION:
        if ((flags & LINK_EW_F_ERASED) != 0u) {
            if (i == 0) {
                ewp_s.files_first = 0u;
                ewp_files_open(true);
            }
        } else if (i == 0) {
            ewp_s.note[0] = '\0';
            if (ewp_changed_count() > 0) {
                /* The read copy takes the draft's place: asked first, as LEAVE
                 * asks. */
                ewp_page_open(EWP_PAGE_READ);
                ewp_page_add(TR(EW_READ_1));
                ewp_page_add(TR(EW_LEAVE_DRAFT));
            } else {
                (void)esc_prog_read(m);
            }
        } else if (i == 1) {
            ewp_s.files_first = 0u;
            ewp_files_open(false);
        } else if (i == 2 && (flags & LINK_EW_F_WRITABLE) != 0u) {
            if (ewp_card_busy()) {
                ewp_note(TR(EW_CARD_BUSY), true);
            } else if (esc_prog_backup_state(m) == ESC_PROG_BACKUP_NONE) {
                ewp_note(ewp_no_backup_text(), true);
            } else if (ewp_changed_count() > 0) {
                ewp_page_write();
            } else {
                ewp_note(TR(EW_NO_CHANGE), false);
            }
        }
        break;
    case ESC_WIRE_STOPPED:
        /* CLEAR STOP is for a page's stop: the panel's own stands until it is released,
         * which needs ARM, refused under this hold. */
        if (i == 0 && !m->f.stopped) {
            (void)esc_prog_clear(m);
        } else if (i == 1) {
            (void)esc_prog_close(m);
        }
        break;
    case ESC_WIRE_OTHER:
        if (i == 0) {
            char pin[EWP_LINE];
            char line[EWP_LINE + 16];

            ewp_page_open(EWP_PAGE_RELEASE);
            ewp_page_add(TR(EW_RELEASE_1));
            (void)esc_wire_panel_target_text(pin, sizeof(pin));
            snprintf(line, sizeof(line), TR(EW_RELEASE_PIN), pin);
            ewp_page_add(line);
            ewp_page_add(TR(EW_RELEASE_2));
        }
        break;
    case ESC_WIRE_NOT_BACK:
        if (i == 0) {
            (void)esc_prog_close(m);
        }
        break;
    case ESC_WIRE_PIN_HELD:
        if (i == 2) {
            (void)esc_prog_close(m);
        }
        break;
    default:
        break;
    }
}

/** @brief The places on the action row. */
#define EWP_ACTIONS 3

/**
 * @brief Whether the action row's button @p i is on the screen, as the stage draws it.
 * @param i The button.
 * @return true for one shown.
 */
static bool action_shown(int i)
{
    const esc_prog_t *m = &ewp_s.prog;

    switch (ewp_stage()) {
    case ESC_WIRE_HAND:
        return i == 0 || i == 1;
    case ESC_WIRE_STOPPED:
        return i == 1 || (i == 0 && !m->f.stopped);
    case ESC_WIRE_SESSION:
        if ((m->f.rd.flags & LINK_EW_F_ERASED) != 0u) {
            return i == 0;
        }
        return i == 0 || i == 1
               || (i == 2 && (m->f.rd.flags & LINK_EW_F_WRITABLE) != 0u);
    case ESC_WIRE_PIN_HELD:
        return i == 2;
    case ESC_WIRE_OTHER:
    case ESC_WIRE_NOT_BACK:
        return i == 0;
    default:
        return false;
    }
}

/**
 * @brief A press on the rows of the connect page or the session.
 * @param evt The event.
 */
static void down_rows(const touch_event_t *evt)
{
    const int x = evt->point.x;
    const int y = evt->point.y;
    const ewp_stage_t st = ewp_stage();

    if (st == ESC_WIRE_CONNECT) {
        const bool hand = ewp_s.power == (uint8_t)LINK_ESC_BY_HAND;

        for (int i = 0; i < EWP_ROWS; ++i) {
            /* BY HAND has no voltage, limit or off time of this bench's. */
            if (hand && (i == 2 || i == 3 || i == 5)) {
                continue;
            }
            /* TARGET with nothing to choose is drawn dimmed and takes no tap. */
            if (i == 0 && ewp_s.target_count == 0u) {
                continue;
            }
            if (gfx_rect_contains(ewp_value_rect(i), x, y)) {
                take(evt, EWP_P_CONNECT_ROW, i);
                return;
            }
        }
        return;
    }
    if (st != ESC_WIRE_SESSION) {
        return;
    }
    for (int i = 0; i < ewp_s.tabs.count; ++i) {
        if (gfx_rect_contains(ewp_s.tabs.rect[i], x, y)) {
            take(evt, EWP_P_TAB, -1);
            (void)ui_tabs_event(&ewp_s.tabs, evt);
            return;
        }
    }
    for (int i = 0; i < EWP_ROWS * EWP_COLS; ++i) {
        ewp_row_t r;

        if (ewp_row(ewp_s.tabs.selected, i, &r) && ewp_row_live(&r)
            && gfx_rect_contains(ewp_value_rect(i), x, y)) {
            take(evt, EWP_P_ROW, i);
            return;
        }
    }
}

/**
 * @brief What a hold says it does.
 * @return Its hint.
 */
static ui_text_id_t hold_hint(void)
{
    switch (ewp_s.page) {
    case EWP_PAGE_WRITE:
        return TX_HOLD_HINT_WRITE;
    case EWP_PAGE_LEAVE:
        return TX_HOLD_HINT_LEAVE;
    case EWP_PAGE_RELEASE:
        return TX_EW_HINT_RELEASE;
    case EWP_PAGE_RESTORE:
        return TX_EW_HINT_RESTORE;
    case EWP_PAGE_NO_BACKUP:
        return TX_EW_HINT_NO_BACKUP;
    case EWP_PAGE_DELETE:
        return TX_EW_HINT_DELETE;
    case EWP_PAGE_READ:
        return TX_EW_HINT_READ;
    default:
        return ewp_stage() == ESC_WIRE_PIN_HELD ? TX_EW_HOLD_ENTER : TX_EW_HOLD_CONNECT;
    }
}

/**
 * @brief A press on BACK or the action row.
 * @param evt The event.
 * @return true when one took it.
 */
static bool down_buttons(const touch_event_t *evt)
{
    const int x = evt->point.x;
    const int y = evt->point.y;

    if (gfx_rect_contains(esc_wire_panel_back_rect(), x, y)) {
        take(evt, EWP_P_BACK, -1);
        return true;
    }
    for (int i = 0; i < EWP_ACTIONS; ++i) {
        if (action_shown(i) && gfx_rect_contains(ewp_action_rect(i), x, y)) {
            take(evt, EWP_P_ACT, i);
            return true;
        }
    }
    return false;
}

/**
 * @brief A DOWN: what is under it takes the press.
 * @param evt The event.
 */
static void down(const touch_event_t *evt)
{
    const int x = evt->point.x;
    const int y = evt->point.y;

    if (ewp_abort_shows()) {
        (void)down_buttons(evt);    /* its page covers every other */
        return;
    }
    if (ewp_s.kp.open) {
        take(evt, EWP_P_KEYPAD, -1);
        (void)ui_keypad_event(&ewp_s.kp, evt, NULL);
        return;
    }
    if (ewp_s.ch_what != EWP_CH_NONE) {
        for (int i = 0; i < ewp_s.ch_count; ++i) {
            if (gfx_rect_contains(ewp_choice_rect(i), x, y)) {
                take(evt, EWP_P_CHOICE, i);
                return;
            }
        }
        if (gfx_rect_contains(ewp_choice_cancel_rect(), x, y)) {
            take(evt, EWP_P_CHOICE_CANCEL, -1);
        }
        return;
    }
    if (esc_wire_panel_hold_rect().w != 0
        && gfx_rect_contains(esc_wire_panel_hold_rect(), x, y)) {
        const char *why = ewp_hold_why();

        if (why != NULL) {
            ewp_note(why, true);        /* the button is grey */
            return;
        }
        take(evt, EWP_P_HOLD, -1);
        ewp_s.hold_down = true;
        ui_hold_begin(&ewp_s.hold, hold_hint());
        return;
    }
    if (ewp_s.page != EWP_PAGE_NONE) {
        if (gfx_rect_contains(esc_wire_panel_cancel_rect(), x, y)) {
            take(evt, EWP_P_CANCEL, -1);
        } else if (gfx_rect_contains(esc_wire_panel_next_rect(), x, y)) {
            take(evt, EWP_P_NEXT, -1);
        } else if (gfx_rect_contains(esc_wire_panel_prev_rect(), x, y)) {
            take(evt, EWP_P_PREV, -1);
        }
        return;
    }
    if (!down_buttons(evt)) {
        down_rows(evt);
    }
}

/**
 * @brief A release on what the press took.
 * @param evt The event.
 */
static void release(const touch_event_t *evt)
{
    const int x = evt->point.x;
    const int y = evt->point.y;
    const int was = ewp_s.pressed;
    const int i = ewp_s.which;
    ewp_row_t r;

    let_go();
    switch (was) {
    case EWP_P_BACK:
        if (gfx_rect_contains(esc_wire_panel_back_rect(), x, y)) {
            ewp_back();
        }
        break;
    case EWP_P_ROW:
        if (gfx_rect_contains(ewp_value_rect(i), x, y)
            && ewp_row(ewp_s.tabs.selected, i, &r) && ewp_row_live(&r)) {
            ewp_edit_open(&r);
        }
        break;
    case EWP_P_CONNECT_ROW:
        if (gfx_rect_contains(ewp_value_rect(i), x, y)) {
            ewp_connect_row(i);
        }
        break;
    case EWP_P_ACT:
        if (gfx_rect_contains(ewp_action_rect(i), x, y)) {
            action(i);
        }
        break;
    case EWP_P_CANCEL:
        if (gfx_rect_contains(esc_wire_panel_cancel_rect(), x, y)) {
            ewp_s.page = EWP_PAGE_NONE;
        }
        break;
    case EWP_P_NEXT:
        if (gfx_rect_contains(esc_wire_panel_next_rect(), x, y)) {
            ewp_write_turn(1);
        }
        break;
    case EWP_P_PREV:
        if (gfx_rect_contains(esc_wire_panel_prev_rect(), x, y)) {
            ewp_write_turn(-1);
        }
        break;
    case EWP_P_CHOICE:
        if (gfx_rect_contains(ewp_choice_rect(i), x, y)) {
            ewp_choice_done(i);
        }
        break;
    case EWP_P_CHOICE_CANCEL:
        if (gfx_rect_contains(ewp_choice_cancel_rect(), x, y)) {
            ewp_editors_close();
        }
        break;
    default:
        break;
    }
}

/**
 * @brief The rest of the press taken.
 * @param evt The event.
 */
static void rest(const touch_event_t *evt)
{
    const bool up = evt->type == TOUCH_EVENT_UP;

    switch (ewp_s.pressed) {
    case EWP_P_KEYPAD: {
        float v = 0.0f;
        const ui_keypad_result_t r = ui_keypad_event(&ewp_s.kp, evt, &v);

        if (up) {
            let_go();
        }
        if (r == UI_KEYPAD_OK) {
            ewp_keypad_done(v);
        } else if (r == UI_KEYPAD_CANCEL) {
            ewp_editors_close();
        }
        return;
    }
    case EWP_P_TAB:
        (void)ui_tabs_event(&ewp_s.tabs, evt);
        if (up) {
            ewp_s.note[0] = '\0';
            let_go();
        }
        return;
    case EWP_P_HOLD:
        if (!up) {
            /* A finger that leaves the button abandons the hold. */
            if (!gfx_rect_contains(esc_wire_panel_hold_rect(), evt->point.x,
                                   evt->point.y)
                && ui_hold_leave(&ewp_s.hold)) {
                ewp_s.hold_down = false;
                let_go();
                ++ewp_s.rev;
            }
            return;
        }
        (void)ui_hold_end(&ewp_s.hold, evt, esc_wire_panel_hold_rect());
        ewp_s.hold_down = false;
        let_go();
        return;
    default:
        /* A press cut by the band or another finger ends here and does nothing. */
        if (touch_event_is_tap_up(evt)) {
            release(evt);
        } else if (up) {
            let_go();
        }
        return;
    }
}

/**
 * @brief ABORT pressed.  Every other press ends with it: POWER IS ON under
 *        another finger would go out on its release, after the ABORT or in
 *        its place.  So does what is open.
 */
static void abort_pressed(void)
{
    ewp_cancel();
    ewp_editors_close();
    ewp_s.page = EWP_PAGE_NONE;
    ewp_abort();
    ++ewp_s.rev;
}

void ewp_event(const touch_event_t *evt)
{
    if (evt == NULL || !ewp_s.open) {
        return;
    }
    /* ABORT on the press, whatever another finger holds: a stop waits for no one. */
    if (evt->type == TOUCH_EVENT_DOWN && ewp_safe_at(evt->point.x, evt->point.y)) {
        abort_pressed();
    } else if (ewp_s.have && evt->point.id == ewp_s.id && evt->type != TOUCH_EVENT_DOWN) {
        rest(evt);
        /* A move changes nothing shown; what a release does can change anything. */
        if (evt->type == TOUCH_EVENT_UP) {
            ++ewp_s.rev;
        }
    } else if (evt->type == TOUCH_EVENT_DOWN && !ewp_s.have) {
        down(evt);
    }
}

void ewp_tick(float dt_s)
{
    if (ewp_s.ch_what == EWP_CH_TARGET && port_name_moved(&ewp_s.port_names)) {
        ewp_editors_close();    /* its labels name other ports now */
    }
    if (ewp_s.hold_down) {
        const char *why = ewp_hold_why();

        if (why != NULL) {
            ewp_cancel();               /* a reason came under the finger */
            ewp_note(why, true);
        } else if (ui_hold_tick(&ewp_s.hold, dt_s)) {
            ewp_hold_apply();
        }
        ++ewp_s.hold_rev;
    }
    if (ui_hold_flashing(&ewp_s.hold)) {
        ui_hold_flash_step(&ewp_s.hold, dt_s);
        ++ewp_s.hold_rev;
        if (!ui_hold_flashing(&ewp_s.hold)) {
            ++ewp_s.rev;        /* the page under the flash, whole */
        }
    }
}

void ewp_cancel(void)
{
    ui_keypad_cancel_press(&ewp_s.kp);
    ui_tabs_cancel(&ewp_s.tabs);
    ui_hold_spend(&ewp_s.hold);         /* a flash under way runs on */
    ewp_s.hold_down = false;
    let_go();
    ++ewp_s.rev;
}

void ewp_back(void)
{
    if (ewp_s.kp.open || ewp_s.ch_what != EWP_CH_NONE) {
        ewp_cancel();
        ewp_editors_close();
        return;
    }
    if (ewp_s.page != EWP_PAGE_NONE) {
        ewp_s.page = EWP_PAGE_NONE;
        ++ewp_s.rev;
        return;
    }
    switch (ewp_stage()) {
    case ESC_WIRE_CONNECT:
        ewp_s.open = false;
        break;
    case ESC_WIRE_SESSION:
        ewp_page_open(EWP_PAGE_LEAVE);
        if ((ewp_s.prog.f.rd.flags & LINK_EW_F_ERASED) != 0u) {
            ewp_page_add(TR(EW_LEAVE_ERASED_1));
            ewp_page_add(ewp_s.power == (uint8_t)LINK_ESC_BY_HAND
                             ? TR(EW_LEAVE_ERASED_HAND) : TR(EW_LEAVE_ERASED_2));
            break;
        }
        if (ewp_s.prog.f.rd.fw == (uint8_t)EW_FW_E32) {
            ewp_page_add(TR(EW_LEAVE_E32));
            ewp_page_add(ewp_s.power == (uint8_t)LINK_ESC_BY_HAND
                             ? TR(EW_LEAVE_E32_HAND) : TR(EW_LEAVE_E32_SWITCHED));
        } else {
            ewp_page_add(TR(EW_LEAVE_1));
        }
        ewp_page_add(TR(EW_LEAVE_2));
        if (ewp_changed_count() > 0) {
            ewp_page_add(TR(EW_LEAVE_DRAFT));
        }
        break;
    default: {
        /* A session on its way or a stop: its own button ends it, and BACK names it. */
        const ewp_stage_t st = ewp_stage();
        char line[EWP_LINE];

        snprintf(line, sizeof(line), TR(EW_BACK_FIRST),
                 st == ESC_WIRE_STOPPED || st == ESC_WIRE_PIN_HELD ? TR(EW_CLOSE_PIN)
                 : st == ESC_WIRE_OTHER ? TR(EW_RELEASE_BTN)
                 : st == ESC_WIRE_NOT_BACK ? TR(EW_CLOSE_AGAIN)
                                           : TR(EW_ABORT));
        ewp_note(line, true);
        break;
    }
    }
    ++ewp_s.rev;
}
