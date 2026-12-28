/**
 * @file
 * @brief ui_wrap.h at its limits: a text that fits one row, a text that is
 *         exactly one row wide, a break at the last space, a word wider than
 *         the row, runs of spaces between rows, the most rows drawn, a row
 *         longer than the 63 bytes of the row buffer, and no text; a file's
 *         name cut to its cells with its last number and its end kept.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <string.h>

#include "ui_theme.h"
#include "ui_wrap.h"

/* The font is 12 cells wide for 1 cell: a row of 10 cells is 120px. */
#define ROW_PX 120

TEST_CASE(a_text_that_fits_is_one_row_and_a_text_one_cell_wider_is_two)
{
    CHECK_EQ(ui_wrap_len("0123456789", 10), 10u);
    CHECK_EQ(ui_wrap_len("0123456789 ab", 10), 10u);   /* cuts at the space */
    CHECK_EQ(ui_wrap_len("01234 6789 a", 10), 10u);
    CHECK_EQ(ui_wrap_len("01234 6789ab", 10), 5u);
    CHECK_EQ(ui_wrap_center(NULL, 0, 0, ROW_PX, 26, 3, "0123456789",
                            UI_FONT_BODY, 0), 1);
    CHECK_EQ(ui_wrap_center(NULL, 0, 0, ROW_PX, 26, 3, "0123456789 a",
                            UI_FONT_BODY, 0), 2);
}

TEST_CASE(a_word_wider_than_the_row_is_cut_at_the_row_width)
{
    CHECK_EQ(ui_wrap_len("0123456789012345", 10), 10u);
    /* A row holds one cell at least: a caller that steps by it ends. */
    CHECK_EQ(ui_wrap_len("ab", 0), 1u);
    CHECK_EQ(ui_wrap_len("\xC3\x84" "b", -3), 2u);
    CHECK_EQ(ui_wrap_center(NULL, 0, 0, ROW_PX, 26, 3,
                            "0123456789012345", UI_FONT_BODY, 0), 2);
}

TEST_CASE(spaces_between_rows_are_not_drawn_and_an_empty_text_has_no_row)
{
    CHECK_EQ(ui_wrap_center(NULL, 0, 0, ROW_PX, 26, 3,
                            "aaaaaaaaa      bbbbbbbbb", UI_FONT_BODY, 0), 2);
    CHECK_EQ(ui_wrap_center(NULL, 0, 0, ROW_PX, 26, 3, "", UI_FONT_BODY, 0),
             0);
    CHECK_EQ(ui_wrap_center(NULL, 0, 0, ROW_PX, 26, 3, NULL, UI_FONT_BODY, 0),
             0);
}

TEST_CASE(rows_past_the_most_are_counted_and_not_drawn)
{
    static gfx_color_t fb[200 * 200];
    gfx_canvas_t cv;
    int n;

    gfx_canvas_init(&cv, fb, 200, 200, 200);
    memset(fb, 0, sizeof(fb));
    n = ui_wrap_center(&cv, 0, 0, ROW_PX, 26, 2,
                       "aaaaaaaaa bbbbbbbbb ccccccccc ddddddddd",
                       UI_FONT_BODY, 0xFFFFu);
    CHECK_EQ(n, 4);
    /* Row 3 would start at y 52: nothing is drawn from there down. */
    for (unsigned i = 52u * 200u; i < 200u * 200u; ++i) {
        CHECK_EQ(fb[i], 0u);
    }
}

TEST_CASE(a_row_longer_than_the_buffer_is_cut_to_63_bytes)
{
    static gfx_color_t fb[1000 * 30];
    gfx_canvas_t cv;
    char text[100];

    memset(text, 'x', sizeof(text) - 1u);
    text[sizeof(text) - 1u] = '\0';
    gfx_canvas_init(&cv, fb, 1000, 30, 1000);
    /* 90 cells in a row: the whole text is one row of 99 bytes. */
    CHECK_EQ(ui_wrap_center(&cv, 0, 0, 12 * 120, 26, 3, text, UI_FONT_BODY,
                            0xFFFFu), 1);
}

/* The name in @p cells cells. */
static const char *cut(const char *name, int cells)
{
    static char out[96];
    ui_name_cut(name, cells, out, sizeof(out));
    return out;
}

/* A name that fits stands whole; one cell more keeps its last number and
 * what follows it, `..` in front of them, the start in what is left. */
TEST_CASE(a_files_name_keeps_the_number_at_its_end)
{
    CHECK_STR_EQ(cut("limit run_000.csv", 17), "limit run_000.csv");
    CHECK_STR_EQ(cut("limit run_000.csv", 16), "limit r..000.csv");
    CHECK_STR_EQ(cut("limit run_000.csv", 12), "lim..000.csv");
    CHECK_STR_EQ(cut("limit run_001.csv", 12), "lim..001.csv");
    CHECK_STR_EQ(cut("limit run_002.csv", 12), "lim..002.csv");
    /* The start keeps 3 cells: without them the cut is in the middle. */
    CHECK_STR_EQ(cut("limit run_002.csv", 11), "limit...csv");
}

/* Half the cells at least are the end, a number that starts before them
 * takes more; one that leaves no start gives way to the middle; without a number
 * the cut is in the middle; an extension's digit is no number. */
