/**
 * @file
 * @brief The ESC signal-wire session's pages drawn.  See esc_wire_int.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "esc_wire_int.h"
#include "link_pages_esc.h"
#include "ui_theme.h"
#include "esc_wire_panel_test.h"

/** @brief The WRITE list's NEXT and PREV. */
#define TURN_W 180

/* ---------------------------------------------------------------- geometry */

gfx_rect_t esc_wire_panel_back_rect(void)
{
    return ef_back_rect(&ewp_s.t);
}

gfx_rect_t esc_wire_panel_hold_rect(void)
{
    const esc_stage_t st = ewp_stage();

    if (ewp_s.t.kp.open || ewp_s.t.ch_what != EF_CH_NONE
        || (ewp_s.t.page == EF_PAGE_NONE && st != ESC_STAGE_CONNECT
            && (st != ESC_STAGE_PIN_HELD || ewp_s.t.no_again))
        || (ewp_s.t.page == EF_PAGE_WRITE && !ewp_s.w_seen_last)) {
        return (gfx_rect_t){ 0, 0, 0, 0 };
    }
    return ef_hold_rect(&ewp_s.t);
}

gfx_rect_t esc_wire_panel_cancel_rect(void)
{
    return ef_cancel_rect(&ewp_s.t);
}

/**
 * @brief The WRITE list's turn buttons.
 * @param place 0 for PREV, 1 for NEXT.
 * @return The rectangle; empty with one page.
 */
static gfx_rect_t turn_rect(int place)
{
    if (ewp_s.t.page != EF_PAGE_WRITE || ewp_write_pages() < 2) {
        return (gfx_rect_t){ 0, 0, 0, 0 };
    }
    return (gfx_rect_t){ (int16_t)(ewp_s.t.area.x + 10 + EF_HOLD_W + 10 + place * (TURN_W + 10)),
                         (int16_t)ef_action_y(), TURN_W, EF_ACT_H };
}

gfx_rect_t esc_wire_panel_prev_rect(void)
{
    return turn_rect(0);
}

gfx_rect_t esc_wire_panel_next_rect(void)
{
    return turn_rect(1);
}

gfx_rect_t esc_wire_panel_value_rect(int i)
{
    ewp_row_t r;

    if (ewp_stage() == ESC_STAGE_CONNECT) {
        return i >= 0 && i < EWP_ROWS ? ef_value_rect(&ewp_s.t, EWP_ROWS, i)
                                      : (gfx_rect_t){ 0, 0, 0, 0 };
    }
    return ewp_row(ewp_s.t.tabs.selected, i, &r) ? ef_value_rect(&ewp_s.t, EWP_ROWS, i)
                                               : (gfx_rect_t){ 0, 0, 0, 0 };
}

gfx_rect_t esc_wire_panel_action_rect(int i)
{
    return ef_action_rect(&ewp_s.t, i);
}

gfx_rect_t esc_wire_panel_tab_rect(int tab)
{
    return ewp_s.t.tabs.rect[tab >= 0 && tab < UI_TABS_MAX ? tab : 0];
}

gfx_rect_t esc_wire_panel_choice_rect(int i)
{
    return ef_choice_rect(&ewp_s.t, i);
}

const char *esc_wire_panel_row_name(int i)
{
    ewp_row_t r;

    return ewp_row(ewp_s.t.tabs.selected, i, &r) ? ewp_row_name(&r) : NULL;
}

const char *esc_wire_panel_row_value(int i)
{
    static char s_text[32];
    ewp_row_t r;

    if (!ewp_row(ewp_s.t.tabs.selected, i, &r)) {
        return NULL;
    }
    ewp_row_text(&r, s_text, sizeof(s_text));
    return s_text;
}

const char *esc_wire_panel_choice_label(int i)
{
    return i >= 0 && i < ewp_s.t.ch_count ? ewp_s.t.ch_labels[i] : NULL;
}

int esc_wire_panel_page(void)
{
    return ewp_s.t.page;
}

const char *esc_wire_panel_page_line(int i)
{
    return i >= 0 && i < ewp_s.t.page_lines ? ewp_s.t.lines[i] : NULL;
}

