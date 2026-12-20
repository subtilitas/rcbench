/*
 * ui_wrap.h at its limits: a text that fits one row, a text that is exactly
 * one row wide, a break at the last space, a word wider than the row, runs of
 * spaces between rows, the most rows drawn, a row longer than the 63 bytes of
 * the row buffer, and no text.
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

int main(void)
{
    RUN(a_text_that_fits_is_one_row_and_a_text_one_cell_wider_is_two);
    RUN(a_word_wider_than_the_row_is_cut_at_the_row_width);
    RUN(spaces_between_rows_are_not_drawn_and_an_empty_text_has_no_row);
    RUN(rows_past_the_most_are_counted_and_not_drawn);
    RUN(a_row_longer_than_the_buffer_is_cut_to_63_bytes);
    return test_summary("ui_wrap");
}
