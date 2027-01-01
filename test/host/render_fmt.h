/**
 * @file
 * @brief FORMAT CARD's views for render_screen.c: what is on the card, a card
 *        the panel cannot read, the hold kept shut, the bar, and two ends.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RENDER_FMT_H
#define RCBENCH_RENDER_FMT_H

#include <stdbool.h>

/**
 * @brief Whether @p view is one of FORMAT CARD's.
 * @param view the view's name
 * @return true for setup-format...
 */
bool render_fmt_view(const char *view);

/**
 * @brief Pose @p view.  Called after the router opened its screen.
 * @param view the view's name
 */
void render_fmt_pose(const char *view);

#endif
