/**
 * @file
 * @brief The frame of an ESC session's screen: its geometry and the pieces both
 *        sessions draw.  See esc_frame_int.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "esc_frame_int.h"
#include "prog_registry.h"
#include "ui_problem.h"
#include "ui_theme.h"

/** @brief CANCEL's width. */
#define CANCEL_W 180
/** @brief A button's width: 4 in a row. */
#define ACT_W 243
/** @brief The gap between two buttons. */
#define ACT_GAP 10

/** @brief The render under way drew the hold's button. */
static bool s_hold_drawn;

/* ---------------------------------------------------------------- geometry */

int ef_action_y(void)
{
    return UI_KEYS_FOOT - EF_ACT_H;
}

gfx_rect_t ef_tabs_rect(const esc_frame_t *t)
{
    return (gfx_rect_t){ (int16_t)(t->area.x + 8 + EF_BACK_W + 8),
                         (int16_t)(t->area.y + EF_TAB_DY),
                         (int16_t)(t->area.w - 16 - EF_BACK_W - 8), EF_TAB_H };
}

gfx_rect_t ef_back_rect(const esc_frame_t *t)
{
    return (gfx_rect_t){ (int16_t)(t->area.x + 8), (int16_t)(t->area.y + EF_TAB_DY),
                         EF_BACK_W, EF_TAB_H };
}

gfx_rect_t ef_row_rect(const esc_frame_t *t, int rows, int i)
{
    const int w = (t->area.w - 30) / 2;
    const int col = i >= rows ? 1 : 0;
    const int row = i - col * rows;

    return (gfx_rect_t){ (int16_t)(t->area.x + 10 + col * (w + 10)),
                         (int16_t)(t->area.y + EF_ROW_DY + row * EF_PITCH),
                         (int16_t)w, EF_ROW_H };
}

gfx_rect_t ef_value_rect(const esc_frame_t *t, int rows, int i)
{
    const gfx_rect_t r = ef_row_rect(t, rows, i);

    return (gfx_rect_t){ (int16_t)(r.x + r.w - EF_VAL_W), r.y, EF_VAL_W, r.h };
}

gfx_rect_t ef_action_rect(const esc_frame_t *t, int i)
{
    return (gfx_rect_t){ (int16_t)(t->area.x + 10 + i * (ACT_W + ACT_GAP)),
                         (int16_t)ef_action_y(), ACT_W, EF_ACT_H };
}

gfx_rect_t ef_hold_rect(const esc_frame_t *t)
{
    return (gfx_rect_t){ (int16_t)(t->area.x + 10), (int16_t)ef_action_y(), EF_HOLD_W,
                         EF_ACT_H };
}

gfx_rect_t ef_choice_rect(const esc_frame_t *t, int i)
{
    const int rows = 7;
    const int cols = t->ch_count > 2 * rows ? 3 : 2;
    const int w = (t->area.w - 10 * (cols + 1)) / cols;
    const int col = i / rows;

    return (gfx_rect_t){ (int16_t)(t->area.x + 10 + col * (w + 10)),
                         (int16_t)(t->area.y + 34 + (i - col * rows) * 50),
                         (int16_t)w, UI_TAP_MIN };
}

gfx_rect_t ef_cancel_rect(const esc_frame_t *t)
{
    return (gfx_rect_t){ (int16_t)(t->area.x + t->area.w - 10 - CANCEL_W),
                         (int16_t)ef_action_y(), CANCEL_W, EF_ACT_H };
}

gfx_rect_t ef_editor_area(const esc_frame_t *t)
{
    return (gfx_rect_t){ t->area.x, (int16_t)(t->area.y + 26), t->area.w,
                         (int16_t)(t->area.h - 26) };
}

/* ------------------------------------------------------------------ pieces */

void ef_draw_begin(gfx_canvas_t *c, const esc_frame_t *t)
{
    s_hold_drawn = false;
    gfx_fill_rect(c, 0, PROG_FULL_Y, t->area.w, t->area.h, ui_theme_color(UI_C_BG));
}

void ef_draw_end(gfx_canvas_t *c, const esc_frame_t *t)
{
    if (!s_hold_drawn) {
        ui_hold_ghost(c, &t->hold);
    }
}

