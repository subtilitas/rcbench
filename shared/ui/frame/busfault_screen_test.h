/**
 * @file
 * @brief The test seam of busfault_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "busfault_screen.h"

/** @brief Whether RECONNECT is offered.
 *  @return true once the link has answered for BUSFAULT_BACK_MS. */
bool busfault_screen_link_back(void);

/**
 * @brief True once either hold has completed, and clears when read: the
 *        same latch busfault_screen_take_exit() reads.
 *
 * A latch rather than a jump: which screen an acknowledged fault leads to is
 * the application's business, not the screen's.
 * @return Whether a hold completed since the last read.
 */
bool busfault_screen_take_ack(void);

/** @brief Paint the whole screen again in both framebuffers at the next
 *         frames. */
void busfault_screen_invalidate(void);

/**
 * @brief The self-test's verdict as the screen heads it, in the language showing.
 * can_selftest_text() is the console's English.
 *
 * @param v the verdict
 * @return the text
 */
const char *busfault_verdict_text(can_selftest_verdict_t v);
