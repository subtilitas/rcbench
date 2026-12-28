/**
 * @file
 * @brief The test seam of scanner_pane.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "scanner_pane.h"

/**
 * @brief The last line kept and how it was taken.
 * @param at_ms Receives when it came, ms; may be NULL.
 * @return The line, "" for none; scanner_pane_taken() says how.
 */
const char *scanner_pane_last(uint32_t *at_ms);

/**
 * @brief How the last line was taken.
 * @return SCANNER_TAKEN_NONE before the first.
 */
scanner_taken_t scanner_pane_taken(void);

/**
 * @brief Forget the view, the last line, TEST and the commands: SETUP's
 *        start and the host suite's.
 */
void scanner_pane_reset(void);
