/**
 * @file
 * @brief The test seam of prog5v_box.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "prog5v_box.h"

/**
 * @brief The holding port to publish: the KST session's port, else the
 *        Hitec session's, else some port while either the panel or the
 *        page says one holds the supply.
 * @param kst_port   the KST session's port, 0 to 3; -1 without one
 * @param hitec_port the Hitec session's port, 0 to 3; -1 without one
 * @param some       a port holds it as the panel or the page has it
 * @return 0 to 3, PROG5V_HELD_SOME or PROG5V_HELD_NONE; a port past 3
 *         counts as none named
 */
uint8_t prog5v_box_held_port(int kst_port, int hitec_port, bool some);

/**
 * @brief Add a point of the channel's newest window to @p p unless the
 *        window is the one @p seen names.
 * @param p    the plot; nothing for NULL
 * @param seen the window last taken, updated
 * @return true when a new window arrived, a point added or not
 */
bool prog5v_box_follow(ui_plot_t *p, uint16_t *seen);

/**
 * @brief Why the button does nothing now: its one reason, which the draw
 *        greys it by and the press names.  The lock
 *        (prog5v_box_locked_why()), and for PROG 5V ON alone an input under
 *        the 15V M7 needs (prog5v_box_input_why()); PROG 5V OFF is a stop
 *        and an input refuses it never.
 * @return the text; NULL while the button acts
 */
const char *prog5v_box_on_why(void);

/**
 * @brief A line of the box, in the language showing.
 * @param line 0: `PROG PORTS 5V, GPIO 21: OFF`; 1: `5.02V  0.120A`,
 *             `--V  --A` without a reading, `HELD BY PROG PORT 1` while a
 *             port holds the supply
 * @param buf  where it goes
 * @param n    the size of @p buf, bytes
 * @return @p buf; "" while no box is shown, for no buffer
 */
const char *prog5v_box_text(int line, char *buf, size_t n);

/**
 * @brief The box's first line as prog5v_box_render() draws it: line 0 of
 *        prog5v_box_text(), and without the pin, `PROG PORTS 5V: ON`, where
 *        that and the bolt of ON end less than 4px before the button.
 * @param b    the box
 * @param buf  where it goes
 * @param n    the size of @p buf, bytes
 * @return @p buf; "" while no box is shown
 */
const char *prog5v_box_head(const prog5v_box_t *b, char *buf, size_t n);

/**
 * @brief Forget the command and the owner: a fresh start (tests, a
 *        restart of the screens).
 */
void prog5v_box_reset(void);
