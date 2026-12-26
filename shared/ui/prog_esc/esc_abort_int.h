/**
 * @file
 * @brief Where a press is ABORT on the ESC wire and YGE sessions: one
 *        condition for both.
 *
 * ABORT acts on its press.  What the session has open besides, a keypad, a
 * list or a question, is not part of the condition: a stage that shows ABORT
 * draws its own page over all of them, and ABORT ends them with the press
 * any other finger holds.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#include "gfx.h"

/**
 * @brief Whether a press at (x, y) is ABORT.
 * @param open  The session shows.
 * @param stage Its stage shows ABORT.
 * @param r     ABORT's button, in body coordinates.
 * @param x     In body coordinates.
 * @param y     In body coordinates.
 * @return true then: the press stops, whatever else is open or held.
 */
static inline bool esc_abort_at(bool open, bool stage, gfx_rect_t r, int x, int y)
{
    return open && stage && gfx_rect_contains(r, x, y);
}
