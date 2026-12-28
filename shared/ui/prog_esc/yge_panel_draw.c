/**
 * @file
 * @brief Programming for YGE ESCs: the pages drawn and their geometry.  See
 *        yge_panel_int.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "link_pages_yge.h"
#include "yge_panel_int.h"
#include "ui_theme.h"
#include "yge_panel_test.h"

/** @brief The button row's place of WRITE n VALUES. */
#define ACT_WRITE 2

/* ---------------------------------------------------------------- geometry */

gfx_rect_t yge_panel_back_rect(void)
{
    return ef_back_rect(&ygp_s.t);
}

/**
 * @brief A row of the CONNECT page, in the left column.
 * @param i The row, a YGP_C_*.
 * @return Its value's rectangle.
 */
static gfx_rect_t connect_value_rect(int i)
{
    return (gfx_rect_t){ (int16_t)(ygp_s.t.area.x + 10 + EF_CONNECT_W - EF_VAL_W),
                         (int16_t)(ygp_s.t.area.y + EF_ROW_DY + i * EF_PITCH),
                         EF_VAL_W, EF_ROW_H };
}

gfx_rect_t yge_panel_cancel_rect(void)
{
    return ef_cancel_rect(&ygp_s.t);
}

gfx_rect_t yge_panel_hold_rect(void)
{
    const esc_stage_t st = ygp_stage();
    const gfx_rect_t none = { 0, 0, 0, 0 };

    if (ygp_s.t.kp.open || ygp_s.t.ch_what != EF_CH_NONE) {
        return none;
    }
    if (ygp_s.t.page != EF_PAGE_NONE || st == ESC_STAGE_CONNECT
        || (st == ESC_STAGE_PIN_HELD && !ygp_s.t.no_again)) {
        return ef_hold_rect(&ygp_s.t);
    }
    if (st == ESC_STAGE_SESSION
        && (ygp_s.prog.f.rd.flags & LINK_YP_F_WRITABLE) != 0u) {
        return ef_action_rect(&ygp_s.t, ACT_WRITE);
    }
    return none;
}

bool yge_panel_hold_live(void)
{
    if (ygp_stage() != ESC_STAGE_SESSION || ygp_s.t.page != EF_PAGE_NONE) {
        return yge_panel_hold_rect().w != 0;
    }
    /* WRITE n VALUES: a change to write, the table written, the model free. */
    return yge_panel_hold_rect().w != 0 && ygp_changed_count() > 0
           && !prog_slot_busy(&ygp_s.prog.s);
}

gfx_rect_t yge_panel_value_rect(int i)
{
    ygp_row_t r;

    if (ygp_stage() == ESC_STAGE_CONNECT) {
        return i >= 0 && i < YGP_C_ROWS ? connect_value_rect(i)
                                        : (gfx_rect_t){ 0, 0, 0, 0 };
    }
    return ygp_row(ygp_s.t.tabs.selected, i, &r) ? ef_value_rect(&ygp_s.t, YGP_ROWS, i)
                                               : (gfx_rect_t){ 0, 0, 0, 0 };
}

gfx_rect_t yge_panel_action_rect(int i)
{
    return ef_action_rect(&ygp_s.t, i);
}

gfx_rect_t yge_panel_tab_rect(int tab)
{
    return ygp_s.t.tabs.rect[tab >= 0 && tab < UI_TABS_MAX ? tab : 0];
}

gfx_rect_t yge_panel_choice_rect(int i)
{
    return ef_choice_rect(&ygp_s.t, i);
}

const char *yge_panel_row_name(int i)
{
    ygp_row_t r;

    return ygp_row(ygp_s.t.tabs.selected, i, &r) ? ygp_row_name(&r) : NULL;
}

const char *yge_panel_row_value(int i)
{
    static char s_text[32];
    ygp_row_t r;

    if (!ygp_row(ygp_s.t.tabs.selected, i, &r)) {
        return NULL;
    }
    ygp_value_text(&r, ygp_s.draft[r.index], s_text, sizeof(s_text));
    return s_text;
}

bool yge_panel_row_check(int i)
{
    ygp_row_t r;

    return ygp_row(ygp_s.t.tabs.selected, i, &r) && ygp_row_check(&r);
}

bool yge_panel_row_live(int i)
{
    ygp_row_t r;

    return ygp_row(ygp_s.t.tabs.selected, i, &r) && ygp_row_live(&r);
}

/* ------------------------------------------------------------------ pieces */

/**
 * @brief The note, or the model's message, on its line over the footer.
 * @param c The canvas.
 */
