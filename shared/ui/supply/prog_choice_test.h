/**
 * @file
 * @brief The test seam of prog_choice.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "prog_choice.h"

/**
 * @brief Start over: no far end, nothing refused.  For the tests.
 */
void prog_choice_reset(void);
