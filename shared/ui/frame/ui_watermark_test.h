/**
 * @file
 * @brief The test seam of ui_watermark.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_watermark.h"

/** @brief Drop the cached stencil, so the next call rebuilds it. */
void ui_watermark_invalidate(void);