static void message_line(gfx_canvas_t *c)
{
    ef_message(c, &ygp_s.t, ygp_s.says_hidden != ygp_s.prog.s.says ? ygp_message_text() : "",
               ygp_message_warns());
}

/* ------------------------------------------------------------------- pages */

/**
 * @brief The rows of the session's values, in the left column.
 * @param c        The canvas.
 * @param editable They take a tap: else read-only, dimmed.
 */
static void draw_values(gfx_canvas_t *c, bool editable)
{
    static const ui_text_id_t k_name[YGP_C_ROWS] = {
        TX_YG_ROW_PORT, TX_EW_ROW_POWER, TX_EW_ROW_VOLT, TX_EW_ROW_AMP,
        TX_YG_ROW_BOOT,
    };
    static char s_text[EF_LINE];
    const bool hand = ygp_s.t.power == (uint8_t)LINK_YGE_BY_HAND;

    for (int row = 0; row < YGP_C_ROWS; ++row) {
        const gfx_rect_t v = connect_value_rect(row);
        const gfx_rect_t n = { (int16_t)(ygp_s.t.area.x + 10), v.y,
                               (int16_t)(EF_CONNECT_W - EF_VAL_W), v.h };
        const bool live = editable
                          && (!hand || (row != YGP_C_VOLT && row != YGP_C_AMP));
        bool warn = false;

        if (row == YGP_C_PORT) {
            warn = yge_panel_target_text(s_text, sizeof(s_text));
        } else {
            ygp_connect_text(row, s_text, sizeof(s_text));
        }
        ef_row(c, n, v, ui_tr(k_name[row]), s_text, live,
                 warn ? UI_C_WARN : live ? UI_C_TEXT : UI_C_TEXT_FAINT,
                 ef_pressed(&ygp_s.t, EF_P_CONNECT_ROW, row));
    }
}

/**
 * @brief The CONNECT page: the values on the left, the warnings on the right,
 *        the hold under them.
 * @param c The canvas.
 */
static void draw_connect(gfx_canvas_t *c)
{
    static const ui_text_id_t k_warn[] = { TX_YG_WARN_PROP, TX_YG_WARN_WIRE,
                                           TX_YG_WARN_STICK, TX_YG_WARN_BATTERY };

    ef_draw_connect(c, &ygp_s.t, TR(YG_CONNECT_TITLE), k_warn,
                    sizeof(k_warn) / sizeof(k_warn[0]));
    draw_values(c, true);
    message_line(c);
    ef_action_hold(c, &ygp_s.t, yge_panel_hold_rect(), TR(EW_HOLD_CONNECT_BTN),
                   UI_ACTION_ACTIVE, ygp_hold_why() == NULL);
}

/**
 * @brief The state, the line, what the session does and the time of an entry
 *        or an operation.
 * @param c The canvas.
 */
static void draw_progress(gfx_canvas_t *c)
{
    static char s_text[EF_LINE];
    const yge_link_readout_t *rd = &ygp_s.prog.f.rd;
    const esc_stage_t st = ygp_stage();
    const int x = ygp_s.t.area.x + 40;
    int y = ygp_s.t.area.y + 90;

    ef_title(c, x, y, ygp_state_text(), UI_C_TEXT);
    y += 50;
    ygp_line_text(s_text, sizeof(s_text));
    ef_line(c, x, y, s_text, UI_C_TEXT);
    y += EF_LINE_H + 8;
    ygp_session_text(s_text, sizeof(s_text));
    if (s_text[0] != '\0') {
        ef_line(c, x, y, s_text, UI_C_TEXT);
        y += EF_LINE_H + 8;
    }
    snprintf(s_text, sizeof(s_text), TR(EW_TIME_IN_STATE), (unsigned)rd->t_ms / 1000u,
             (unsigned)rd->t_ms % 1000u / 100u);
    ef_line(c, x, y, s_text, UI_C_TEXT_DIM);
    y += EF_LINE_H + 8;
    if (yge_prog_card_waits(&ygp_s.prog)) {
        ef_line(c, x, y, TR(YG_CARD_WAIT), UI_C_WARN);
    } else if (st == ESC_STAGE_HAND) {
        ef_line(c, x, y, TR(YG_HAND_NOW), UI_C_WARN);
        y += EF_LINE_H;
        ef_line(c, x, y, TR(YG_HAND_LIMIT), UI_C_TEXT_DIM);
    } else if ((rd->flags & LINK_YP_F_WRITING) != 0u) {
        ef_line(c, x, y, TR(EW_WRITING), UI_C_WARN);
    }
    message_line(c);
    ef_action_btn(c, &ygp_s.t, 0, TR(EW_ABORT), true, true);
    if (st == ESC_STAGE_HAND) {
        ef_action_btn(c, &ygp_s.t, 1, TR(EW_HAND_DONE), false, true);
    }
}

