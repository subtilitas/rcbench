/**
 * @file
 * @brief The test seam of esc_wire_panel.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "esc_wire_panel.h"

/**
 * @brief Sets up the model with the gate its commands are claimed at.
 * @param g The gate.
 */
void esc_wire_panel_gate(esc_prog_gate_t *g);

/**
 * @brief What can be programmed, from the binding as read.
 * @param t     The outputs.
 * @param n     Their count, at most ESC_WIRE_TARGETS.
 * @param known Whether the binding was read.
 */
void esc_wire_panel_set_targets(const esc_wire_target_t *t, unsigned n, bool known);

/**
 * @brief Where the session is.
 * @return The stage.
 */
esc_stage_t esc_wire_panel_stage(void);

/**
 * @brief A row's value, on the tab shown.
 * @param i The row, from 0.
 * @return The rectangle a tap takes; all 0 for no such row.
 */
gfx_rect_t esc_wire_panel_value_rect(int i);

/**
 * @brief A row's name, on the tab shown.
 * @param i The row, from 0.
 * @return The name; NULL for no such row.
 */
const char *esc_wire_panel_row_name(int i);

/**
 * @brief A row's value, on the tab shown.
 * @param i The row, from 0.
 * @return The text, in a static buffer; NULL for no such row.
 */
const char *esc_wire_panel_row_value(int i);

/**
 * @brief The action row's buttons.
 * @param i From the left, 0 to 3.
 * @return The rectangle.
 */
gfx_rect_t esc_wire_panel_action_rect(int i);

/**
 * @brief A tab.
 * @param tab The tab, from 0.
 * @return The rectangle.
 */
gfx_rect_t esc_wire_panel_tab_rect(int tab);

/**
 * @brief BACK.
 * @return The rectangle.
 */
gfx_rect_t esc_wire_panel_back_rect(void);

/**
 * @brief The hold page's CANCEL.
 * @return The rectangle.
 */
gfx_rect_t esc_wire_panel_cancel_rect(void);

/**
 * @brief A choice in the list.
 * @param i The entry.
 * @return The rectangle.
 */
gfx_rect_t esc_wire_panel_choice_rect(int i);

/**
 * @brief A choice's label.
 * @param i The entry.
 * @return The label; NULL past the last.
 */
const char *esc_wire_panel_choice_label(int i);

/**
 * @brief The hold page's kind: 0 none.
 * @return An index from 1 while a page shows.
 */
int esc_wire_panel_page(void);

/**
 * @brief A hold page's line.
 * @param i The line.
 * @return The text; NULL past the last.
 */
const char *esc_wire_panel_page_line(int i);

/**
 * @brief A value of the connect and pin-held pages as they show it, from the values
 *        CONNECT and ENTER AGAIN send.
 * @param row 1 POWER, 2 voltage, 3 limit, 4 ENTRY HOLD, 5 OFF TIME.
 * @return The text.
 */
const char *esc_wire_panel_value_text(int row);

/**
 * @brief Whether a hold page's line draws in the warning colour.
 * @param i The line.
 * @return true for a second-look field.
 */
bool esc_wire_panel_page_line_warns(int i);

/**
 * @brief The identity tab's name line, every character of the name.
 * @return The text.
 */
const char *esc_wire_panel_name_line(void);

/**
 * @brief The identity tab's `music` line on ESCape32, display only.  A byte the
 *        font has not shows as `?`.
 * @return The text.
 */
const char *esc_wire_panel_music_line(void);

/**
 * @brief The keypad.
 * @return The keypad, never NULL.
 */
ui_keypad_t *esc_wire_panel_keypad(void);

/**
 * @brief The note under the rows, or the model's message.
 * @return The text.
 */
const char *esc_wire_panel_message(void);
