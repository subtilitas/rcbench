/**
 * @file
 * @brief The test seam of log_viewer_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "log_viewer_screen.h"

/**
 * @brief Which of the three views is showing.
 *
 * @return the view
 */
log_viewer_view_t log_viewer_view(void);

/**
 * @brief The preset the open file matched (log_preset.h): OPEN on such a
 *        file goes to the plot with the preset's columns.
 *
 * @return the preset, LOG_PRESET_NONE for a file no preset matches, a
 *         report and no file
 */
log_preset_id_t log_viewer_preset(void);

/**
 * @brief The tab BROWSE shows.
 *
 * @return the tab
 */
log_viewer_tab_t log_viewer_tab(void);

/**
 * @brief The file currently open, or "" -- the overview header shows this.
 *
 * @return the name
 */
const char *log_viewer_open_name(void);

/**
 * @brief What was detected, or NULL when nothing has been analysed.
 *
 * @return the analysis
 */
const log_analysis_t *log_viewer_analysis(void);

/**
 * @brief The loaded traces, or NULL when nothing is plotted.
 *
 * @return the data
 */
const log_data_t *log_viewer_data(void);

/**
 * @brief The samples the plot shows: the first in @p first and how many in
 * @p count.  The whole file until two fingers zoom in; both 0 with nothing
 * plotted.
 *
 * @param first receives the first sample
 * @param count receives how many
 */
void log_viewer_window(int *first, int *count);

/**
 * @brief How often the plot's window was computed since the screen's
 * reset: a host test counts the computations one knob turn costs.
 *
 * @return the count of computations
 */
unsigned log_viewer_span_runs(void);

/**
 * @brief The plot view's summary line: the file's name and its rows, then
 *        the duration and the sample rate for a file with a time column,
 *        "MOTOR001.CSV   400 ROWS   4.00s   100Hz".  A file without one is
 *        plotted against the row number and has neither:
 *        "RUDDR012.CSV   6 ROWS".  Empty while no file is loaded.  The
 *        plot draws this text.
 * @param out takes the line
 * @param n   bytes at @p out
 */
void log_viewer_summary(char *out, size_t n);

/**
 * @brief The colour series @p k is drawn in.
 *
 * @param k the series
 * @return the color
 */
gfx_color_t log_viewer_series_color(int k);

/**
 * @brief The sample the cursor is on, or -1 with nothing plotted.
 *
 * @return the sample
 */
int log_viewer_cursor(void);

/**
 * @brief A file's size as the list and the DELETE question write it into @p
 *        out (@p n bytes): "300B", "4kB", "3.0MB" from 1MiB, "8.00GB" from
 *        1GiB. The units are binary: 1kB is 1024 bytes, 1GB 1024^3.
 *
 * @param out the text
 * @param n its size, bytes
 * @param bytes the file's size
 */
void log_viewer_size_text(char *out, size_t n, uint64_t bytes);

/**
 * @brief The footer message: the last result or refusal, worded in the
 *        language showing; "" for none.
 * @return the message, in a buffer the next call overwrites
 */
const char *log_viewer_message(void);