/**
 * @brief The IDENTITY tab: type, firmware, serial, count, and whether the
 *        table is written.
 * @param c The canvas.
 */
static void draw_identity(gfx_canvas_t *c)
{
    static char s_text[EF_LINE];
    const yge_link_readout_t *rd = &ygp_s.prog.f.rd;
    const int x = ygp_s.t.area.x + 20;
    int y = ygp_s.t.area.y + EF_ROW_DY + 6;

    if ((rd->flags & LINK_YP_F_HAVE_READ) == 0u) {
        ef_line(c, x, y, TR(YG_ID_NOT_READ), UI_C_WARN);
        return;
    }
    const char *name = oy_map_type_name(rd->type);

    if (name != NULL) {
        snprintf(s_text, sizeof(s_text), TR(YG_ID_TYPE_NAME), name,
                 (unsigned)rd->type);
    } else {
        snprintf(s_text, sizeof(s_text), TR(YG_ID_TYPE), (unsigned)rd->type);
    }
    ef_line(c, x, y, s_text, UI_C_TEXT);
    y += EF_LINE_H;
    snprintf(s_text, sizeof(s_text), TR(YG_ID_FIRMWARE),
             (unsigned long)(rd->firmware / 100000ul),
             (unsigned long)(rd->firmware % 100000ul));
    ef_line(c, x, y, s_text, UI_C_TEXT);
    y += EF_LINE_H;
    snprintf(s_text, sizeof(s_text), TR(YG_ID_SERIAL), (unsigned long)rd->serial);
    ef_line(c, x, y, s_text, UI_C_TEXT);
    y += EF_LINE_H;
    snprintf(s_text, sizeof(s_text), TR(YG_ID_COUNT), (unsigned)rd->entries);
    ef_line(c, x, y, s_text, UI_C_TEXT);
    y += EF_LINE_H + 12;
    if ((rd->flags & LINK_YP_F_WRITABLE) != 0u) {
        ef_title(c, x, y, TR(EW_WRITABLE), UI_C_OK);
    } else {
        ef_title(c, x, y, TR(EW_READ_ONLY), UI_C_WARN);
        ef_line(c, x, y + 34, ygp_ro_text(rd->ro_why), UI_C_WARN);
    }
}

/**
 * @brief The rows of a field tab, and the tab's note under them.
 * @param c The canvas.
 */
static void draw_rows(gfx_canvas_t *c)
{
    static char s_text[32];
    const int tab = ygp_s.t.tabs.selected;

    for (int i = 0; i < YGP_TAB_ROWS; ++i) {
        ygp_row_t r;

        if (!ygp_row(tab, i, &r)) {
            break;
        }
        const bool live = ygp_row_live(&r);
        const ui_color_id_t ink = ygp_row_check(&r) ? UI_C_WARN
                                  : live ? UI_C_TEXT : UI_C_TEXT_FAINT;
        const size_t at = ygp_row_changed(&r) ? sizeof(UI_STAR) - 1u : 0u;

        memcpy(s_text, UI_STAR, sizeof(UI_STAR));
        ygp_value_text(&r, ygp_s.draft[r.index], s_text + at,
                       sizeof(s_text) - at);
        ef_row(c, ef_row_rect(&ygp_s.t, YGP_ROWS, i),
               ef_value_rect(&ygp_s.t, YGP_ROWS, i), ygp_row_name(&r), s_text, live, ink,
                 ef_pressed(&ygp_s.t, EF_P_ROW, i));
    }
    const int y = ef_row_rect(&ygp_s.t, YGP_ROWS, YGP_ROWS - 1).y + EF_PITCH + 4;

    if (tab == 4) {
        ef_line(c, ygp_s.t.area.x + 10, y, TR(YG_NOTE_POLES), UI_C_TEXT_DIM);
    } else if (tab == YGP_TABS - 1) {
        ef_line(c, ygp_s.t.area.x + 10, y, TR(YG_NOTE_RAW), UI_C_TEXT_DIM);
    }
}

/**
 * @brief The session: tabs, rows, the CHECK line, the message and the
 *        footer.
 * @param c The canvas.
 */
