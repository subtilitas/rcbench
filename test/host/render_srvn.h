/**
 * @file render_srvn.h
 * @brief SERVO NODE's views for tools/render_ui.py (render_srvn.c).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RENDER_SRVN_H
#define RCBENCH_RENDER_SRVN_H

#include <stdbool.h>

/**
 * @brief Whether @p view is one of this file's.
 * @param view The view's name.
 * @return true for snode, snode-* and servo-hub-node.
 */
bool render_srvn_view(const char *view);

/**
 * @brief Pose @p full: the node's view handed to SERVO NODE, its tab and
 *        level tapped.
 * @param full The view's name; another file's does nothing.
 */
void render_srvn_pose(const char *full);

/**
 * @brief Pose a TEST view (render_srvn_test.c): snode-test,
 *        snode-test-list, snode-test-run, snode-test-done,
 *        snode-test-steps.
 * @param view The view's name.
 */
void render_srvn_test_pose(const char *view);

/**
 * @brief Pose a BUS view (render_srvn_bus.c): snode-bus, snode-bus-ask,
 *        and snode-bus-off, SAFE with the rail and the ports off.
 * @param view The view's name.
 */
void render_srvn_bus_pose(const char *view);

#endif
