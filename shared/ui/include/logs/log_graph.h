/**
 * @file
 * @brief What LOGS' graph of a file the bench wrote shows, for the host
 *        tests and the renderer: whether it shows, its traces and markers,
 *        the focused and the hidden series, where a value and a row stand
 *        on screen, and a time file's gaps and strips.
 *        The graph itself is part of LOGS' plot view (log_viewer_screen.h);
 *        log_graph_int.h describes it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "log_marks.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The plot's note on a LIMIT RUN or RUDDER AUTO file of more than
 *        LOG_MARKS_ROWS (2048) rows, which the XY graph does not take: "NO
 *        XY GRAPH: 5000 ROWS, AT MOST 2048".
 * @param out  Takes the note.
 * @param n    Bytes at @p out.
 * @return true when the open file is such a file and the note is written.
 */
bool log_graph_cut_note(char *out, size_t n);

#ifdef __cplusplus
}
#endif