bool esc_wire_panel_page_line_warns(int i)
{
    return i >= 0 && i < ewp_s.t.page_lines && ewp_s.t.line_warn[i];
}

const char *esc_wire_panel_name_line(void)
{
    static char s_text[EF_LINE];

    snprintf(s_text, sizeof(s_text), TR(EW_ID_TAG), (int)sizeof(ewp_s.prog.f.image.name),
             ewp_s.prog.f.image.name);
    return s_text;
}

const char *esc_wire_panel_music_line(void)
{
    static char s_text[sizeof(ewp_s.prog.f.image.music) + 16u];
    static char s_music[sizeof(ewp_s.prog.f.image.music)];
    const char *m = ewp_s.prog.f.image.music;
    size_t n = 0u;

    for (; n + 1u < sizeof(s_music) && m[n] != '\0'; ++n) {
        const unsigned char b = (unsigned char)m[n];

        s_music[n] = b >= 0x20u && b <= 0x7Eu ? (char)b : '?';
    }
    s_music[n] = '\0';
    snprintf(s_text, sizeof(s_text), TR(EW_ID_MUSIC), n != 0u ? s_music : "--");
    return s_text;
}

ui_keypad_t *esc_wire_panel_keypad(void)
{
    return &ewp_s.t.kp;
}

/* ------------------------------------------------------------------ pieces */

/**
 * @brief The note, or the model's message, on its line over the action row.
 * @param c The canvas.
 */
static void message_line(gfx_canvas_t *c)
{
    ef_message(c, &ewp_s.t, ewp_message_text(), ewp_message_warns());
}

/**
 * @brief A name and its value.
 * @param c     The canvas.
 * @param i     The row's place.
 * @param name  Its name.
 * @param value Its value.
 * @param live  It takes a tap.
 * @param mark  Its name in the warning colour.
 */
static void row_draw(gfx_canvas_t *c, int i, const char *name, const char *value,
                     bool live, bool mark)
{
    ef_row(c, ef_row_rect(&ewp_s.t, EWP_ROWS, i), ef_value_rect(&ewp_s.t, EWP_ROWS, i),
           name, value, live, mark ? UI_C_WARN : live ? UI_C_TEXT : UI_C_TEXT_FAINT,
           ef_pressed(&ewp_s.t, EF_P_ROW, i) || ef_pressed(&ewp_s.t, EF_P_CONNECT_ROW, i));
}

/* ------------------------------------------------------------------- pages */

/**
 * @brief A value of the connect rows as the page says it, from what CONNECT and ENTER
 *        AGAIN send.
 * @param row  Its row: 1 POWER, 2 voltage, 3 limit, 4 ENTRY HOLD, 5 OFF TIME.
 * @param out  Takes the text.
 * @param size Bytes at @p out.
 */
static void value_text(int row, char *out, size_t size)
{
    switch (row) {
    case 1:
        ef_supply_text(&ewp_s.t, EF_KP_NONE, out, size);
        break;
    case 2:
        ef_supply_text(&ewp_s.t, EF_KP_VOLT, out, size);
        break;
    case 3:
        ef_supply_text(&ewp_s.t, EF_KP_AMP, out, size);
        break;
    case 4:
        snprintf(out, size, "%lu.%lus", (unsigned long)ewp_s.hold_ms / 1000ul,
                 (unsigned long)ewp_s.hold_ms % 1000ul / 100ul);
        break;
    default:
        snprintf(out, size, "%u.%us", (unsigned)ewp_s.off_ms / 1000u,
                 (unsigned)ewp_s.off_ms % 1000u / 100u);
        break;
    }
}

const char *esc_wire_panel_value_text(int row)
{
    static char s_text[EF_LINE];

    value_text(row, s_text, sizeof(s_text));
    return s_text;
}

/**
 * @brief The rows of the session's values, in the left column.
 * @param c        The canvas.
 * @param editable They take a tap: else read-only, dimmed.
 */
