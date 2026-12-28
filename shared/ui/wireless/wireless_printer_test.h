/**
 * @file
 * @brief The test seam of wireless_printer.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "wireless_printer.h"

/** @brief Forget what the tick saw and the printed ids (the tests). */
void wireless_printer_reset(void);
