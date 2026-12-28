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
 * @brief Whether MORE > COMPARE's panel is open.
 * @return true while it is.
 */
bool log_compare_panel_open(void);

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