static void draw_values(gfx_canvas_t *c, bool editable)
{
    static const ui_text_id_t k_name[] = { TX_EW_ROW_POWER, TX_EW_ROW_VOLT, TX_EW_ROW_AMP,
                                           TX_EW_ROW_HOLD, TX_EW_ROW_OFF };
    static char s_text[EF_LINE];
    const bool hand = ewp_s.t.power == (uint8_t)LINK_ESC_BY_HAND;
    const bool none = esc_wire_panel_target_text(s_text, sizeof(s_text));

    row_draw(c, 0, TR(EW_ROW_TARGET), s_text, editable && ewp_s.target_count != 0u, none);
    for (int row = 1; row <= 5; ++row) {
        const bool live = editable && (!hand || row == 1 || row == 4);

        value_text(row, s_text, sizeof(s_text));
        row_draw(c, row, ui_tr(k_name[row - 1]), s_text, live, false);
    }
}

/**
 * @brief The connect page: the values on the left, the warnings on the right,
 *        the hold under them.
 * @param c The canvas.
 */
static void draw_connect(gfx_canvas_t *c)
{
    static const ui_text_id_t k_warn[] = { TX_EW_WARN_PROP, TX_EW_WARN_BEC,
                                           TX_EW_WARN_SERVOS, TX_EW_WARN_SIMONK };

    ef_draw_connect(c, &ewp_s.t, TR(EW_CONNECT_TITLE), k_warn,
                    sizeof(k_warn) / sizeof(k_warn[0]));
    draw_values(c, true);
    message_line(c);
    ef_action_hold(c, &ewp_s.t, esc_wire_panel_hold_rect(), TR(EW_HOLD_CONNECT_BTN),
                   UI_ACTION_ACTIVE, ewp_hold_why() == NULL);
}

/**
 * @brief The state, the line and the count of an entry or an operation.
 * @param c The canvas.
 */
static void draw_progress(gfx_canvas_t *c)
{
    static char s_text[EF_LINE];
    const esc_link_readout_t *rd = &ewp_s.prog.f.rd;
    const int x = ewp_s.t.area.x + 40;
    int y = ewp_s.t.area.y + 90;

    ef_title(c, x, y, ewp_state_text(rd->state), UI_C_TEXT);
    y += 50;
    ewp_line_text(s_text, sizeof(s_text));
    ef_line(c, x, y, s_text, UI_C_TEXT);
    y += EF_LINE_H + 8;
    snprintf(s_text, sizeof(s_text), TR(EW_TIME_IN_STATE), (unsigned)rd->t_ms / 1000u,
             (unsigned)rd->t_ms % 1000u / 100u);
    ef_line(c, x, y, s_text, UI_C_TEXT_DIM);
    y += EF_LINE_H + 8;
    if (ewp_s.w_step != EWP_W_NONE) {
        ef_line(c, x, y, TR(EW_CARD_WAIT), UI_C_WARN);
    } else if (ewp_stage() == ESC_STAGE_ENTERING
               && ewp_s.t.power == (uint8_t)LINK_ESC_SWITCHED) {
        snprintf(s_text, sizeof(s_text), TR(EW_ENTRY_HOLD_IS),
                 (unsigned long)ewp_s.hold_ms / 1000ul,
                 (unsigned long)ewp_s.hold_ms % 1000ul / 100ul);
        ef_line(c, x, y, s_text, UI_C_TEXT_DIM);
    } else if (ewp_stage() == ESC_STAGE_HAND) {
        ef_line(c, x, y, TR(EW_HAND_NOW), UI_C_WARN);
        y += EF_LINE_H;
        ef_line(c, x, y, TR(EW_HAND_LIMIT), UI_C_TEXT_DIM);
    } else if (ewp_stage() == ESC_STAGE_RUNNING
               && (rd->flags & LINK_EW_F_WRITING) != 0u) {
        ef_line(c, x, y, TR(EW_WRITING), UI_C_WARN);
    }
    message_line(c);
    ef_action_btn(c, &ewp_s.t, 0, TR(EW_ABORT), true, true);
    if (ewp_stage() == ESC_STAGE_HAND) {
        ef_action_btn(c, &ewp_s.t, 1, TR(EW_HAND_DONE), false, true);
    }
}

