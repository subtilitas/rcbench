/**
 * @file
 * @brief The test seam of esc_stick_panel.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "esc_stick_panel.h"

/**
 * @brief The stick run, under way or ended, for tests.
 *
 * @return the stick run
 */
const esc_stick_t *esc_stick_panel_stick(void);

/**
 * @brief The ESC STICK search as typed, "" for none; for tests.
 *
 * @return the search text
 */
const char *esc_stick_panel_search(void);

/**
 * @brief Whether the search's keyboard is open; for tests.
 *
 * @return true while it is open
 */
bool esc_stick_panel_typing(void);

/**
 * @brief The SETTINGS list's keypad, which a tap on a row's value opens
 *        over the list; for tests and the renderer.
 * @return The keypad, open or closed.
 */
const ui_keypad_t *esc_stick_panel_keypad(void);

/**
 * @brief The setting the SETTINGS list's open keypad types; for tests.
 * @return Its setting_id_t, or -1 while the keypad is closed.
 */
int esc_stick_panel_keypad_setting(void);

/**
 * @brief The list's row of setting @p id; for tests.
 * @param id The setting.
 * @return The row, from 0, headings counted; -1 for a setting not listed.
 */
int esc_stick_settings_row(setting_id_t id);

/**
 * @brief The list scrolled so setting @p id's row shows whole; for tests
 *        and the renderer.
 * @param id The setting; one not listed leaves the scroll.
 */
void esc_stick_settings_show(setting_id_t id);

/**
 * @brief How many profiles the list holds under the search, and the index in it
 *  of the top row shown; for tests.
 *
 * @param top receives the index of the top row shown; may be NULL
 * @return the profiles held
 */
int esc_stick_panel_listed(int *top);

/**
 * @brief The list's level; for tests.
 *
 * @return 0 the makers, 1 one maker's models
 */
int esc_stick_panel_level(void);

/**
 * @brief The maker open on level 1; for tests.
 *
 * @return the maker; "" on level 0
 */
const char *esc_stick_panel_maker(void);

/**
 * @brief The model index of the page open; for tests.
 *
 * @return the index; -1 for none
 */
int esc_stick_panel_model(void);

/**
 * @brief Maker @p i of level 0; for tests.
 *
 * @param i the maker, from 0
 * @return its name; NULL past the last
 */
const char *esc_stick_panel_maker_at(int i);

/**
 * @brief Row @p i of a maker's models; for tests.
 *
 * @param i the row, from 0
 * @param model receives the row's model index; may be NULL
 * @return the profile; NULL past the last
 */
const esc_profile_t *esc_stick_panel_row(int i, int *model);

/**
 * @brief Why row @p i of a maker's models does not run, in the language
 *  showing, or NULL when it runs or there is no such row; for tests.
 *
 * @param i the row, from 0
 * @return the reason; NULL when it runs or there is no such row
 */
const char *esc_stick_panel_row_why(int i);

/**
 * @brief The item row @p i of the page shows, as an index into the profile's
 *  items; -1 past the last.  For tests.
 *
 * @param i the row, from 0
 * @return the item's index; -1 past the last
 */
int esc_stick_panel_item_at(int i);

/**
 * @brief The warning row @p i shows while it runs: the ESC's voltage rating
 *  unknown; NULL for none.  For tests.
 *
 * @param i the row, from 0
 * @return the warning; NULL for none
 */
const char *esc_stick_panel_row_warn(int i);

/**
 * @brief The result's count of the selections made, as drawn now; for tests.
 *
 * @return the line
 */
const char *esc_stick_panel_result_head(void);

/**
 * @brief The result's line for the changes past the fourth, "" when all show;
 *         for tests.
 *
 * @return the line
 */
const char *esc_stick_panel_result_more(void);

/**
 * @brief The prompt's line on what no DONE does, as the prompt would draw it
 *  now; for tests.
 *
 * @return the line
 */
const char *esc_stick_panel_left_text(void);

/**
 * @brief The note the page shows under RUN: why a run cannot start, "" for
 *  none; for tests.
 *
 * @return the note; "" for none
 */
const char *esc_stick_panel_note(void);

/**
 * @brief The profile whose page is open, or NULL on the list; for tests.
 *
 * @return the profile; NULL on the list
 */
const esc_profile_t *esc_stick_panel_page(void);

/**
 * @brief A manual step's text in the language showing: its action_de where the
 *  profile gives one and German shows, else its English action.
 *
 * @param m the manual step
 * @return its text
 */
const char *esc_stick_panel_step_text(const esc_manual_t *m);

/**
 * @brief Why the manual steps' pop-up says its profile does not run, for the
 *  model it was opened for; NULL when it runs or no pop-up is open.  For
 *  tests.
 *
 * @return the reason; NULL when it runs or no pop-up is open
 */
const char *esc_stick_panel_hand_why(void);

/**
 * @brief The entry time the profile's page shows, ms; for tests.
 *
 * @return the time, ms
 */
uint32_t esc_stick_panel_entry_shown(void);

/**
 * @brief Whether the supply reads off now, by the rule a run holds it to: its
 *  own state off, the current at or under ESC_STICK_OFF_MA for
 *  ESC_STICK_OFF_SETTLE_MS, in a reading no older than ESC_STICK_STALE_MS.
 *  For tests.
 *
 * @return true when the supply reads off
 */
bool esc_stick_panel_supply_reads_off(void);

/**
 * @brief Whether the manual steps' pop-up is open; for tests.
 *
 * @return true while it is open
 */
bool esc_stick_panel_hand_shown(void);

/**
 * @brief What the stack light shows; for tests.
 *
 * @param red receives whether the red light shows
 * @param green receives whether the green light shows
 */
void esc_stick_panel_lights(bool *red, bool *green);

/**
 * @brief A refusal of the stick engine (esc_stick_kind(), esc_stick_check(),
 * esc_stick_start()) in the language showing; ESC_STICK_WHY_NONE reads
 * "refused".
 *
 * @param why the engine's refusal
 * @return the text in the language showing
 */
const char *esc_stick_panel_why_text(esc_stick_why_t why);

/**
 * @brief The lines @p text takes broken as the screen breaks it, in lines of
 * @p cells, one cell at least; for tests.
 *
 * @param text the text
 * @param cells a line's width in cells
 * @return the lines
 */
int esc_stick_panel_wrap_lines(const char *text, int cells);
