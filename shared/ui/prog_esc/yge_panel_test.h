/**
 * @file
 * @brief The test seam of yge_panel.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "yge_panel.h"

/**
 * @brief Sets up the model with the gate its commands are claimed at.
 * @param g The gate.
 */
void yge_panel_gate(yge_prog_gate_t *g);

/**
 * @brief Where the session is.
 * @return The stage.
 */
esc_stage_t yge_panel_stage(void);

/**
 * @brief A row's name, on the tab shown.
 * @param i The row, from 0.
 * @return The name; NULL for no such row.
 */
const char *yge_panel_row_name(int i);

/**
 * @brief A row's value, on the tab shown.
 * @param i The row, from 0.
 * @return The text, in a static buffer; NULL for no such row.
 */
const char *yge_panel_row_value(int i);

/**
 * @brief Whether a row on the tab shown is a CHECK field.
 * @param i The row, from 0.
 * @return true when a row on the tab shown is a CHECK field.
 */
bool yge_panel_row_check(int i);

/**
 * @brief Whether a row on the tab shown takes an edit.
 * @param i The row, from 0.
 * @return true when a row on the tab shown takes an edit.
 */
bool yge_panel_row_live(int i);

/**
 * @brief The footer's buttons.
 * @param i From the left, 0 to 3.
 * @return The rectangle.
 */
gfx_rect_t yge_panel_action_rect(int i);

/**
 * @brief A tab.
 * @param tab The tab, from 0.
 * @return The rectangle.
 */
gfx_rect_t yge_panel_tab_rect(int tab);

/**
 * @brief BACK.
 * @return The rectangle.
 */
gfx_rect_t yge_panel_back_rect(void);

/**
 * @brief A hold page's BACK, or a list's CANCEL.
 * @return The rectangle.
 */
gfx_rect_t yge_panel_cancel_rect(void);

/**
 * @brief A choice in the list.
 * @param i The entry.
 * @return The rectangle.
 */
gfx_rect_t yge_panel_choice_rect(int i);

/**
 * @brief A choice's label.
 * @param i The entry.
 * @return The label; NULL past the last.
 */
const char *yge_panel_choice_label(int i);

/**
 * @brief The hold page's kind: 0 none.
 * @return An index from 1 while a page shows.
 */
int yge_panel_page(void);

/**
 * @brief A hold page's line.
 * @param i The line.
 * @return The text; NULL past the last.
 */
const char *yge_panel_page_line(int i);

/**
 * @brief The keypad.
 * @return The keypad, never NULL.
 */
ui_keypad_t *yge_panel_keypad(void);

/**
 * @brief The note over the footer, or the model's message.
 * @return The text; "" for none.
 */
const char *yge_panel_message(void);

/**
 * @brief The line that names the draft's CHECK fields with their new values.
 * @return The text; "" while the draft changes none.
 */
const char *yge_panel_check_line(void);

/**
 * @brief The indices the draft changes.
 * @return Their count.
 */
int yge_panel_changed(void);

/**
 * @brief Changes when a render would show something else.
 * @return The count.
 */
uint32_t yge_panel_revision(void);
