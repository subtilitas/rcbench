/**
 * @file
 * @brief The test seam of kst_panel.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "kst_panel.h"

/**
 * @brief Start over: closed, no servo, nothing stored.  @p area is the
 *   overlay's.
 *
 * @param area the overlay's rectangle
 */
void kst_panel_init(gfx_rect_t area);

/** @brief The SERVO screen was entered: the model's write gate closes. */
void kst_panel_screen_entry(void);

/**
 * @brief Opens the overlay and reads the programmer's options from the
 *        settings.
 */
void kst_panel_open(void);

/**
 * @brief Changes whenever a render would show something else.
 *
 * @return a counter that changes whenever a render would show something else
 */
uint32_t kst_panel_revision(void);

/**
 * @brief Changes while a warning's button fills; kst_panel_apply_rect() is
 *   where.
 *
 * @return a counter that changes while a warning's button fills
 */
uint32_t kst_panel_hold_revision(void);

/**
 * @brief The bench is armed or asked to arm: CONNECT and every operation that
 *  sends frames are refused with KST_PROG_MSG_NEED_DISARM.  No screen
 *  takes an arm while kst_panel_holds_port(): ARM on the SERVO and MOTOR
 *  screens takes no press, and the ESC stick programmer starts no run.
 *
 * @param armed true when the bench is armed or asked to arm
 */
void kst_panel_bench_armed(bool armed);

/**
 * @brief The gate the task that owns the link module claims each START at
 *  (kst_prog_gate_set()).  Kept over kst_panel_init().  NULL for none.
 *
 * @param g the gate; NULL for none
 */
void kst_panel_gate(kst_prog_gate_t *g);

/**
 * @brief The line a rule's refusal or warning shows.
 *
 * @param rule the rule number
 * @return the line; NULL for an unknown rule
 */
const char *kst_panel_rule_text(unsigned rule);

/**
 * @brief A list's entry, 48px tall at a 56px pitch under the title; two
 *        to a row, in order, when one column above CANCEL does not hold
 *        the list, an entry wider than a column on a row of its own.
 * @param i the entry, from 0
 * @return its rectangle; empty for no such entry
 */
gfx_rect_t kst_panel_choice_rect(int i);

/** @brief A list's CANCEL, 150 x 48px at the foot's right.
 *  @return its rectangle */
gfx_rect_t kst_panel_choice_cancel_rect(void);

/** @brief A warning page's hold button, 300 x 56px at the foot's left;
 *         on the LEAVE page that lists unwritten edits up to 20px left of
 *         BACK, 380px wide on a card of 620px.
 *  @return its rectangle */
gfx_rect_t kst_panel_apply_rect(void);

/** @brief A warning page's CANCEL, 180 x 56px at the foot's right.
 *  @return its rectangle */
gfx_rect_t kst_panel_cancel_rect(void);

/**
 * @brief Gives the keypad of the overlay.
 *
 * @return the keypad
 */
ui_keypad_t *kst_panel_keypad(void);

/**
 * @brief Gives the keyboard of the overlay.
 *
 * @return the keyboard
 */
ui_textkey_t *kst_panel_textkey(void);

/**
 * @brief Line @p i of the open warning page, entry @p i of the open list; NULL
 *  past the last and while none is open.
 *
 * @param i the line or entry, from 0
 * @return the text; NULL past the last or with none open
 */
const char *kst_panel_warning_line(int i);

/**
 * @brief The level line @p i of the open warning page is drawn in: a
 *  kst_prog_level_t; KST_PROG_INFO past the last.
 *
 * @param i the line, from 0
 * @return the level
 */
int kst_panel_warning_level(int i);

/**
 * @brief The open warning page's hold button label.
 * @return the label; NULL with no page open
 */
const char *kst_panel_apply_label(void);

/**
 * @brief The open warning page's other button: BACK on the LEAVE page that
 *        lists unwritten edits, CANCEL on every other page.
 * @return the label; NULL with no page open
 */
const char *kst_panel_cancel_label(void);

/**
 * @brief Line @p i, 0 or 1, of what stands on the SERVO tab until it is dealt
 *  with; NULL where there is none.
 *
 * @param i 0 or 1
 * @return the line; NULL where there is none
 */
const char *kst_panel_standing_line(int i);

/**
 * @brief The control of the row at @p page, @p row, @p col takes a tap now.
 *
 * @param page the tab
 * @param row the row, from the top
 * @param col the column, 0 or 1
 * @return true when the control takes a tap
 */
bool kst_panel_row_live(int page, int row, int col);

/**
 * @brief Line @p i of the SERVO tab's head, beside CONNECT: 0 the port
 *        and its GPIO (`GPIO 13 PROG PORT 1`, `NO PROG PORT SET` while
 *        none is bound), 1 the supply CONNECT sets (`PD MINI  5.0V
 *        1000mA`, `5V FIXED` on the carrier, `SUPPLY AS IT IS` where the
 *        operator powers the servo).
 *
 * @param i the line, 0 or 1
 * @return the line; NULL for none
 */
const char *kst_panel_head_line(int i);

/**
 * @brief Gives an entry of the open list.
 *
 * @param i the entry, from 0
 * @return its label; NULL past the last or with no list open
 */
const char *kst_panel_choice_label(int i);

/**
 * @brief The open list's title; NULL while none is open.
 *
 * @return the title; NULL while none is open
 */
const char *kst_panel_choice_title(void);

/**
 * @brief The pages the open tab's notes take: 1 when they fit above the
 *  bottom line, the last message; a tap on the notes shows the next.
 *
 * @return the pages, at least 1
 */
int kst_panel_note_pages(void);

/**
 * @brief The notes' area, a tap on which shows the next page.
 * @return the area; empty while the notes take one page or the bottom line
 *         leaves them no row
 */
gfx_rect_t kst_panel_notes_rect(void);

/**
 * @brief The notes' page shown, from 0.
 *
 * @return the page, from 0
 */
int kst_panel_note_page(void);

/**
 * @brief The @p i-th note on the page shown, from the top; NULL past the
 *   last.
 *
 * @param i the note, from 0
 * @return its text; NULL past the last
 */
const char *kst_panel_shown_note(int i);

/**
 * @brief The lines of the last message drawn under the notes.
 *
 * @return the lines, 0 for none
 */
int kst_panel_shown_message_lines(void);
