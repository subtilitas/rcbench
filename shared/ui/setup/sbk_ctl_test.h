/**
 * @file
 * @brief The test seam of sbk_ctl.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "sbk_ctl.h"

/** @brief The restore offer's state. @return The state. */
sbk_offer_t sbk_offer_state(void);

/** @brief Whether an automatic copy may be written now: the offer is
 *         answered or not due. @return true when it may. */
bool sbk_auto_allowed(void);