static void draw_session(gfx_canvas_t *c)
{
    static char s_text[EF_LINE];
    const bool can = (ygp_s.prog.f.rd.flags & LINK_YP_F_WRITABLE) != 0u;

    ui_tabs_render(&ygp_s.t.tabs, c);
    ef_back_btn(c, &ygp_s.t);
    if (ygp_s.t.tabs.selected == 0) {
        draw_identity(c);
    } else {
        draw_rows(c);
    }
    ygp_check_line(s_text, sizeof(s_text));
    ef_line(c, ygp_s.t.area.x + 10, ef_action_y() - 48, s_text, UI_C_WARN);
    message_line(c);
    ef_action_btn(c, &ygp_s.t, 0, TR(EW_READ), false, true);
    ef_action_btn(c, &ygp_s.t, 1, TR(EW_FILES), false, true);
    if (can) {
        snprintf(s_text, sizeof(s_text), TR(EW_WRITE_N),
                 (unsigned)ygp_changed_count());
        if (yge_panel_hold_live()) {
            ef_action_hold(c, &ygp_s.t, yge_panel_hold_rect(), s_text,
                           UI_ACTION_WAITING, ygp_hold_why() == NULL);
        } else {
            /* Greyed: no change, or a flow runs.  A press does nothing. */
            ui_button_font(c, ef_action_rect(&ygp_s.t, ACT_WRITE), s_text,
                           ui_action_fill(UI_ACTION_REFUSED), false, false,
                           EF_FONT);
        }
    }
    ef_action_btn(c, &ygp_s.t, 3, TR(YG_LEAVE), false, true);
}

/**
 * @brief A hold page: its title, its lines, the red hold and CANCEL.
 * @param c The canvas.
 */
static void draw_page(gfx_canvas_t *c)
{
    const char *title = TR(KP_LEAVE_TITLE);
    const char *apply = TR(KP_HOLD_LEAVE_DROP);

    if (ygp_s.t.page == EF_PAGE_READ) {
        title = TR(EW_READ);
        apply = TR(EW_HOLD_READ);
    } else if (ygp_s.t.page == EF_PAGE_RELEASE) {
        title = TR(EW_PAGE_RELEASE);
        apply = TR(EW_HOLD_RELEASE);
    }
    ef_draw_page(c, &ygp_s.t, title);
    ef_question_hold(c, &ygp_s.t, apply);
    ef_page_cancel(c, &ygp_s.t);
}

/**
 * @brief A pin held with nothing going on: what ENTER AGAIN would send,
 *        read-only, the hold under it and PIN BACK.
 * @param c The canvas.
 */
static void draw_pin_held(gfx_canvas_t *c)
{
    static char s_text[EF_LINE];

    ef_back_btn(c, &ygp_s.t);
    ygp_line_text(s_text, sizeof(s_text));
    /* The values are what ENTER AGAIN would send: with none to send, none
     * show. */
    if (ygp_s.t.no_again) {
        ef_draw_spent(c, &ygp_s.t, s_text);
    } else {
        draw_values(c, false);
        ef_draw_again(c, &ygp_s.t, s_text, TR(YG_HELD_1));
        ef_action_hold(c, &ygp_s.t, yge_panel_hold_rect(), TR(EW_HOLD_ENTER_BTN),
                       UI_ACTION_ACTIVE, ygp_hold_why() == NULL);
    }
    message_line(c);
    ef_action_btn(c, &ygp_s.t, 2, TR(EW_CLOSE_PIN), false, true);
}

void ygp_render(gfx_canvas_t *c)
{
    const esc_stage_t st = ygp_stage();

    ef_draw_begin(c, &ygp_s.t);
    if (ef_stage_aborts(st)) {
        draw_progress(c);       /* ABORT covers whatever is open */
    } else if (ygp_s.t.kp.open) {
        ui_keypad_render(&ygp_s.t.kp, c);
    } else if (ygp_s.t.ch_what != EF_CH_NONE) {
        ef_draw_choice(c, &ygp_s.t, ygp_row_name(&ygp_s.edit));
    } else if (ygp_s.t.page != EF_PAGE_NONE) {
        draw_page(c);
    } else if (st == ESC_STAGE_CONNECT) {
        draw_connect(c);
    } else if (st == ESC_STAGE_SESSION) {
        draw_session(c);
    } else if (st == ESC_STAGE_PIN_HELD) {
        draw_pin_held(c);
    } else {
        static char line[EF_LINE];

        ygp_line_text(line, sizeof(line));
        ef_draw_held(c, &ygp_s.t, st, line, ygp_s.prog.f.stopped);
        message_line(c);
    }
    ef_draw_end(c, &ygp_s.t);
}