/**
 * @brief The identity tab.
 * @param c The canvas.
 */
static void draw_identity(gfx_canvas_t *c)
{
    static char s_text[EF_LINE];
    const esc_link_readout_t *rd = &ewp_s.prog.f.rd;
    const esc_link_image_t *im = &ewp_s.prog.f.image;
    const bool can = (rd->flags & LINK_EW_F_WRITABLE) != 0u;
    const int x = ewp_s.t.area.x + 20;
    int y = ewp_s.t.area.y + EF_ROW_DY + 6;

    snprintf(s_text, sizeof(s_text), TR(EW_ID_FIRMWARE), ewp_fw_name(rd->fw));
    ef_line(c, x, y, s_text, UI_C_TEXT);
    y += EF_LINE_H;
    snprintf(s_text, sizeof(s_text), rd->fw == (uint8_t)EW_FW_AM
                                         || rd->fw == (uint8_t)EW_FW_E32
                                         ? TR(EW_ID_REVISION) : TR(EW_ID_LAYOUT),
             (unsigned)rd->layout);
    ef_line(c, x, y, s_text, UI_C_TEXT);
    y += EF_LINE_H;
    if (rd->fw == (uint8_t)EW_FW_S || rd->fw == (uint8_t)EW_FW_BJ) {
        snprintf(s_text, sizeof(s_text), TR(EW_ID_VERSION), (unsigned)im->page[0],
                 (unsigned)im->page[1]);
        ef_line(c, x, y, s_text, UI_C_TEXT);
        y += EF_LINE_H;
        snprintf(s_text, sizeof(s_text), TR(EW_ID_SIGNATURE), (unsigned)rd->signature);
        ef_line(c, x, y, s_text, UI_C_TEXT);
        y += EF_LINE_H;
        snprintf(s_text, sizeof(s_text), TR(EW_ID_TAG), 16, (const char *)&im->page[0x40]);
        ef_line(c, x, y, s_text, UI_C_TEXT);
        y += EF_LINE_H;
        snprintf(s_text, sizeof(s_text), TR(EW_ID_MCU), 16, (const char *)&im->page[0x50]);
    } else if (rd->fw == (uint8_t)EW_FW_AM) {
        snprintf(s_text, sizeof(s_text), TR(EW_ID_VERSION), (unsigned)im->page[3],
                 (unsigned)im->page[4]);
        ef_line(c, x, y, s_text, UI_C_TEXT);
        y += EF_LINE_H;
        snprintf(s_text, sizeof(s_text), TR(EW_ID_BOOTLOADER), (unsigned)im->page[2]);
        ef_line(c, x, y, s_text, UI_C_TEXT);
        y += EF_LINE_H;
        snprintf(s_text, sizeof(s_text), "%s", esc_wire_panel_name_line());
    } else {
        snprintf(s_text, sizeof(s_text), "%s", esc_wire_panel_name_line());
    }
    ef_line(c, x, y, s_text, UI_C_TEXT);
    y += EF_LINE_H;
    if (rd->fw == (uint8_t)EW_FW_E32) {
        const gfx_rect_t box = { (int16_t)x, (int16_t)y,
                                 (int16_t)(ewp_s.t.area.w - 2 * (x - ewp_s.t.area.x)),
                                 EF_LINE_H };

        y += EF_LINE_H * ui_text_wrap(c, box, EF_LINE_H, esc_wire_panel_music_line(),
                                       EF_FONT, ui_theme_color(UI_C_TEXT_DIM));
    }
    y += 12;
    if (can) {
        ef_title(c, x, y, TR(EW_WRITABLE), UI_C_OK);
    } else {
        ewp_why_text(rd->why, s_text, sizeof(s_text));
        ef_title(c, x, y, TR(EW_READ_ONLY), UI_C_WARN);
        ef_line(c, x, y + 34, s_text, UI_C_WARN);
    }
    if (rd->fw == (uint8_t)EW_FW_E32) {
        ef_line(c, x, y + 60, TR(EW_E32_LEAVE_NOTE), UI_C_TEXT_DIM);
    }
}

/**
 * @brief The hex page of a layout with no field names: 16 bytes a line.
 * @param c The canvas.
 */
