/**
 * @file
 * @brief What LOGS' TABLE shows, for the host tests and the renderer: the
 *        GRAPH | TABLE tabs of a LIMIT, ATEST or SERVO file's graph, and
 *        the table of figures (log_fig.h) of the files shown, one column a
 *        file.  The table itself is part of LOGS' graph; log_table.c
 *        describes it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "log_fig.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Whether the graph shows the GRAPH | TABLE tabs: a LIMIT, ATEST or
 *        SERVO file in the graph.
 * @return true while it does.
 */
bool log_table_tabs(void);

/**
 * @brief Whether the TABLE tab is selected and the table shows.
 * @return true while it does.
 */
bool log_table_shown(void);

/**
 * @brief The figures the table shows; built when the table is first
 *        shown after a file changed.
 * @return the table; NULL while the table does not show.
 */
const log_fig_table_t *log_table_figures(void);

/**
 * @brief The lines the table holds: the conditions any file names, then
 *        the figures' lines.
 * @return how many; 0 while the table does not show.
 */
int log_table_lines(void);

/**
 * @brief The first line on screen.
 * @return the line, from 0.
 */
int log_table_scroll(void);

/**
 * @brief Line @p line's label in the language showing.
 * @param line  The line, from 0.
 * @param out   Takes the label.
 * @param n     Bytes at @p out.
 * @return @p out; "" past the table.
 */
const char *log_table_label(int line, char *out, size_t n);

/**
 * @brief Line @p line's cell of file @p f as the table writes it: a
 *        condition's text, a figure's value and, for files 2 to 4, its
 *        difference to file 1 (`0.182A  -31%`), `--` for a figure the file
 *        cannot give.
 * @param line  The line, from 0.
 * @param f     The file, 0 the reference.
 * @param out   Takes the cell.
 * @param n     Bytes at @p out.
 * @return @p out; "" past the table or the files.
 */
const char *log_table_cell(int line, int f, char *out, size_t n);

/**
 * @brief The note under the table on a file longer than the LOG_FIG_ROWS
 *        (4096) rows its figures take: "FIGURES FROM ROWS 1-4096 OF 5000",
 *        in a comparison with the first such file's number.
 * @param out  Takes the note.
 * @param n    Bytes at @p out.
 * @return @p out; "" while TABLE is not shown and when every file is
 *         whole.
 */
const char *log_table_cut_note(char *out, size_t n);

#ifdef __cplusplus
}
#endif
