/**
 * @file
 * @brief The number of the problem an error text belongs to, as the page
 *        Problems and solutions gives it: "Problem 27" on the panel is
 *        "Problem 27" in the documentation and in the web help.
 *
 * help/problems/ gives each problem its number and names the texts it
 * shows; tools/problems.py writes both into ui_problems.def, and its --check
 * in CI holds the table to the source, so every number shown is one the page
 * has.  A text no problem names has no number, and nothing is shown for it.
 *
 * The alert band, the bus-fault screen and the message line of the servo,
 * ESC wire and YGE programmers show the number after their text.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stddef.h>

#include "ui_text.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The bytes ui_problem_word() needs at most, "Problem 65535". */
#define UI_PROBLEM_WORD 24

/**
 * @brief The number of the problem that names @p id.
 * @param id A text.
 * @return The number, 0 for none.
 */
unsigned ui_problem_of(ui_text_id_t id);

/**
 * @brief The number of the problem that names the text shown as @p shown:
 *        the text of the language showing whose words stand there, with
 *        anything in the place of a value.  Of several the one with the
 *        most words of its own.
 * @param shown The line as the screen shows it; NULL for none.
 * @return The number, 0 for none.
 */
unsigned ui_problem_of_line(const char *shown);

/**
 * @brief The words "Problem 27" in the language showing.
 * @param number The number; 0 gives "".
 * @param out    Takes them.
 * @param n      Bytes at @p out, UI_PROBLEM_WORD.
 */
void ui_problem_word(unsigned number, char *out, size_t n);

/**
 * @brief The number put after the text in @p buf, ` (Problem 27)`.
 * @param number The number; 0 changes nothing.
 * @param buf    The text.
 * @param n      Bytes at @p buf: the text's and UI_PROBLEM_WORD + 3.
 */
void ui_problem_append(unsigned number, char *buf, size_t n);

/**
 * @brief @p shown with its problem's number after it, `... (Problem 27)`;
 *        @p shown alone where no problem names it.
 * @param shown The line as the screen shows it.
 * @param out   Takes the line.
 * @param n     Bytes at @p out: the line's and UI_PROBLEM_WORD + 3.
 */
void ui_problem_line(const char *shown, char *out, size_t n);

#ifdef __cplusplus
}
#endif
