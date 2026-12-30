/**
 * @file
 * @brief The arithmetic of LOGS' zoom keys and the knob (log_span.h): the
 *        window of `+` and `-` in rows at both ends of a file, at the
 *        narrowest window and at the whole file; the range of time they ask
 *        for; the rows a knob's turn is worth.
 *
 * The failures under test: a zoom that moves the cursor's row across the
 * plot, leaves the file or goes under 8 rows; a knob whose remainder loses
 * steps or changes sign.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdlib.h>

#include "greatest.h"

#include "log_span.h"

/* + halves around the cursor's row, - doubles; the row keeps its place. */
TEST_CASE(zoom_keeps_the_cursors_row_at_its_place)
{
    int w0 = 0;
    int wn = 0;
    /* 1,000 rows, all shown, the cursor at row 250: a quarter in. */
    CHECK(log_zoom_rows(1000, 0, 1000, 250, 1, 8, &w0, &wn));
    CHECK_EQ(wn, 500);
    CHECK_EQ(w0, 125);
    /* Row 250 stands at (250 - 125) / 499 = 0.2505 of the window. */
    CHECK_NEAR((float)(250 - w0) / (float)(wn - 1), 250.0f / 999.0f, 0.002f);
    /* - from there doubles back to the whole file. */
    CHECK(log_zoom_rows(1000, w0, wn, 250, -1, 8, &w0, &wn));
    CHECK_EQ(wn, 1000);
    CHECK_EQ(w0, 0);
    /* - on the whole file changes nothing. */
    CHECK(!log_zoom_rows(1000, 0, 1000, 250, -1, 8, &w0, &wn));
    CHECK_EQ(wn, 1000);
}

/* At both ends of the file the window stays inside it. */
TEST_CASE(zoom_at_both_ends_of_the_file_stays_inside_it)
{
    int w0 = 0;
    int wn = 0;
    CHECK(log_zoom_rows(1000, 0, 1000, 0, 1, 8, &w0, &wn));
    CHECK_EQ(w0, 0);
    CHECK_EQ(wn, 500);
    CHECK(log_zoom_rows(1000, 0, 1000, 999, 1, 8, &w0, &wn));
    CHECK_EQ(w0, 500);
    CHECK_EQ(wn, 500);
    /* - on a window at the file's end: twice as wide, held to the end. */
    CHECK(log_zoom_rows(1000, 900, 100, 999, -1, 8, &w0, &wn));
    CHECK_EQ(wn, 200);
    CHECK_EQ(w0, 800);
    /* And at its start. */
    CHECK(log_zoom_rows(1000, 0, 100, 0, -1, 8, &w0, &wn));
    CHECK_EQ(w0, 0);
    CHECK_EQ(wn, 200);
}

/* + stops at 8 rows: 9 rows halve to 8, 8 stay; a file of 5 rows stays. */
TEST_CASE(zoom_stops_at_8_rows_and_at_a_file_of_fewer)
{
    int w0 = 0;
    int wn = 0;
    CHECK(log_zoom_rows(1000, 100, 16, 107, 1, 8, &w0, &wn));
    CHECK_EQ(wn, 8);
    CHECK(log_zoom_rows(1000, 100, 9, 104, 1, 8, &w0, &wn));
    CHECK_EQ(wn, 8);
    CHECK(!log_zoom_rows(1000, 100, 8, 104, 1, 8, &w0, &wn));
    CHECK_EQ(wn, 8);
    CHECK_EQ(w0, 100);
    CHECK(!log_zoom_rows(5, 0, 5, 2, 1, 8, &w0, &wn));
    CHECK_EQ(wn, 5);
    /* A cursor outside the window: its middle row keeps its place. */
    CHECK(log_zoom_rows(1000, 200, 101, 900, 1, 8, &w0, &wn));
    CHECK_EQ(wn, 50);
    CHECK_EQ(w0, 226);
}

/* In time: the range halved or doubled, the time at the cursor at its
 * fraction; no time keeps the middle, one past an end is held to it. */
TEST_CASE(zoom_in_time_keeps_the_cursors_time_at_its_place)
{
    float lo = 0.0f;
    float hi = 0.0f;
    log_zoom_time(10.0f, 20.0f, 12.5f, 1, &lo, &hi);
    CHECK_FEQ(lo, 11.25f);
    CHECK_FEQ(hi, 16.25f);
    log_zoom_time(10.0f, 20.0f, 12.5f, -1, &lo, &hi);
    CHECK_FEQ(lo, 7.5f);
    CHECK_FEQ(hi, 27.5f);
    log_zoom_time(10.0f, 20.0f, NAN, 1, &lo, &hi);
    CHECK_FEQ(lo, 12.5f);
    CHECK_FEQ(hi, 17.5f);
    /* A time a rounding past the end: held to it, so the end stays. */
    log_zoom_time(10.0f, 20.0f, 20.000002f, 1, &lo, &hi);
    CHECK_FEQ(lo, 15.0f);
    CHECK_FEQ(hi, 20.0f);
    log_zoom_time(10.0f, 20.0f, 9.0f, -1, &lo, &hi);
    CHECK_FEQ(lo, 10.0f);
    CHECK_FEQ(hi, 30.0f);
    /* A range of no length is left as it is. */
    log_zoom_time(3.0f, 3.0f, 3.0f, 1, &lo, &hi);
    CHECK_FEQ(lo, 3.0f);
    CHECK_FEQ(hi, 3.0f);
}

/* 256 steps a row; the rest is kept with its sign, a reversal eats it. */
TEST_CASE(the_knob_is_a_row_each_256_steps_and_keeps_the_rest)
{
    int acc = 0;
    CHECK_EQ(log_knob_rows(&acc, 255, 256), 0);
    CHECK_EQ(acc, 255);
    CHECK_EQ(log_knob_rows(&acc, 1, 256), 1);
    CHECK_EQ(acc, 0);
    CHECK_EQ(log_knob_rows(&acc, 16384, 256), 64);
    CHECK_EQ(acc, 0);
    CHECK_EQ(log_knob_rows(&acc, -300, 256), -1);
    CHECK_EQ(acc, -44);
    CHECK_EQ(log_knob_rows(&acc, 100, 256), 0);
    CHECK_EQ(acc, 56);
    CHECK_EQ(log_knob_rows(NULL, 1000, 256), 0);
    CHECK_EQ(log_knob_rows(&acc, 1000, 0), 0);
    CHECK_EQ(acc, 56);
}

int main(void)
{
    RUN(zoom_keeps_the_cursors_row_at_its_place);
    RUN(zoom_at_both_ends_of_the_file_stays_inside_it);
    RUN(zoom_stops_at_8_rows_and_at_a_file_of_fewer);
    RUN(zoom_in_time_keeps_the_cursors_time_at_its_place);
    RUN(the_knob_is_a_row_each_256_steps_and_keeps_the_rest);
    return test_summary("log_span");
}
