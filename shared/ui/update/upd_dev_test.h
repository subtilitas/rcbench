/**
 * @file
 * @brief The test seam of upd_dev.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "upd_dev.h"

/**
 * @brief A row's heading: the power node's row names its board (DISPLAY
 *        NODE FIRMWARE, 1.85 or 1.69 NODE FIRMWARE) while it sends that
 *        board's image
 *        (upd_dev_view_t.board).
 * @param id the row
 * @param v  the view, may be NULL
 * @return the text
 */
const char *upd_dev_head(upd_dev_id_t id, const upd_dev_view_t *v);

/**
 * @brief A row's versions' line.
 * @param id  the row
 * @param v   the view
 * @param out the line
 * @param n   bytes of @p out
 */
void upd_dev_line(upd_dev_id_t id, const upd_dev_view_t *v, char *out,
                  size_t n);

/**
 * @brief The entry's summary line: the devices that reported a version,
 *        and those whose hold offers another version.
 * @param out the line
 * @param n   bytes of @p out
 */
void upd_dev_summary(char *out, size_t n);

/**
 * @brief The entry's button label: the running update's hold label, or
 *        WIRELESS DEVICE FIRMWARE.
 * @param out the label
 * @param n   bytes of @p out
 */
void upd_dev_entry_label(char *out, size_t n);

/**
 * @brief The entry's button on UPDATES, in UPDATES' body.
 * @return the rectangle
 */
gfx_rect_t upd_dev_entry_rect(void);
