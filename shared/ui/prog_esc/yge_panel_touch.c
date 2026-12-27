/**
 * @file
 * @brief Programming for YGE ESCs: the presses.  One at a time, a tap acts
 *        on its release, ABORT on the press.  See yge_panel_int.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>

#include "link_pages_yge.h"
#include "yge_panel_int.h"

/** @brief The places of the footer. */
#define YGP_ACTIONS 4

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
        return ef_back_rect(&ygp_s.t);
    case EF_P_ROW:
    case EF_P_CONNECT_ROW:
        return yge_panel_value_rect(i);
    case EF_P_ACT:
        return ef_action_rect(&ygp_s.t, i);
    case EF_P_HOLD:
        return yge_panel_hold_rect();
    case EF_P_CHOICE:
        return ef_choice_rect(&ygp_s.t, i);
    default:
        return ef_cancel_rect(&ygp_s.t);
    }
}

/**
 * @brief The press taken.  A button is the operator's next action, so what
 *        the screen said goes; a press inside an open keypad is not on one
 *        yet.
 * @param evt  The event.
 * @param what What it is on.
 * @param i    Its row.
 */
static void take(const touch_event_t *evt, int what, int i)
{
    if (what != EF_P_KEYPAD) {
        ygp_words_clear();
    }
    ef_press(&ygp_s.t, evt, what, i, press_rect(what, i));
}

bool ygp_safe_at(int x, int y)
{
    return ef_safe_at(&ygp_s.t, ygp_stage(), x, y);
}

void ygp_leave(void)
{
    const int n = ygp_changed_count();

    if (n == 0) {
        (void)yge_prog_leave(&ygp_s.prog);
        ++ygp_s.t.rev;
        return;
    }
    char line[EF_LINE];

    ef_page_open(&ygp_s.t, EF_PAGE_LEAVE);
    snprintf(line, sizeof(line), TR(YG_LEAVE_EDITS), (unsigned)n);
    ef_page_add(&ygp_s.t, line);
    ygp_page_changes();
}

/**
 * @brief READ AGAIN: at once with no edits, else its page.
 */
static void read_again(void)
{
    if (ygp_changed_count() == 0) {
        (void)yge_prog_read(&ygp_s.prog);
        return;
    }
    ef_page_open(&ygp_s.t, EF_PAGE_READ);
    ef_page_add(&ygp_s.t, TR(EW_LEAVE_DRAFT));
    ef_page_add(&ygp_s.t, TR(EW_READ_1));
}

/**
 * @brief The button @p i of the session's button row tapped.
 * @param i The button.
 */
static void session_action(int i)
{
    if (i == 0) {
        read_again();
    } else if (i == 1) {
        if (ygp_card_busy()) {
            ef_note(&ygp_s.t, TR(YG_CARD_BUSY), true);
        } else {
            ygp_s.files_first = 0u;
            ygp_files_open();
        }
    } else {
        ygp_leave();            /* 3: action_shown() takes no other */
    }
}

/**
 * @brief A button of the button row tapped.
 * @param i The button.
 */
static void action(int i)
{
    yge_prog_t *m = &ygp_s.prog;
    const esc_stage_t st = ygp_stage();
    char pin[EF_LINE];

    if (st == ESC_STAGE_SESSION) {
        session_action(i);
        return;
    }
    switch (ef_action_of(st, m->f.stopped, i)) {
    case EF_ACT_HAND_DONE:
        (void)yge_prog_hand_done(m);
        break;
    case EF_ACT_CLEAR:
        (void)yge_prog_clear(m);
        break;
    case EF_ACT_CLOSE:
        (void)yge_prog_close(m);
        break;
    case EF_ACT_RELEASE:
        (void)yge_panel_target_text(pin, sizeof(pin));
        ef_ask_release(&ygp_s.t, pin);
        break;
    default:
        break;
    }
}

/**
 * @brief Whether the footer's button @p i takes a tap, as the stage draws it.
 *        ABORT acts on its press, and WRITE n VALUES is the hold's.
 * @param i The button.
 * @return true for one that does.
 */
static bool action_shown(int i)
{
    const esc_stage_t st = ygp_stage();

    if (st == ESC_STAGE_SESSION) {
        return i == 0 || i == 1 || i == 3;
    }
    return ef_action_of(st, ygp_s.prog.f.stopped, i) != EF_ACT_NONE;
}

/**
 * @brief A press on the rows of the CONNECT page or of a tab.
 * @param evt The event.
 */
