/**
 * @file
 * @brief The test seam of analyser_pass.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "analyser_pass.h"

/** @brief Forgets every press, hold and ownership: the screen's reset. */
void analyser_pass_reset(void);
