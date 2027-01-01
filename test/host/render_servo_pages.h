/**
 * @file
 * @brief The views of the beginner's pages on SWEEP, TEST, LIMIT RUN and
 *        RUDDER for render_screen.c: a servo on J2-1 of the rbmod carrier,
 *        fed by its PD mini and measured by its INA3221.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RENDER_SERVO_PAGES_H
#define RCBENCH_RENDER_SERVO_PAGES_H

#include <stdbool.h>

/**
 * @brief Whether @p view is one of this file's.
 * @param view the view's name
 * @return true for the views render_servo_pages.c lists
 */
bool render_servo_pages_view(const char *view);

/**
 * @brief Whether @p view shows an ARMED bench.
 * @param view the view's name
 * @return true for the test under way and RUDDER with its surface moved
 */
bool render_servo_pages_armed(const char *view);

/**
 * @brief Whether @p view's picture is one frame of a screen that moves, so no
 *        later frame may repaint a part of it.
 * @param view the view's name
 * @return true for the test under way and for LIMIT RUN's views
 */
bool render_servo_pages_moving(const char *view);

/**
 * @brief Pose the view: its function screen opened, the bench run on a clock
 *        of its own and the fingers the view needs.
 * @param view the view's name, one of render_servo_pages_view()
 */
void render_servo_pages_pose(const char *view);

#endif