static void down_rows(const touch_event_t *evt)
{
    const int x = evt->point.x;
    const int y = evt->point.y;
    const esc_stage_t st = ygp_stage();

    if (st == ESC_STAGE_CONNECT) {
        const bool hand = ygp_s.t.power == (uint8_t)LINK_YGE_BY_HAND;

        for (int i = 0; i < YGP_C_ROWS; ++i) {
            /* BY HAND has no voltage and no limit of this bench's. */
            if (hand && (i == YGP_C_VOLT || i == YGP_C_AMP)) {
                continue;
            }
            if (gfx_rect_contains(yge_panel_value_rect(i), x, y)) {
                take(evt, EF_P_CONNECT_ROW, i);
                return;
            }
        }
        return;
    }
    if (st != ESC_STAGE_SESSION) {
        return;
    }
    if (ef_tab_at(&ygp_s.t, x, y)) {
        take(evt, EF_P_TAB, -1);
        return;
    }
    for (int i = 0; i < YGP_TAB_ROWS; ++i) {
        ygp_row_t r;

        if (ygp_row(ygp_s.t.tabs.selected, i, &r) && ygp_row_live(&r)
            && gfx_rect_contains(ef_value_rect(&ygp_s.t, YGP_ROWS, i), x, y)) {
            take(evt, EF_P_ROW, i);
            return;
        }
    }
}

/**
 * @brief What a hold says it does when it is let go early.
 * @return Its hint.
 */
static ui_text_id_t hold_hint(void)
{
    switch (ygp_s.t.page) {
    case EF_PAGE_LEAVE:
        return TX_HOLD_HINT_LEAVE_DROP;
    case EF_PAGE_READ:
        return TX_EW_HINT_READ;
    case EF_PAGE_RELEASE:
        return TX_EW_HINT_RELEASE;
    default:
        break;
    }
    switch (ygp_stage()) {
    case ESC_STAGE_PIN_HELD:
        return TX_EW_HOLD_ENTER;
    case ESC_STAGE_SESSION:
        return TX_HOLD_HINT_WRITE;
    default:
        return TX_HOLD_HINT_CONNECT;
    }
}

/**
 * @brief A press on BACK or the footer.
 * @param evt The event.
 * @return true when one took it.
 */
static bool down_buttons(const touch_event_t *evt)
{
    const int x = evt->point.x;
    const int y = evt->point.y;

    if (gfx_rect_contains(ef_back_rect(&ygp_s.t), x, y)) {
        take(evt, EF_P_BACK, -1);
        return true;
    }
    for (int i = 0; i < YGP_ACTIONS; ++i) {
        if (action_shown(i) && gfx_rect_contains(ef_action_rect(&ygp_s.t, i), x, y)) {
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

    if (ef_stage_aborts(ygp_stage())) {
        (void)down_buttons(evt);    /* its page covers every other */
        return;
    }
    if (ef_editor_at(&ygp_s.t, x, y, &what, &i)) {
        if (what != EF_P_NONE) {
            take(evt, what, i);
        }
        return;
    }
    if (gfx_rect_contains(yge_panel_hold_rect(), x, y)) {
        const char *why = ygp_hold_why();

        /* CONNECT and ENTER AGAIN greyed name their reason; WRITE n VALUES
         * greyed takes no press. */
        if (why != NULL) {
            ef_note(&ygp_s.t, why, true);
        } else if (yge_panel_hold_live()) {
            take(evt, EF_P_HOLD, -1);
            ef_hold_begin(&ygp_s.t, hold_hint());
        }
        return;
    }
    if (ygp_s.t.page != EF_PAGE_NONE) {
        if (gfx_rect_contains(ef_cancel_rect(&ygp_s.t), x, y)) {
            take(evt, EF_P_CANCEL, -1);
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
    ygp_row_t r;

    switch (what) {
    case EF_P_BACK:
        ygp_back();
        break;
    case EF_P_ROW:
        if (ygp_row(ygp_s.t.tabs.selected, i, &r) && ygp_row_live(&r)) {
            ygp_edit_open(&r);
        }
        break;
    case EF_P_CONNECT_ROW:
        ygp_connect_row(i);
        break;
    case EF_P_ACT:
        action(i);
        break;
    case EF_P_CHOICE:
        ygp_choice_done(i);
        break;
    default:
        break;
    }
}

void ygp_event(const touch_event_t *evt)
{
    float v = 0.0f;

    if (evt == NULL || !ygp_s.t.open) {
        return;
    }
    switch (ef_event(&ygp_s.t, evt, ygp_stage(), yge_panel_hold_rect(), &v)) {
    case EF_DID_ABORT:
        yge_prog_abort(&ygp_s.prog);
        break;
    case EF_DID_DOWN:
        down(evt);
        break;
    case EF_DID_TAP:
        tapped(ygp_s.t.tapped, ygp_s.t.which);
        break;
    case EF_DID_NUMBER:
        ygp_keypad_done(v);
        break;
    default:
        break;
    }
}

void ygp_tick(float dt_s)
{
    if (ef_tick(&ygp_s.t, dt_s, ygp_s.t.hold_down ? ygp_hold_why() : NULL)) {
        ygp_hold_apply();
    }
}

void ygp_back(void)
{
    const esc_stage_t st = ygp_stage();

    if (ef_back(&ygp_s.t)) {
        return;
    }
    if (st == ESC_STAGE_CONNECT) {
        ygp_s.t.open = false;
    } else if (st == ESC_STAGE_SESSION) {
        ygp_leave();
    } else {
        ef_back_says(&ygp_s.t, st);
    }
    ++ygp_s.t.rev;
}
