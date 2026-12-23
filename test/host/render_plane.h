/**
 * @file render_plane.h
 * @brief PLANE's views for render_screen.c: the planes on the card, a new
 *        plane, the drawing with its servos, the lists, the keyboard, the
 *        angles and the questions.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RENDER_PLANE_H
#define RCBENCH_RENDER_PLANE_H

#include <stdbool.h>

/**
 * @brief Whether @p view is one of PLANE's.
 * @param view the view's name
 * @return true for plane and plane-...
 */
bool render_plane_view(const char *view);

/**
 * @brief Pose @p view.  Called after the router opened the screen.
 * @param view the view's name
 */
void render_plane_pose(const char *view);

#endif
