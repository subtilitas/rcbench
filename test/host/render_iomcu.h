/**
 * @file render_iomcu.h
 * @brief IOMCU's views for tools/render_ui.py (render_iomcu.c).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RENDER_IOMCU_H
#define RCBENCH_RENDER_IOMCU_H

#include <stdbool.h>

#include "ui_screen.h"

/**
 * @brief Whether @p view is one of this file's.
 * @param view The view's name.
 * @return true for iomcu and iomcu-*.
 */
bool render_iomcu_view(const char *view);

/**
 * @brief The band's status of @p view: the logic analyser image on its
 *        views, the bench SAFE.
 * @param view The view's name; another file's leaves @p st as it is.
 * @param st The status.
 */
void render_iomcu_status(const char *view, ui_bench_status_t *st);

/**
 * @brief Pose @p view: the panel's view of the IOmcu handed to IOMCU.
 * @param view The view's name; another file's does nothing.
 */
void render_iomcu_pose(const char *view);

#endif