void ef_line(gfx_canvas_t *c, int x, int y, const char *s, ui_color_id_t col)
{
    (void)gfx_text(c, x, y, s, EF_FONT, ui_theme_color(col), 1);
}

void ef_title(gfx_canvas_t *c, int x, int y, const char *s, ui_color_id_t col)
{
    (void)gfx_text(c, x, y, s, &gfx_font_16x28, ui_theme_color(col), 1);
}

bool ef_pressed(const esc_frame_t *t, int what, int i)
{
    return t->have && t->pressed == what && (i < 0 || t->which == i);
}

void ef_action_btn(gfx_canvas_t *c, const esc_frame_t *t, int i, const char *label,
                   bool danger, bool on)
{
    ui_button_font(c, ef_action_rect(t, i), label,
                   ui_theme_color(danger ? UI_C_DANGER_FILL
                                         : UI_C_PANEL_HI),
                   ef_pressed(t, EF_P_ACT, i), on, EF_FONT);
}

void ef_message(gfx_canvas_t *c, const esc_frame_t *t, const char *s, bool warn)
{
    const bool note = t->note[0] != '\0';
    const bool bad = note ? t->note_warn : warn;
    char line[EF_LINE + UI_PROBLEM_WORD + 3];

    s = note ? t->note : s;
    if (bad) {
        ui_problem_line(s, line, sizeof(line));
        s = line;
    }
    ef_line(c, t->area.x + 10, ef_action_y() - 24, s,
            bad ? UI_C_WARN : UI_C_TEXT);
}

void ef_back_btn(gfx_canvas_t *c, const esc_frame_t *t)
{
    ui_button_font(c, ef_back_rect(t), TR(EW_BACK), ui_theme_color(UI_C_PANEL_HI),
                   ef_pressed(t, EF_P_BACK, -1), true, EF_FONT);
}

void ef_row(gfx_canvas_t *c, gfx_rect_t n, gfx_rect_t v, const char *name,
            const char *value, bool live, ui_color_id_t ink, bool down)
{
    ef_line(c, n.x, n.y + (n.h - 20) / 2, name, ink);
    ui_button_font(c, v, value, ui_theme_color(UI_C_PANEL), down, live, EF_FONT);
}

void ef_action_hold(gfx_canvas_t *c, esc_frame_t *t, gfx_rect_t r,
                    const char *label, ui_action_t next, bool live)
{
    s_hold_drawn = true;
    ui_action_hold(c, r, label, UI_ACTION_AVAILABLE, next, &t->hold, false, live,
                   EF_FONT);
}

void ef_draw_connect(gfx_canvas_t *c, const esc_frame_t *t, const char *title,
                     const ui_text_id_t *warn, size_t n)
{
    const int x = t->area.x + 10 + EF_CONNECT_W + 10;
    int y = t->area.y + EF_ROW_DY;

    ef_line(c, t->area.x + 8 + EF_BACK_W + 16, t->area.y + EF_TAB_DY + 14, title,
            UI_C_TEXT);
    ef_back_btn(c, t);
    for (size_t i = 0u; i < n; ++i) {
        const gfx_rect_t box = { (int16_t)x, (int16_t)y, (int16_t)(t->area.w - x - 8),
                                 EF_LINE_H };

        y += EF_LINE_H * ui_text_wrap(c, box, EF_LINE_H, ui_tr(warn[i]), EF_FONT,
                                      ui_theme_color(i + 1u == n ? UI_C_TEXT_DIM
                                                                 : UI_C_WARN)) + 8;
    }
}

void ef_draw_page(gfx_canvas_t *c, const esc_frame_t *t, const char *title)
{
    const int x = t->area.x + 20;

    ef_title(c, x, t->area.y + 6, title, UI_C_TEXT);
    for (int i = 0; i < t->page_lines; ++i) {
        ef_line(c, x, t->area.y + 44 + i * EF_LINE_H, t->lines[i],
                t->line_warn[i] ? UI_C_WARN : UI_C_TEXT);
    }
}

