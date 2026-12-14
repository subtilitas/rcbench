/**
 * @file
 * @brief The servo node's channel stream into a bench file's node columns
 *        (log_node.h): each sense window of the stream once, oldest first.
 *        Pure C, under the host suite (test_log_node_cols); the panel's
 *        control task reads the `blec` task's published model through it
 *        (panel_srv_log_windows()).
 *
 * A packet of the stream carries a window for the log when RCNODE_SWF_SENSE
 * is set and RCNODE_SWF_REPEAT is clear: a packet without a closed window,
 * or with the window the packet before carried, adds none, so a window is
 * never logged twice.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "log_node.h"
#include "rcnode.h"
#include "srv_win.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief One packet's window into @p out, every port's: its number, the
 *        current and voltage sample bits and the figures.
 * @param out Receives it; have is true.  NULL does nothing.
 * @param w   The packet; NULL gives a row without a window.
 */
void srv_win_log_take(log_node_t *out, const rcnode_srv_win_t *w);

/**
 * @brief The windows of the stream @p c has not had, oldest first, into
 *        @p out (srv_win_next()).  @p out NULL with @p max 0 passes every
 *        packet waiting: a run's start drops what came before it.
 * @param m   The stream's model.
 * @param c   The reader's place.
 * @param out Receives the windows.
 * @param max Its room; packets past it wait for the next call.
 * @return The windows written.
 */
size_t srv_win_log_next(const srv_win_t *m, srv_win_cursor_t *c,
                        log_node_t *out, size_t max);

#ifdef __cplusplus
}
#endif