TEST_CASE(a_files_name_is_cut_in_the_middle)
{
    CHECK_STR_EQ(cut("ABCDEFGHIJKLMNOPQRST7", 12), "ABCDE..QRST7");
    CHECK_STR_EQ(cut("7_abcdefghijklmnopqrst", 12), "7_abc..pqrst");
    CHECK_STR_EQ(cut("KST001-left aileron.KST", 16), "KST001-..ron.KST");
    CHECK_STR_EQ(cut("KST002-left aileron.KST", 16), "KST002-..ron.KST");
    CHECK_STR_EQ(cut("KST002-left aileron.KST", 13), "KST002..n.KST");
    CHECK_STR_EQ(cut("KST002-left aileron.KST", 12), "KST002...KST");
    CHECK_STR_EQ(cut("wing 0042-left.csv", 13), "wing 0..t.csv");
    CHECK_STR_EQ(cut("abcdefghijklmnopqrst", 12), "abcde..pqrst");
    CHECK_STR_EQ(cut("abcdefghijklmnopq.mp3", 12), "abcde..q.mp3");
    /* No character is cut: "\xC3\x84" is one cell. */
    CHECK_STR_EQ(cut("\xC3\x84\xC3\x84\xC3\x84\xC3\x84\xC3\x84\xC3\x84"
                     "\xC3\x84\xC3\x84", 6),
                 "\xC3\x84\xC3\x84..\xC3\x84\xC3\x84");
}

/* A run's log or report under the logger's prefixes keeps its prefix and its
 * number, the cut behind them: whole, with the end that fits, without one. */
TEST_CASE(a_runs_name_keeps_its_prefix_and_number)
{
    CHECK_STR_EQ(cut("MOTOR042_kv1200.CSV", 19), "MOTOR042_kv1200.CSV");
    CHECK_STR_EQ(cut("MOTOR042_kv1200.CSV", 16), "MOTOR042..00.CSV");
    CHECK_STR_EQ(cut("MOTOR042_kv1200.CSV", 14), "MOTOR042..CSV");
    CHECK_STR_EQ(cut("MOTOR042_kv1200.CSV", 13), "MOTOR042..CSV");
    CHECK_STR_EQ(cut("MOTOR042_kv1200.CSV", 12), "MOTOR042..");
    CHECK_STR_EQ(cut("esc007_left motor.txt", 14), "esc007..or.txt");
    CHECK_STR_EQ(cut("RSRV003_a b c d e.CSV", 12), "RSRV003..CSV");
    /* Under the prefix, the number and the dots: as any other name. */
    CHECK_STR_EQ(cut("MOTOR042_kv1200.CSV", 9), "MOTO..CSV");
    /* Whatever follows the number, and a longer number whole. */
    CHECK_STR_EQ(cut("MOTOR042-kv1200.CSV", 14), "MOTOR042..CSV");
    CHECK_STR_EQ(cut("motor042 left 2.csv", 14), "motor042..csv");
    CHECK_STR_EQ(cut("SERVO2000us wide.csv", 14), "SERVO2000..csv");
}

/* The widths in use: a chip's small line, a chip and TABLE's head, the KST
 * programmer's lines, the comparison's row with a date and without one, its
 * list, and the LOGS and FILES lists.  Names that differ in the run's
 * number, in the start or in the number at the end stay apart at each. */
TEST_CASE(names_of_a_series_stay_apart_at_every_width)
{
    static const int k_cells[] = { 12, 14, 16, 31, 32, 37, 53, 60 };
    static const char *const k_pair[][2] = {
        { "MOTOR042_kv1200.CSV", "MOTOR043_kv1200.CSV" },
        { "ATEST001_right side.CSV", "ATEST002_right side.CSV" },
        { "MOTOR042-kv1200.CSV", "MOTOR043-kv1200.CSV" },
        { "ATEST001_right side.TXT", "LIMIT001_right side.TXT" },
        { "limit run_000.csv", "limit run_001.csv" },
        { "limit run_000.csv", "servo run_000.csv" },
        { "KST001-left aileron.KST", "KST002-left aileron.KST" },
        { "KST-left aileron 1.KST", "KST-left aileron 2.KST" },
        { "SERVO101_a long label of the run in the left wing, dry gears.CSV",
          "SERVO102_a long label of the run in the left wing, dry gears.CSV" },
        { "SERVO101_a long label of the run in the left wing, dry gear 1.CSV",
          "SERVO111_a long label of the run in the left wing, dry gear 1.CSV" },
        { "a long name of a run in the left wing with dry gears, take 01.csv",
          "a long name of a run in the left wing with dry gears, take 02.csv" },
    };
    for (size_t w = 0; w < sizeof(k_cells) / sizeof(k_cells[0]); ++w) {
        for (size_t i = 0; i < sizeof(k_pair) / sizeof(k_pair[0]); ++i) {
            char a[96];
            ui_name_cut(k_pair[i][0], k_cells[w], a, sizeof(a));
            CHECK(gfx_text_cells(a) <= k_cells[w]);
            const char *b = cut(k_pair[i][1], k_cells[w]);
            CHECK(strcmp(a, b) != 0);
        }
    }
}

int main(void)
{
    RUN(a_text_that_fits_is_one_row_and_a_text_one_cell_wider_is_two);
    RUN(a_word_wider_than_the_row_is_cut_at_the_row_width);
    RUN(spaces_between_rows_are_not_drawn_and_an_empty_text_has_no_row);
    RUN(rows_past_the_most_are_counted_and_not_drawn);
    RUN(a_row_longer_than_the_buffer_is_cut_to_63_bytes);
    RUN(a_files_name_keeps_the_number_at_its_end);
    RUN(a_files_name_is_cut_in_the_middle);
    RUN(a_runs_name_keeps_its_prefix_and_number);
    RUN(names_of_a_series_stay_apart_at_every_width);
    return test_summary("ui_wrap");
}
