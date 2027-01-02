/**
 * @file
 * @brief SETUP > SENSORS > BUS SENSOR's views and the sensor on MOTOR & ESC
 *        for tools/render_ui.py (render_bustel.c).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RENDER_BUSTEL_H
#define RCBENCH_RENDER_BUSTEL_H

/**
 * @brief Pose @p view: the sensor's feed, its settings, and the screen.
 * @param view The view's name; another file's does nothing.
 */
void render_bustel_pose(const char *view);

#endif
