/**
 * @file
 * @brief The number of an error's problem (ui_problem.h): the text of every
 *        row of ui_problems.def, its values filled in, gives a number in both
 *        languages; a line no problem names gives none; the most words win;
 *        the alert band has room for every alert with its number; the message
 *        line of the ESC wire and YGE pages has room for its texts with
 *        theirs.
 *
 * Cases:
 * - every_text_of_the_table_is_found_with_its_values
 * - a_line_no_problem_names_has_no_number
 * - the_line_ends_with_the_number_in_brackets
 * - an_alert_with_its_number_takes_two_rows_at_most
 * - a_message_of_the_esc_pages_fits_its_line_with_its_number
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "gfx.h"
#include "ui_problem.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "../../shared/ui/frame/ui_screen_test.h"

/** @brief The rows of the table, each with its text's name. */
static const struct {
    const char  *name;
    ui_text_id_t id;
    unsigned     number;
} k_rows[] = {
#define UI_PROBLEM(text_, number_) { #text_, TX_##text_, (number_) },
#include "ui_problems.def"
#undef UI_PROBLEM
};
#define ROWS (sizeof(k_rows) / sizeof(k_rows[0]))

/** @brief @p f with "42" in the place of each value. */
static const char *filled(const char *f)
{
    static char out[600];
    size_t n = 0u;
    while (*f != '\0' && n + 3u < sizeof(out)) {
        if (*f != '%') {
            out[n++] = *f++;
            continue;
        }
        if (f[1] == '%') {
            out[n++] = '%';
            f += 2;
            continue;
        }
        f += 1u + strspn(f + 1, "-+ #0123456789.*lhz");
        f += (*f != '\0') ? 1 : 0;
        out[n++] = '4';
        out[n++] = '2';
    }
    out[n] = '\0';
    return out;
}

/** @brief Whether some row has @p number. */
static bool in_table(unsigned number)
{
    for (size_t i = 0u; i < ROWS; ++i) {
        if (k_rows[i].number == number) {
            return true;
        }
    }
    return false;
}

/** @brief Whether row @p i's text has the same words as an earlier or later
 *         row's, in the language showing: one line, two problems. */
static bool twin(size_t i)
{
    for (size_t k = 0u; k < ROWS; ++k) {
        if (k_rows[k].number != k_rows[i].number
            && strcmp(ui_tr(k_rows[k].id), ui_tr(k_rows[i].id)) == 0) {
            return true;
        }
    }
    return false;
}

TEST_CASE(every_text_of_the_table_is_found_with_its_values)
{
    CHECK(ROWS > 300u);
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        for (size_t i = 0u; i < ROWS; ++i) {
            CHECK(k_rows[i].number > 0u);
            CHECK_EQ(ui_problem_of(k_rows[i].id), k_rows[i].number);
            const unsigned got = ui_problem_of_line(filled(ui_tr(k_rows[i].id)));
            if (got != k_rows[i].number && !(twin(i) && in_table(got))) {
                T_FAIL("%s: %u, want %u", k_rows[i].name, got,
                       k_rows[i].number);
            }
        }
    }
    ui_text_set_language((ui_lang_t)0);
}

TEST_CASE(a_line_no_problem_names_has_no_number)
{
    static const char *const lines[] = {
        "", "42", "Saved.", "STOP", "STOP is latched: hold STOP 2s to",
        "STOP is latched: hold STOP 2s to reset it. And more",
    };
    for (size_t i = 0u; i < sizeof(lines) / sizeof(lines[0]); ++i) {
        CHECK_EQ(ui_problem_of_line(lines[i]), 0u);
    }
    CHECK_EQ(ui_problem_of_line(NULL), 0u);
    CHECK_EQ(ui_problem_of(TX_BAND_SAFE), 0u);
}

TEST_CASE(the_line_ends_with_the_number_in_brackets)
{
    char want[200], got[200];
    const char *stop = ui_tr(TX_ALERT_STOP_HELD);
    snprintf(want, sizeof(want), "%s (Problem %u)", stop,
             ui_problem_of(TX_ALERT_STOP_HELD));
    ui_problem_line(stop, got, sizeof(got));
    CHECK_STR_EQ(got, want);
    ui_problem_line("Saved.", got, sizeof(got));
    CHECK_STR_EQ(got, "Saved.");
    ui_problem_word(0u, got, sizeof(got));
    CHECK_STR_EQ(got, "");
    /* A buffer too short cuts the number and writes no byte past it. */
    char tight[8] = "ERROR";
    ui_problem_append(12u, tight, sizeof(tight));
    CHECK_STR_EQ(tight, "ERROR (");
}

TEST_CASE(an_alert_with_its_number_takes_two_rows_at_most)
{
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        for (size_t i = 0u; i < ROWS; ++i) {
            if (strncmp(k_rows[i].name, "ALERT_", 6) != 0) {
                continue;
            }
            char line[640];
            ui_problem_line(filled(ui_tr(k_rows[i].id)), line, sizeof(line));
            if (ui_router_alert_rows(line) > 2) {
                T_FAIL("%s: %s", k_rows[i].name, line);
            }
        }
    }
    ui_text_set_language((ui_lang_t)0);
}

/** @brief The cells of the message line of the ESC pages: 1014px of the
 *         panel's 1024 from x 10, 10px each, less one at the right. */
#define MESSAGE_CELLS 100

TEST_CASE(a_message_of_the_esc_pages_fits_its_line_with_its_number)
{
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        for (size_t i = 0u; i < ROWS; ++i) {
            const char *n = k_rows[i].name;
            /* The _WARN_ texts are the CONNECT page's box, wrapped. */
            if ((strncmp(n, "EW_", 3) != 0 && strncmp(n, "YG_", 3) != 0)
                || strstr(n, "_WARN_") != NULL) {
                continue;
            }
            char line[640];
            ui_problem_line(filled(ui_tr(k_rows[i].id)), line, sizeof(line));
            if (gfx_text_cells(line) > MESSAGE_CELLS) {
                T_FAIL("%s: %d cells: %s", n, (int)gfx_text_cells(line), line);
            }
        }
    }
    ui_text_set_language((ui_lang_t)0);
}

int main(void)
{
    RUN(every_text_of_the_table_is_found_with_its_values);
    RUN(a_line_no_problem_names_has_no_number);
    RUN(the_line_ends_with_the_number_in_brackets);
    RUN(an_alert_with_its_number_takes_two_rows_at_most);
    RUN(a_message_of_the_esc_pages_fits_its_line_with_its_number);
    return test_summary("ui_problem");
}
