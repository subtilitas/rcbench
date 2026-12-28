/**
 * @file
 * @brief The test seam of supply_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "supply_screen.h"

/**
 * @brief What shows.  A tile opens LIVE.
 * @return A ui_wb_task_t: UI_WB_SETTINGS while the SETTINGS list the footer
 *         opens covers the body, UI_WB_LIVE otherwise.
 */
int supply_screen_task(void);

/**
 * @brief The left text of the header strip: the supply and its pins, the
 *        answer and the rate ("PD MINI TX GPIO 12 RX GPIO 13   ONLINE
 *        38400"), 47 characters at most.  On the rbmod carrier with its
 *        input supply low (prog5v_box_input_low_mv()) the input in place of
 *        the answer and the rate: "PD MINI TX GPIO 7 RX GPIO 6   INPUT 5.1V
 *        < 15V", 50 characters at most.
 * @param out   takes the text
 * @param size  bytes at @p out
 */
void supply_screen_header_text(char *out, size_t size);

/**
 * @brief The section of the SETTINGS list in view.
 * @return 0 the limits, 1 the PD mini's heading in the pane's top half or
 *         above it, -1 with the list closed
 */
int supply_screen_settings_tab(void);

/** @brief Whether the SETTINGS list the footer opens shows, over the body.
 *  @return true while it does */
bool supply_screen_settings_shown(void);

/**
 * @brief The list row of setting @p id.
 * @param id the setting
 * @return the row, -1 for a setting the list does not hold
 */
int supply_settings_row(setting_id_t id);

/** @brief RESET PD MINI's list row: the last, on a PD mini.
 *  @return the row, -1 on the model */
int supply_settings_modreset_row(void);

/** @brief The setting the list's keypad is open for.
 *  @return the setting, -1 with no keypad open */
int supply_screen_keypad_setting(void);

/** @brief The SETTINGS list's keypad, for a test to find its keys.
 *  @return the keypad */
const ui_keypad_t *supply_settings_keypad(void);

/**
 * @brief The screen whose ON the output is, or SUPPLY_BY_NONE: off, no ON on
 *  its way, or an OFF asked since.
 *
 * @return the screen
 */
supply_by_t supply_screen_owner(void);

/**
 * @brief Whether an OFF is owed for a screen left while a port held the
 *   supply.
 *
 * @return true when one is
 */
bool supply_screen_off_owed(void);

/**
 * @brief The keypad of the set points and of SETTINGS' rows, open or
 *        closed, for a test to read what it opened with and where its
 *        keys are.
 * @return The keypad; never NULL.
 */
const ui_keypad_t *supply_screen_keypad(void);
