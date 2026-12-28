/**
 * @file
 * @brief The test seam of hitec_panel.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "hitec_panel.h"

/**
 * @brief Start over: closed, nothing held, laid out in @p area.
 * @param area the overlay's area, body pixels
 */
void hitec_panel_init(gfx_rect_t area);

/** @brief Opens the overlay. */
void hitec_panel_open(void);

/**
 * @brief The GPIO the port the overlay names drives.
 * @return the pin, or PROG_REG_NO_PIN
 */
uint8_t hitec_panel_pin(void);

/**
 * @brief Changes whenever a render would show something else.
 * @return the revision
 */
uint32_t hitec_panel_revision(void);

/**
 * @brief Changes while a page's hold fills; hitec_panel_apply_rect() is
 *        where.
 * @return the hold's revision
 */
uint32_t hitec_panel_hold_revision(void);

/**
 * @brief The bench is armed or asked to arm: CONNECT, READ ALL and every
 *        write are refused.
 * @param armed true while it is
 */
void hitec_panel_bench_armed(bool armed);

/**
 * @brief A -/+ key of a position row while MOVE SERVO is on.
 * @param page the tab
 * @param row  the row
 * @param plus true for +
 * @return its rectangle; empty for a row with no keys now
 */
gfx_rect_t hitec_panel_step_rect(int page, int row, bool plus);

/**
 * @brief A key of the FIND STOP row on TRAVEL.
 * @param right true for RIGHT END's
 * @return its rectangle; empty while the row is not shown
 */
gfx_rect_t hitec_panel_find_rect(bool right);

/**
 * @brief The band's hint the open hold page gives a release before 2s.
 * @return its ui_text_id_t; -1 with no page open
 */
int hitec_panel_page_hint(void);

/**
 * @brief Whether the control of a row takes a tap now.
 * @param page the tab
 * @param row  the row
 * @param col  the column
 * @return true when live
 */
bool hitec_panel_row_live(int page, int row, int col);

/**
 * @brief Line @p i of the SERVO tab's head: 0 the port, the pin and the
 *        series, 1 the receive mode and the supply CONNECT asks.
 * @param i the line
 * @return the line; NULL past the last
 */
const char *hitec_panel_port_line(int i);

/**
 * @brief The notes of the tab shown, every page of them, from the top,
 *        then the bottom line's message lines.
 * @param i the line
 * @return the line; NULL past the last
 */
const char *hitec_panel_note(int i);

/**
 * @brief The rows of 10 x 20 cells a line takes, wrapped at a space to the
 *        overlay's width less 10px a side: 60 cells on SERVO's left card.
 * @param s the line
 * @return its rows, 0 for an empty line
 */
int hitec_panel_text_rows(const char *s);

/**
 * @brief Entry @p i of the open list, 48px tall at a 56px pitch: up to 5
 *        one to a line, more two to a line (sprog_list_rect()).
 * @param i the entry
 * @return its rectangle
 */
gfx_rect_t hitec_panel_choice_rect(int i);

/**
 * @brief The open list's entry @p i.
 * @param i the entry
 * @return its label; NULL past the last or with no list open
 */
const char *hitec_panel_choice_label(int i);

/**
 * @brief The open list's title.
 * @return the title; NULL with no list open
 */
const char *hitec_panel_choice_title(void);

/**
 * @brief A list's CANCEL, 150 x 48px at the foot's right.
 * @return its rectangle
 */
gfx_rect_t hitec_panel_choice_cancel_rect(void);

/**
 * @brief A hold page's button, 300 x 56px at the foot's left; on the LEAVE
 *        page that lists unwritten edits up to 20px left of BACK, 380px
 *        wide on a card of 620px.
 * @return its rectangle
 */
gfx_rect_t hitec_panel_apply_rect(void);

/**
 * @brief A hold page's CANCEL, 180 x 56px at the foot's right.
 * @return its rectangle
 */
gfx_rect_t hitec_panel_cancel_rect(void);

/**
 * @brief Line @p i of the open hold page, its title first.
 * @param i the line
 * @return the line; NULL past the last or with no page open
 */
const char *hitec_panel_page_line(int i);

/**
 * @brief The open hold page's button label.
 * @return the label; NULL with no page open
 */
const char *hitec_panel_apply_label(void);

/**
 * @brief The open hold page's other button: BACK on the LEAVE page that
 *        lists unwritten edits, CANCEL on every other page.
 * @return the label; NULL with no page open
 */
const char *hitec_panel_cancel_label(void);

/**
 * @brief The keypad.
 * @return the overlay's keypad
 */
ui_keypad_t *hitec_panel_keypad(void);

/**
 * @brief The keyboard of a new file's name.
 * @return the overlay's keyboard
 */
ui_textkey_t *hitec_panel_textkey(void);

/**
 * @brief The bottom line as drawn: the last message's lines, a warning's with
 *        its problem's number.
 * @return the text, "" for no message
 */
const char *hitec_panel_shown_bottom(void);
