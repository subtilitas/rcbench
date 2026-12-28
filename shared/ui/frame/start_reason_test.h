/**
 * @file
 * @brief The test seam of start_reason.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "start_reason.h"

/**
 * @brief The reason as one word, the same in every language: `PANIC`.
 *
 * @param r  The reason.
 * @return The word; `UNKNOWN` for a value outside the list.
 */
const char *start_reason_word(start_reason_t r);
