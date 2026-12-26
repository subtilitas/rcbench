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

/**
 * @brief One pass of the control task's log loop: the windows waiting for
 *        the log, taken only on a pass that writes rows.
 *
 * The loop runs every 5ms and writes rows only on a pass that brought a
 * bench sample (log_cadence_row(), about every 50ms).  On any other pass
 * (@p logged false) nothing is taken: the windows stay in the model's ring
 * and the next pass that writes rows takes them, each onto a row of its
 * own.  The bound is the ring: SRV_WIN_RING (8) packets, 400ms at 20
 * packets a second.  A window that the ring dropped before a pass with
 * rows came is passed (srv_win_cursor_t.missed) and shows as a step in
 * the file's `node window`, as a packet the radio lost does.
 *
 * @param m      The stream's model.
 * @param c      The reader's place.
 * @param logged The pass writes rows.
 * @param out    Receives the windows.
 * @param max    Its room.
 * @return The windows written; 0 when @p logged is false.
 */
size_t srv_win_log_pass(const srv_win_t *m, srv_win_cursor_t *c,
                        bool logged, log_node_t *out, size_t max);

#ifdef __cplusplus
}
#endif
