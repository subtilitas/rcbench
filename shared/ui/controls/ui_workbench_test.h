/**
 * @file
 * @brief The test seam of ui_workbench.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_workbench.h"

/**
 * @brief Whether the strip has @p task.
 *
 * @param w the strip
 * @param task the task
 * @return true when it has it
 */
bool ui_wb_strip_has(const ui_wb_strip_t *w, ui_wb_task_t task);

/**
 * @brief The tab of @p task, or an empty rectangle when the strip lacks it.
 *
 * @param w the strip
 * @param task the task
 * @return the rectangle
 */
gfx_rect_t ui_wb_strip_tab_rect(const ui_wb_strip_t *w, ui_wb_task_t task);
