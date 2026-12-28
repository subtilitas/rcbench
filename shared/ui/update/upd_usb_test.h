/**
 * @file
 * @brief The test seam of upd_usb.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "upd_usb.h"

/** @brief Every row empty: the panel's start and the tests. */
void upd_usb_reset(void);

/**
 * @brief What a row shows.
 * @param id the node
 * @return the view; the servo node's for an id out of range
 */
const upd_usb_view_t *upd_usb_view(upd_usb_id_t id);