static void draw_hex(gfx_canvas_t *c)
{
    static char s_text[EF_LINE];
    const esc_link_image_t *im = &ewp_s.prog.f.image;
    const int x = ewp_s.t.area.x + 20;
    int y = ewp_s.t.area.y + EF_ROW_DY;

    for (unsigned at = 0u; at < im->len && at < 16u * 15u; at += 16u) {
        size_t n = (size_t)snprintf(s_text, sizeof(s_text), "%02X:", at);

        for (unsigned i = 0u; i < 16u && at + i < im->len; ++i) {
            n += (size_t)snprintf(s_text + n, sizeof(s_text) - n, " %02X",
                                  (unsigned)im->page[at + i]);
        }
        ef_line(c, x, y, s_text, UI_C_TEXT_DIM);
        y += 22;
    }
}

/**
 * @brief The session: tabs, rows, one line of messages and the actions.
 * @param c The canvas.
 */
static void draw_session(gfx_canvas_t *c)
{
    const esc_link_readout_t *rd = &ewp_s.prog.f.rd;
    const bool erased = (rd->flags & LINK_EW_F_ERASED) != 0u;

    ui_tabs_render(&ewp_s.t.tabs, c);
    ef_back_btn(c, &ewp_s.t);
    if (ewp_s.t.tabs.selected == 0) {
        draw_identity(c);
    } else if (!ewp_has_rows()) {
        draw_hex(c);
    } else {
        static char s_text[32];

        for (int i = 0; i < EWP_ROWS * EWP_COLS; ++i) {
            ewp_row_t r;

            if (ewp_row(ewp_s.t.tabs.selected, i, &r)) {
                const size_t at = ewp_row_changed(&r) ? sizeof(UI_STAR) - 1u : 0u;
                memcpy(s_text, UI_STAR, sizeof(UI_STAR));
                ewp_row_text(&r, s_text + at, sizeof(s_text) - at);
                row_draw(c, i, ewp_row_name(&r), s_text, ewp_row_live(&r), false);
            }
        }
    }
    message_line(c);
    if (erased) {
        ef_action_btn(c, &ewp_s.t, 0, TR(EW_RESTORE_BTN), false, true);
        return;
    }
    ef_action_btn(c, &ewp_s.t, 0, TR(EW_READ), false, true);
    ef_action_btn(c, &ewp_s.t, 1, TR(EW_FILES), false, true);
    if ((rd->flags & LINK_EW_F_WRITABLE) != 0u) {
        static char s_write[40];

        snprintf(s_write, sizeof(s_write), TR(EW_WRITE_N),
                 (unsigned)ewp_changed_count());
        ef_action_btn(c, &ewp_s.t, 2, s_write, false, ewp_changed_count() > 0);
    }
}

/**
 * @brief A hold page: its title, its lines, the red hold and CANCEL.
 * @param c The canvas.
 */
