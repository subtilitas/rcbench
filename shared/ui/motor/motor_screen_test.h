/**
 * @file
 * @brief The test seam of motor_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "motor_screen.h"

/**
 * @brief Gives the state of the plot's trace.
 *
 * @return the state
 */
motor_plot_state_t motor_screen_plot_state(void);

/**
 * @brief Samples in the trace, capped at UI_PLOT_HISTORY.  The plot is narrower
 *  than that, so a longer run is drawn truncated to its newest columns.
 *
 * @return the samples
 */
int motor_screen_plot_samples(void);

/**
 * @brief Whether channel @p channel's peak is drawn as a value -- 0 voltage, 1
 * current, 2 power, 3rpm: a valid reading of it has arrived since the run
 * started or the peaks were reset.  It stays drawn when the live reading
 * goes empty, as when a source stops answering mid-run and the run's peaks
 * it measured stand.
 *
 * @param channel 0 voltage, 1 current, 2 power, 3rpm
 * @return true while that peak is drawn as a value
 */
bool motor_screen_peak_shown(int channel);

/**
 * @brief The output strip a full-width session on PROGRAM shows in the strip row,
 * in place of the tabs and the output card, as one line:
 * `TARGET protocol pins   SUPPLY v V  i A   SAFE` ("ARMED" for an armed
 * bench), the target as motor_throttle_target() puts it in 26 cells, the
 * supply as it reads now (supply_screen_reading()): its voltage and current
 * with the output on, OFF, ON without both readings, "--" while it does not
 * answer.  Into @p out of @p size bytes; @p warn (may be NULL) gets whether
 * the target is a warning.  Returns the length written.
 *
 * @param out receives the line
 * @param size its size, bytes
 * @param proto the throttle's protocol
 * @param pins the throttle pins, bit n for GPIO n
 * @param known the binding is read
 * @param armed the bench is armed
 * @param warn receives whether the target is a warning; may be NULL
 * @return the length written
 */
size_t motor_output_strip(char *out, size_t size, uint8_t proto,
                          uint64_t pins, bool known, bool armed, bool *warn);

/**
 * @brief The task shown.  A tile opens LIVE; in PROGRAM's session the home
 *        tag climbs it one level (back()).
 * @return A ui_wb_task_t: LIVE or PROGRAM.
 */
int motor_screen_task(void);

/**
 * @brief Whether PROGRAM's session is shown, full width with the output strip
 *  over it.
 *
 * @return true while it is
 */
bool motor_screen_session_shown(void);

/**
 * @brief LIVE's view shown, a motor_pane_t: PLOT or TABLE.
 *
 * @return PLOT or TABLE
 */
int motor_screen_pane(void);

/**
 * @brief Whether the TARGET row takes no press now: the bench is not SAFE (an ARM
 *  held, asked or in force, or a DISARM not yet answered), or the servo
 *  programmer holds its port.
 *
 * @return true when it takes no press
 */
bool motor_screen_target_locked(void);

/** @brief Whether the SETTINGS list the footer opens shows, over the body.
 *  @return true while it does */
bool motor_screen_settings_shown(void);

/** @brief The setting the SETTINGS list's keypad types.
 *  @return The setting, -1 while the keypad is closed. */
int motor_screen_keypad_setting(void);

/**
 * @brief SETTINGS' keypad, open or closed, for a test to read what it
 *        opened with and where its keys are.
 * @return The keypad; never NULL.
 */
const ui_keypad_t *motor_screen_keypad(void);

/**
 * @brief The SETTINGS list's settings in their order.
 * @param out Takes at most @p max of them; NULL counts them.
 * @param max The room at @p out.
 * @return How many there are.
 */
int motor_settings_rows(setting_id_t *out, int max);

/**
 * @brief The heading a setting sits under.
 * @param row The setting's index among the list's settings.
 * @return A ui_text_id_t; -1 out of range.
 */
int motor_settings_heading(int row);

/**
 * @brief A setting's row in the list, headings counted.
 * @param row The setting's index among the list's settings.
 * @return The list row; -1 out of range.
 */
int motor_settings_list_row(int row);

/**
 * @brief A setting's value at the list's scroll, where a tap opens the
 *        keypad (ui_setlist_row_part()).
 * @param row The setting's index among the list's settings.
 * @return The rect in the body; empty out of range.
 */
gfx_rect_t motor_settings_box(int row);

/** @brief The SETTINGS list, for a test to read its geometry and state.
 *  @return The list. */
const struct ui_setlist *motor_settings_list(void);

/**
 * @brief Whether RENAME LOG's keyboard is open over the body.
 * @return True while it is.
 */
bool motor_screen_logname_shown(void);

/**
 * @brief Whether RENAME LOG is live: a tap opens the keyboard.
 * @return False while it is dimmed.
 */
bool motor_screen_logname_live(void);

/**
 * @brief RENAME LOG's keyboard, open or closed, for a test to read its
 *        title and text and where its keys are.
 * @return The keyboard; never NULL.
 */
const ui_textkey_t *motor_screen_logname_keyboard(void);
