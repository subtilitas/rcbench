/**
 * @file
 * @brief The ESC signal-wire session's views for render_screen.c.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RENDER_ESC_WIRE_H
#define RCBENCH_RENDER_ESC_WIRE_H

#include <stdbool.h>

/**
 * @brief Poses view @p view of the session: fed by hand, with no bench behind it.
 * @param view The view's name, `motor-wire-...`.
 */
void render_esc_wire_view(const char *view);

/**
 * @brief The PD mini as a programming session has it: set to 7.40V 1.00A and
 *        answering, its output off, or on at 7.40V with 0.08A drawn.
 * @param on The output is on.
 */
void render_prog_supply(bool on);

#endif
