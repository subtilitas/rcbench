/**
 * @file
 * @brief The test seam of log_select.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "log_select.h"

/**
 * @brief Offer @p cand to a set in log_name_rank() order.
 *
 * The count is the same one that came back from the last call, so a set never
 * drifts past its capacity.  A candidate that ranks below a full set is
 * dropped and the count does not move.
 *
 * @param set       the entries, in log_name_rank() order
 * @param count     entries in @p set
 * @param capacity  room in @p set
 * @param cand      the entry offered; copied when it is kept
 * @return the count after the offer
 */
int log_select_keep(log_viewer_file_t *set, int count, int capacity,
                    const log_viewer_file_t *cand);

/**
 * @brief Put @p count entries into the order the browse list draws them in:
 *        directories first, then log_name_rank() order -- runs newest
 *        first, then the other names, case-insensitively.
 * @param set    the entries
 * @param count  how many
 */
void log_select_sort(log_viewer_file_t *set, int count);
