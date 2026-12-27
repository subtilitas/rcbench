/**
 * @file
 * @brief The ESC signal-wire session's presses: one at a time, a tap acts on its
 *        release, ABORT on the press.  See esc_wire_int.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>

#include "esc_wire_int.h"
#include "link_pages_esc.h"

/**
 * @brief Where a press shows.
 * @param what What it is on.
 * @param i    Its row.
 * @return The button.
 */
static gfx_rect_t press_rect(int what, int i)
{
    switch (what) {
    case EF_P_BACK:
        return ef_back_rect(&ewp_s.t);
    case EF_P_ROW:
    case EF_P_CONNECT_ROW:
        return ef_value_rect(&ewp_s.t, EWP_ROWS, i);
    case EF_P_ACT:
        return ef_action_rect(&ewp_s.t, i);
    case EF_P_HOLD:
        return esc_wire_panel_hold_rect();
    case EF_P_NEXT:
        return esc_wire_panel_next_rect();
    case EF_P_PREV:
        return esc_wire_panel_prev_rect();
    case EF_P_CHOICE:
        return ef_choice_rect(&ewp_s.t, i);
    default:
        return ef_cancel_rect(&ewp_s.t);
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
    if (what != EF_P_KEYPAD) {
        ewp_words_clear();
    }
    ef_press(&ewp_s.t, evt, what, i, press_rect(what, i));
}

bool ewp_safe_at(int x, int y)
{
    return ef_safe_at(&ewp_s.t, ewp_stage(), x, y);
}

/**
 * @brief The button @p i of the session's button row tapped.
 * @param i The button.
 */
static void session_action(int i)
{
    esc_prog_t *m = &ewp_s.prog;
    const uint16_t flags = m->f.rd.flags;

    if ((flags & LINK_EW_F_ERASED) != 0u) {
        if (i == 0) {
            ewp_s.files_first = 0u;
            ewp_files_open(true);
        }
    } else if (i == 0) {
        ewp_s.t.note[0] = '\0';
        if (ewp_changed_count() > 0) {
            /* The read copy takes the draft's place: asked first, as LEAVE
             * asks. */
            ef_page_open(&ewp_s.t, EF_PAGE_READ);
            ef_page_add(&ewp_s.t, TR(EW_READ_1));
            ef_page_add(&ewp_s.t, TR(EW_LEAVE_DRAFT));
        } else {
            (void)esc_prog_read(m);
        }
    } else if (i == 1) {
        ewp_s.files_first = 0u;
        ewp_files_open(false);
    } else if (i == 2 && (flags & LINK_EW_F_WRITABLE) != 0u) {
        if (ewp_card_busy()) {
            ef_note(&ewp_s.t, TR(EW_CARD_BUSY), true);
        } else if (esc_prog_backup_state(m) == ESC_PROG_BACKUP_NONE) {
            ef_note(&ewp_s.t, ewp_no_backup_text(), true);
        } else if (ewp_changed_count() > 0) {
            ewp_page_write();
        } else {
            ef_note(&ewp_s.t, TR(EW_NO_CHANGE), false);
        }
    }
}

/**
 * @brief A button of the button row tapped.
 * @param i The button.
 */
static void action(int i)
{
    esc_prog_t *m = &ewp_s.prog;
    const esc_stage_t st = ewp_stage();
    char pin[EF_LINE];

    if (st == ESC_STAGE_SESSION) {
        session_action(i);
        return;
    }
    switch (ef_action_of(st, m->f.stopped, i)) {
    case EF_ACT_HAND_DONE:
        (void)esc_prog_hand_done(m);
        break;
    case EF_ACT_CLEAR:
        (void)esc_prog_clear(m);
        break;
    case EF_ACT_CLOSE:
        (void)esc_prog_close(m);
        break;
    case EF_ACT_RELEASE:
        (void)esc_wire_panel_target_text(pin, sizeof(pin));
        ef_ask_release(&ewp_s.t, pin);
        break;
    default:
        break;
    }
}

/** @brief The places on the action row. */
#define EWP_ACTIONS 3

/**
 * @brief Whether the action row's button @p i takes a tap, as the stage draws it.
 *        ABORT acts on its press.
 * @param i The button.
 * @return true for one that does.
 */
static bool action_shown(int i)
{
    const esc_prog_t *m = &ewp_s.prog;
    const esc_stage_t st = ewp_stage();

    if (st != ESC_STAGE_SESSION) {
        return ef_action_of(st, m->f.stopped, i) != EF_ACT_NONE;
    }
    if ((m->f.rd.flags & LINK_EW_F_ERASED) != 0u) {
        return i == 0;
    }
    return i == 0 || i == 1
           || (i == 2 && (m->f.rd.flags & LINK_EW_F_WRITABLE) != 0u);
}

/**
 * @brief A press on the rows of the connect page or the session.
 * @param evt The event.
 */
static void down_rows(const touch_event_t *evt)
{
    const int x = evt->point.x;
    const int y = evt->point.y;
    const esc_stage_t st = ewp_stage();

    if (st == ESC_STAGE_CONNECT) {
        const bool hand = ewp_s.t.power == (uint8_t)LINK_ESC_BY_HAND;

        for (int i = 0; i < EWP_ROWS; ++i) {
            /* BY HAND has no voltage, limit or off time of this bench's. */
            if (hand && (i == 2 || i == 3 || i == 5)) {
                continue;
            }
            /* TARGET with nothing to choose is drawn dimmed and takes no tap. */
            if (i == 0 && ewp_s.target_count == 0u) {
                continue;
            }
            if (gfx_rect_contains(ef_value_rect(&ewp_s.t, EWP_ROWS, i), x, y)) {
                take(evt, EF_P_CONNECT_ROW, i);
                return;
            }
        }
        return;
    }
    if (st != ESC_STAGE_SESSION) {
        return;
    }
    if (ef_tab_at(&ewp_s.t, x, y)) {
        take(evt, EF_P_TAB, -1);
        return;
    }
    for (int i = 0; i < EWP_ROWS * EWP_COLS; ++i) {
        ewp_row_t r;

        if (ewp_row(ewp_s.t.tabs.selected, i, &r) && ewp_row_live(&r)
            && gfx_rect_contains(ef_value_rect(&ewp_s.t, EWP_ROWS, i), x, y)) {
            take(evt, EF_P_ROW, i);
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
    switch (ewp_s.t.page) {
    case EF_PAGE_WRITE:
        return TX_HOLD_HINT_WRITE;
    case EF_PAGE_LEAVE:
        return TX_HOLD_HINT_LEAVE;
    case EF_PAGE_RELEASE:
        return TX_EW_HINT_RELEASE;
    case EF_PAGE_RESTORE:
        return TX_EW_HINT_RESTORE;
    case EF_PAGE_NO_BACKUP:
        return TX_EW_HINT_NO_BACKUP;
    case EF_PAGE_DELETE:
        return TX_EW_HINT_DELETE;
    case EF_PAGE_READ:
        return TX_EW_HINT_READ;
    default:
        return ewp_stage() == ESC_STAGE_PIN_HELD ? TX_EW_HOLD_ENTER : TX_EW_HOLD_CONNECT;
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

    if (gfx_rect_contains(ef_back_rect(&ewp_s.t), x, y)) {
        take(evt, EF_P_BACK, -1);
        return true;
    }
    for (int i = 0; i < EWP_ACTIONS; ++i) {
        if (action_shown(i) && gfx_rect_contains(ef_action_rect(&ewp_s.t, i), x, y)) {
            take(evt, EF_P_ACT, i);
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
    int what;
    int i;

    if (ef_stage_aborts(ewp_stage())) {
        (void)down_buttons(evt);    /* its page covers every other */
        return;
    }
    if (ef_editor_at(&ewp_s.t, x, y, &what, &i)) {
        if (what != EF_P_NONE) {
            take(evt, what, i);
        }
        return;
    }
    if (gfx_rect_contains(esc_wire_panel_hold_rect(), x, y)) {
        const char *why = ewp_hold_why();

        if (why != NULL) {
            ef_note(&ewp_s.t, why, true);        /* the button is grey */
            return;
        }
        take(evt, EF_P_HOLD, -1);
        ef_hold_begin(&ewp_s.t, hold_hint());
        return;
    }
    if (ewp_s.t.page != EF_PAGE_NONE) {
        if (gfx_rect_contains(ef_cancel_rect(&ewp_s.t), x, y)) {
            take(evt, EF_P_CANCEL, -1);
        } else if (gfx_rect_contains(esc_wire_panel_next_rect(), x, y)) {
            take(evt, EF_P_NEXT, -1);
        } else if (gfx_rect_contains(esc_wire_panel_prev_rect(), x, y)) {
            take(evt, EF_P_PREV, -1);
        }
        return;
    }
    if (!down_buttons(evt)) {
        down_rows(evt);
    }
}

/**
 * @brief A tap on what the press took.
 * @param what What it is on.
 * @param i    Its row.
 */
static void tapped(int what, int i)
{
    ewp_row_t r;

    switch (what) {
    case EF_P_BACK:
        ewp_back();
        break;
    case EF_P_ROW:
        if (ewp_row(ewp_s.t.tabs.selected, i, &r) && ewp_row_live(&r)) {
            ewp_edit_open(&r);
        }
        break;
    case EF_P_CONNECT_ROW:
        ewp_connect_row(i);
        break;
    case EF_P_ACT:
        action(i);
        break;
    case EF_P_CHOICE:
        ewp_choice_done(i);
        break;
    case EF_P_NEXT:
        ewp_write_turn(1);
        break;
    case EF_P_PREV:
        ewp_write_turn(-1);
        break;
    default:
        break;
    }
}

void ewp_event(const touch_event_t *evt)
{
    float v = 0.0f;

    if (evt == NULL || !ewp_s.t.open) {
        return;
    }
    switch (ef_event(&ewp_s.t, evt, ewp_stage(), esc_wire_panel_hold_rect(), &v)) {
    case EF_DID_ABORT:
        ewp_abort();
        break;
    case EF_DID_DOWN:
        down(evt);
        break;
    case EF_DID_TAP:
        tapped(ewp_s.t.tapped, ewp_s.t.which);
        break;
    case EF_DID_NUMBER:
        ewp_keypad_done(v);
        break;
    default:
        break;
    }
}

void ewp_tick(float dt_s)
{
    if (ef_tick(&ewp_s.t, dt_s, ewp_s.t.hold_down ? ewp_hold_why() : NULL)) {
        ewp_hold_apply();
    }
}

/** @brief LEAVE's hold page. */
static void leave_ask(void)
{
    ef_page_open(&ewp_s.t, EF_PAGE_LEAVE);
    if ((ewp_s.prog.f.rd.flags & LINK_EW_F_ERASED) != 0u) {
        ef_page_add(&ewp_s.t, TR(EW_LEAVE_ERASED_1));
        ef_page_add(&ewp_s.t, ewp_s.t.power == (uint8_t)LINK_ESC_BY_HAND
                                  ? TR(EW_LEAVE_ERASED_HAND) : TR(EW_LEAVE_ERASED_2));
        return;
    }
    if (ewp_s.prog.f.rd.fw == (uint8_t)EW_FW_E32) {
        ef_page_add(&ewp_s.t, TR(EW_LEAVE_E32));
        ef_page_add(&ewp_s.t, ewp_s.t.power == (uint8_t)LINK_ESC_BY_HAND
                                  ? TR(EW_LEAVE_E32_HAND) : TR(EW_LEAVE_E32_SWITCHED));
    } else {
        ef_page_add(&ewp_s.t, TR(EW_LEAVE_1));
    }
    ef_page_add(&ewp_s.t, TR(EW_LEAVE_2));
    if (ewp_changed_count() > 0) {
        ef_page_add(&ewp_s.t, TR(EW_LEAVE_DRAFT));
    }
}

void ewp_back(void)
{
    const esc_stage_t st = ewp_stage();

    if (ef_back(&ewp_s.t)) {
        return;
    }
    if (st == ESC_STAGE_CONNECT) {
        ewp_s.t.open = false;
    } else if (st == ESC_STAGE_SESSION) {
        leave_ask();
    } else {
        ef_back_says(&ewp_s.t, st);
    }
    ++ewp_s.t.rev;
}
