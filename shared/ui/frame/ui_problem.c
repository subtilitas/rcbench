/**
 * @file
 * @brief The number of the problem an error text belongs to
 *        (ui_problem.h), from ui_problems.def.
 *
 * SPDX-License-Identifier: MIT
 */
#include "ui_problem.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/** @brief The least characters of its own a text with values needs to be
 *         known by: a text of values alone fits any line. */
#define OWN_MIN 8

/** @brief A text and the number of its problem. */
typedef struct {
    uint16_t text;      /**< a ui_text_id_t        */
    uint16_t number;    /**< the problem's number  */
} row_t;

/** @brief The table tools/problems.py writes. */
static const row_t k_rows[] = {
/// @cond X_MACRO
#define UI_PROBLEM(text_, number_) { (uint16_t)TX_##text_, (number_) },
#include "ui_problems.def"
#undef UI_PROBLEM
/// @endcond
};

/** @brief The rows of the table. */
#define ROWS (sizeof(k_rows) / sizeof(k_rows[0]))

unsigned ui_problem_of(ui_text_id_t id)
{
    for (size_t i = 0u; i < ROWS; ++i) {
        if (k_rows[i].text == (uint16_t)id) {
            return k_rows[i].number;
        }
    }
    return 0u;
}

/**
 * @brief The conversion that starts at @p f.
 * @param f A "%" of a format.
 * @return Its characters, 0 for "%%", which stands for itself.
 */
static size_t conversion(const char *f)
{
    if (f[1] == '%') {
        return 0u;
    }
    const size_t flags = strspn(f + 1, "-+ #0123456789.*lhzjt");
    return 1u + flags + (f[1u + flags] != '\0' ? 1u : 0u);
}

/**
 * @brief Whether @p line is @p f with something in the place of each value.
 *        A mismatch goes back to the last value and gives it one character
 *        more, so the work is at most the product of the two lengths.
 * @param f    The text of the table.
 * @param line The line shown.
 * @return The characters of the text's own, 0 when the line is another.
 */
static int own_match(const char *f, const char *line)
{
    const char *back_f = NULL, *back_l = NULL;
    int own = 0, back_own = 0;

    for (;;) {
        const size_t conv = (*f == '%') ? conversion(f) : 0u;
        if (conv > 0u) {
            f += conv;
            back_f = f;
            back_l = line;
            back_own = own;
            continue;
        }
        if (*f == '\0' && *line == '\0') {
            return (back_f == NULL || own >= OWN_MIN) ? own : 0;
        }
        if (*f != '\0' && *f == *line) {
            f += (*f == '%') ? 2 : 1;
            ++line;
            ++own;
            continue;
        }
        if (back_f == NULL || *back_l == '\0') {
            return 0;
        }
        f = back_f;
        line = ++back_l;
        own = back_own;
    }
}

unsigned ui_problem_of_line(const char *shown)
{
    if (shown == NULL || shown[0] == '\0') {
        return 0u;
    }
    unsigned number = 0u;
    int most = 0;
    for (size_t i = 0u; i < ROWS; ++i) {
        const int own = own_match(ui_tr((ui_text_id_t)k_rows[i].text), shown);
        if (own > most) {
            most = own;
            number = k_rows[i].number;
        }
    }
    return number;
}

void ui_problem_word(unsigned number, char *out, size_t n)
{
    if (number == 0u) {
        (void)snprintf(out, n, "%s", "");
        return;
    }
    (void)snprintf(out, n, TR(PROBLEM_WORD), number);
}

void ui_problem_append(unsigned number, char *buf, size_t n)
{
    const size_t at = strlen(buf);
    char word[UI_PROBLEM_WORD];
    ui_problem_word(number, word, sizeof(word));
    if (word[0] != '\0' && at < n) {
        (void)snprintf(buf + at, n - at, " (%s)", word);
    }
}

void ui_problem_line(const char *shown, char *out, size_t n)
{
    (void)snprintf(out, n, "%s", shown);
    ui_problem_append(ui_problem_of_line(shown), out, n);
}
