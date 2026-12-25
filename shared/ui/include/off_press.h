/**
 * @file off_press.h
 * @brief The OFFs a person pressed, counted: what ends a run that would
 *        switch the same output on again.
 *
 * A run switches supplies on and off by itself, so an output that reads off
 * between two of its steps tells it nothing.  An OFF a person presses does:
 * OUTPUT OFF, PROG 5V OFF, a supply's red READY row, RAIL OFF, PORT OFF and
 * ALL OFF at the panel, and the same three on the servo node's own screen,
 * as its frame counts them (srv_node_offs()).  A run compares the count with
 * the one of its start (svs_run_watch()).  UI task only.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief An OFF of a supply, a rail or a port was pressed at the panel. */
void off_press_note(void);

/**
 * @brief The servo node's count, from each view before a run steps on it.
 * @param offs srv_view_t's node_offs
 * @return whether it moved: an OFF was pressed there
 */
bool off_press_node(uint32_t offs);

/**
 * @brief The OFFs pressed at the panel and on the servo node.
 * @return The count, modulo 2^32.
 */
uint32_t off_press_count(void);

#ifdef __cplusplus
}
#endif
