/**
 * @file
 * @brief The test seam of print_ctl.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "print_ctl.h"

/**
 * @brief The central's profile of the driver.
 * @param c The controller.
 * @return It; NULL while the controller holds no valid file.
 */
const bleu_profile_t *print_ctl_profile(const print_ctl_t *c);

/** @brief Forget the waiting request and the kept view (the tests). */
void print_ctl_reset(void);