void ef_question_hold(gfx_canvas_t *c, esc_frame_t *t, const char *label)
{
    const gfx_rect_t r = ef_hold_rect(t);
    const gfx_color_t edge = ui_theme_color(UI_C_EDGE_HI);
    /* WRITE and RESTORE put values in, with a backup on the card.  The other
     * pages switch the supply off, end a session, or drop edits or a file. */
    const bool puts = t->page == EF_PAGE_WRITE || t->page == EF_PAGE_RESTORE;

    s_hold_drawn = true;
    ui_hold_button(c, r, label, ui_theme_color(UI_C_PANEL_SUNK),
                   ui_theme_color(puts ? UI_C_ACCENT : UI_C_DANGER_FILL), &t->hold,
                   false, true, EF_FONT);
    /* Neutral before the hold fills it: a red key makes something safe. */
    ui_key_frame(c, r, edge);
}

void ef_page_cancel(gfx_canvas_t *c, const esc_frame_t *t)
{
    ui_button_font(c, ef_cancel_rect(t),
                   t->page == EF_PAGE_LEAVE ? TR(SET_STAY) : TR(EW_CANCEL),
                   ui_theme_color(UI_C_PANEL_HI), ef_pressed(t, EF_P_CANCEL, -1), true,
                   EF_FONT);
}

void ef_draw_choice(gfx_canvas_t *c, const esc_frame_t *t, const char *head)
{
    if (t->ch_what == EF_CH_FIELD) {
        ef_line(c, t->area.x + 10, t->area.y + 6, head, UI_C_TEXT_DIM);
    }
    for (int i = 0; i < t->ch_count; ++i) {
        ui_button_font(c, ef_choice_rect(t, i), t->ch_labels[i],
                       ui_theme_color(UI_C_PANEL), ef_pressed(t, EF_P_CHOICE, i), true,
                       EF_FONT);
    }
    ui_button_font(c, ef_cancel_rect(t), TR(EW_CANCEL), ui_theme_color(UI_C_PANEL_HI),
                   ef_pressed(t, EF_P_CHOICE_CANCEL, -1), true, EF_FONT);
}

void ef_draw_held(gfx_canvas_t *c, const esc_frame_t *t, esc_stage_t st,
                  const char *line, bool stopped)
{
    const int x = t->area.x + 40;
    const int y = t->area.y + 90;

    ef_back_btn(c, t);
    ef_title(c, x, y,
             st == ESC_STAGE_STOPPED ? TR(EW_STOPPED_TITLE)
             : st == ESC_STAGE_OTHER ? TR(EW_OTHER_TITLE) : TR(EW_NOT_BACK_TITLE),
             UI_C_WARN);
    ef_line(c, x, y + 50, line, UI_C_TEXT);
    if (st == ESC_STAGE_STOPPED) {
        if (stopped) {
            ef_line(c, x, y + 50 + EF_LINE_H + 8, TR(EW_STOP_PIN_BACK), UI_C_WARN);
        } else {
            ef_action_btn(c, t, 0, TR(EW_CLEAR), false, true);
        }
        ef_action_btn(c, t, 1, TR(EW_CLOSE_PIN), false, true);
    } else if (st == ESC_STAGE_OTHER) {
        ef_action_btn(c, t, 0, TR(EW_RELEASE_BTN), false, true);
    } else {
        ef_action_btn(c, t, 0, TR(EW_CLOSE_AGAIN), false, true);
    }
}

void ef_draw_again(gfx_canvas_t *c, const esc_frame_t *t, const char *line,
                   const char *more)
{
    const int x = t->area.x + 10 + EF_CONNECT_W + 10;
    const int y = t->area.y + EF_ROW_DY;

    ef_title(c, x, y, TR(EW_HELD_TITLE), UI_C_WARN);
    ef_line(c, x, y + 40, line, UI_C_TEXT);
    ef_line(c, x, y + 40 + EF_LINE_H, more, UI_C_TEXT_DIM);
}

const char *ef_held_line(const esc_frame_t *t)
{
    return t->held_stop ? TR(EW_HELD_AFTER_STOP) : NULL;
}

void ef_draw_spent(gfx_canvas_t *c, const esc_frame_t *t, const char *line)
{
    const int x = t->area.x + 40;
    const int y = t->area.y + 90;

    ef_title(c, x, y, TR(EW_HELD_TITLE), UI_C_WARN);
    ef_line(c, x, y + 50, line, UI_C_TEXT);
    if (ef_held_line(t) != NULL) {
        ef_line(c, x, y + 50 + EF_LINE_H, ef_held_line(t), UI_C_WARN);
    }
}