static void draw_page(gfx_canvas_t *c)
{
    const char *title;
    const char *apply;

    switch (ewp_s.t.page) {
    case EF_PAGE_WRITE:
        title = TR(EW_PAGE_WRITE);
        apply = TR(EW_HOLD_WRITE);
        break;
    case EF_PAGE_NO_BACKUP:
        title = TR(EW_PAGE_NO_BACKUP);
        apply = TR(EW_HOLD_NO_BACKUP);
        break;
    case EF_PAGE_LEAVE:
        title = TR(EW_PAGE_LEAVE);
        apply = TR(EW_HOLD_LEAVE);
        break;
    case EF_PAGE_RELEASE:
        title = TR(EW_PAGE_RELEASE);
        apply = TR(EW_HOLD_RELEASE);
        break;
    case EF_PAGE_DELETE:
        title = TR(EW_PAGE_DELETE);
        apply = TR(EW_HOLD_DELETE);
        break;
    case EF_PAGE_READ:
        title = TR(EW_READ);
        apply = TR(EW_HOLD_READ);
        break;
    default:
        title = TR(EW_RESTORE_BTN);
        apply = TR(EW_HOLD_RESTORE);
        break;
    }
    const int pages = ewp_s.t.page == EF_PAGE_WRITE ? ewp_write_pages() : 1;
    char head[EF_LINE];

    if (pages > 1) {
        snprintf(head, sizeof(head), TR(EW_WRITE_PAGE_OF), title,
                 (unsigned)ewp_s.w_page + 1u, (unsigned)pages);
    } else {
        snprintf(head, sizeof(head), "%s", title);
    }
    ef_draw_page(c, &ewp_s.t, head);
    /* A page's own lines are what stands: only a note goes under them. */
    ef_message(c, &ewp_s.t, "", false);
    if (esc_wire_panel_hold_rect().w != 0) {
        ef_question_hold(c, &ewp_s.t, apply);
    } else {
        ef_line(c, ewp_s.t.area.x + 10, ef_action_y() + 14, TR(EW_WRITE_HOLD_LATER),
                UI_C_TEXT_DIM);
    }
    if (pages > 1) {
        ui_button_font(c, esc_wire_panel_prev_rect(), TR(EW_WRITE_PREV),
                       ui_theme_color(UI_C_PANEL_HI), ef_pressed(&ewp_s.t, EF_P_PREV, -1),
                       ewp_s.w_page > 0, EF_FONT);
        ui_button_font(c, esc_wire_panel_next_rect(), TR(EW_WRITE_NEXT),
                       ui_theme_color(UI_C_PANEL_HI), ef_pressed(&ewp_s.t, EF_P_NEXT, -1),
                       ewp_s.w_page < pages - 1, EF_FONT);
    }
    ef_page_cancel(c, &ewp_s.t);
}

/**
 * @brief A pin held with nothing going on: what ENTER AGAIN would send, read-only, the
 *        hold under it and PIN BACK.
 * @param c The canvas.
 */
static void draw_pin_held(gfx_canvas_t *c)
{
    static char s_text[EF_LINE];

    ef_back_btn(c, &ewp_s.t);
    ewp_line_text(s_text, sizeof(s_text));
    /* The values are what ENTER AGAIN would send: with none to send, none
     * show. */
    if (ewp_s.t.no_again) {
        ef_draw_spent(c, &ewp_s.t, s_text);
    } else {
        draw_values(c, false);
        ef_draw_again(c, &ewp_s.t, s_text, TR(EW_HELD_1));
        ef_action_hold(c, &ewp_s.t, esc_wire_panel_hold_rect(), TR(EW_HOLD_ENTER_BTN),
                       UI_ACTION_ACTIVE, ewp_hold_why() == NULL);
    }
    message_line(c);
    ef_action_btn(c, &ewp_s.t, 2, TR(EW_CLOSE_PIN), false, true);
}

void ewp_render(gfx_canvas_t *c)
{
    const esc_stage_t st = ewp_stage();

    ef_draw_begin(c, &ewp_s.t);
    if (ef_stage_aborts(st)) {
        draw_progress(c);       /* ABORT covers whatever is open */
    } else if (ewp_s.t.kp.open) {
        if (ewp_s.t.kp_what == EF_KP_ROW) {
            ef_line(c, ewp_s.t.area.x + 10, ewp_s.t.area.y + 4,
                    ewp_help_text(&ewp_s.edit), UI_C_TEXT_DIM);
        }
        ui_keypad_render(&ewp_s.t.kp, c);
    } else if (ewp_s.t.ch_what != EF_CH_NONE) {
        ef_draw_choice(c, &ewp_s.t, ewp_help_text(&ewp_s.edit));
    } else if (ewp_s.t.page != EF_PAGE_NONE) {
        draw_page(c);
    } else if (st == ESC_STAGE_CONNECT) {
        draw_connect(c);
    } else if (st == ESC_STAGE_SESSION) {
        draw_session(c);
    } else if (st == ESC_STAGE_PIN_HELD) {
        draw_pin_held(c);
    } else {
        static char line[EF_LINE];

        ewp_line_text(line, sizeof(line));
        ef_draw_held(c, &ewp_s.t, st, line, ewp_s.prog.f.stopped);
        message_line(c);
    }
    ef_draw_end(c, &ewp_s.t);
}
