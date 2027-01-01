/**
 * @file
 * @brief The browser simulator's wheel: a turn of a mouse wheel, or two
 *        fingers on a trackpad, moves the list under the pointer.
 *
 * The panel has no wheel.  A step moves the list's own scroll and is no
 * touch on it, so it presses nothing and changes no value.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Move what scrolls at a point of the panel: the open guide by a
 *        page, a settings list by pixels, every other list by rows.
 * @param x      the column, panel pixels
 * @param y      the line, panel pixels
 * @param px     how far the content moves up, panel pixels; negative down;
 *               0 moves nothing and asks
 * @param now_ms the panel's clock, ms
 * @return true when something there scrolls, at its end as well; false
 *         where nothing does
 */
bool sim_scroll(int x, int y, double px, uint32_t now_ms);

/**
 * @brief The whole units of @p px and what earlier steps on the same list
 *        left over.  Another list, or a turn the other way, starts at 0.
 * @param list what scrolls, by an address of its own
 * @param px   the step, panel pixels
 * @param unit the pixels of a unit: a row's pitch
 * @return the units, negative for a negative step
 */
int sim_scroll_units(const void *list, double px, int unit);

/**
 * @brief A list's first row after a step, held between its ends.
 * @param first its first row, moved
 * @param total its rows
 * @param shown the rows on screen at once
 * @param px    the step, panel pixels
 * @param pitch a row's pitch, px
 * @return true when the list has more rows than it shows
 */
bool sim_scroll_rows(int *first, int total, int shown, double px, int pitch);

/**
 * @brief LOGS: the files, the import's columns and the comparison's choice
 *        list.
 * @param x  the column, the screen's pixels
 * @param y  the line, the screen's pixels
 * @param px the step
 * @return as sim_scroll()
 */
bool sim_scroll_logs(int x, int y, double px);

/**
 * @brief FILES: the pane under the pointer, or the text viewer.
 * @param x  the column, the screen's pixels
 * @param px the step
 * @return as sim_scroll()
 */
bool sim_scroll_files(int x, double px);

#ifdef __cplusplus
}
#endif
