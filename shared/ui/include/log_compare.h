/**
 * @file
 * @brief What LOGS' comparison of up to 4 files shows, for the host tests
 *        and the renderer: the files, which are switched off, the COMPARE
 *        panel and its choice list, the quantity, the scales, the matched
 *        range and each file's colour and line pattern.
 *        The comparison itself is part of LOGS' graph
 *        (log_graph.h); log_compare_int.h describes it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "gfx.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief How many files the graph compares.
 * @return 2 to 4 while a comparison shows, the reference counted; 0
 *         otherwise.
 */
int log_compare_files(void);

/**
 * @brief The name of the file in slot @p f.
 * @param f  The slot, 0 the reference.
 * @return its name, "" for an empty slot.
 */
const char *log_compare_name(int f);

/**
 * @brief Whether a chip tap switched file @p f off.
 * @param f  The slot.
 * @return true while it is off.
 */
bool log_compare_off(int f);

/**
 * @brief Which conditions of file @p f differ from the reference's.
 * @param f  The slot, 1 to 3.
 * @return bit 0 another meter, bit 1 another angle source, bit 2 a set
 *         voltage more than 0.1V apart; 0 for the reference and an empty
 *         slot.
 */
unsigned log_compare_differ(int f);

/**
 * @brief Whether MORE > COMPARE's panel is open.
 * @return true while it is.
 */
bool log_compare_panel_open(void);

/**
 * @brief The slot whose choice list of files is open.
 * @return 1 to 3, -1 while none is.
 */
int log_compare_picking(void);

/**
 * @brief The rows of the open choice list.
 * @return how many: NONE, NEWER FILES, the files and OLDER FILES; 0 while
 *         none is open.
 */
int log_compare_pick_count(void);

/**
 * @brief Row @p r of the open choice list in words.
 * @param r  The row, from 0.
 * @return the file's name, or NONE, NEWER FILES, OLDER FILES; "" past the
 *         list.
 */
const char *log_compare_pick_name(int r);

/**
 * @brief The first row of the choice list on screen.
 * @return the row.
 */
int log_compare_pick_scroll(void);

/**
 * @brief The quantity shown: a series of the reference's data
 *        (log_viewer_data()).
 * @return its index, -1 while no comparison shows.
 */
int log_compare_quantity(void);

/**
 * @brief The matched range: the part of x every file covers.
 * @param lo  Takes its left end; may be NULL.
 * @param hi  Takes its right end; may be NULL.
 * @return false while no comparison shows and when the files share no
 *         range.
 */
bool log_compare_matched(float *lo, float *hi);

/**
 * @brief The pixel column of @p x on the comparison's x scale.
 * @param x  The x.
 * @return the column inside the plot.
 */
int log_compare_x_px(float x);

/**
 * @brief The pixel row of @p v on the comparison's y scale.
 * @param v  The value.
 * @return the row inside the plot.
 */
int log_compare_y_px(float v);

/**
 * @brief File @p f's colour.
 * @param f  The slot.
 * @return the colour.
 */
gfx_color_t log_compare_color(int f);

/**
 * @brief Whether file @p f's line pattern is on in pixel column @p x.
 * @param f  The slot.
 * @param x  The column, from the plot's left.
 * @return true where it is drawn.
 */
bool log_compare_pattern_on(int f, int x);

/**
 * @brief Row @p i's trace and turn in file @p f (log_markset_t.row).
 * @param f  The slot.
 * @param i  The row.
 * @return the bits; 0 (trace 0) on a time graph and for a file or a row
 *         the comparison does not hold.
 */
unsigned log_compare_row_bits(int f, int i);

/**
 * @brief File @p f's value of the quantity at the cursor: the reference's
 *        at its row, another file's at its row nearest the cursor's x.
 * @param f  The slot.
 * @return the value; NAN for none.
 */
float log_compare_value_at_cursor(int f);

/**
 * @brief The comparison's cursor line in the footer: `pulse 1040us`,
 *        `time 12.40s`, or `row 13` on a time file without a time column.
 * @param out  Takes the line.
 * @param n    Bytes at @p out.
 * @return false while no comparison shows.
 */
bool log_compare_cursor_line(char *out, size_t n);

/**
 * @brief The summary row's warning of a comparison: the first file whose
 *        cells did not all read, and how many did not.
 * @param out  Takes the line, `FILE 2: 3 CELLS UNREADABLE`.
 * @param n    Bytes at @p out.
 * @return false while no comparison shows and when every cell read.
 */
bool log_compare_unreadable_line(char *out, size_t n);

/**
 * @brief The refusal the panel shows, in the language showing.
 * @param out  Takes it.
 * @param n    Bytes at @p out.
 * @return @p out, "" for none.
 */
const char *log_compare_message(char *out, size_t n);

#ifdef __cplusplus
}
#endif
