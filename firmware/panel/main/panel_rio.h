/**
 * @file panel_rio.h
 * @brief The servo node's IOmcu on the panel: the remote IOmcu context
 *        (shared/ui/include/node_link/rio.h) on its own task `rio`, never on the control
 *        task.  Its exchanges go through the page tunnel the `blec` task
 *        runs (panel_srv_tun_run()); the local IOmcu's link on the control
 *        task is not touched.
 *
 * What the other tasks get:
 *
 * - The snapshot (panel_rio_snapshot()): the node IOmcu's IDENTITY,
 *   CATALOGUE, OUTPUTS, CHAN_CFG and PROG, a pass every 1000ms while the
 *   tunnel stands; rio_snap_fresh() says whether to show it or `--`.
 * - Requests (panel_rio_submit()): up to RIO_OPS_MAX reads or writes, in
 *   session or snapshot mode (rio.h), their result to the request's
 *   callback on the `rio` task.  A session's tunnel failure is an error of
 *   the panel (panel_rio_errors(), taken through panel_srv_errors()): its
 *   STOP latches, both IOmcus SAFE, every output off.
 * - Services (panel_rio_add_service()): a programmer's session that runs
 *   the link code itself on rio_host() and rio_port(), called every pass of
 *   the task; it holds the tunnel with rio_hold() while its session runs.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "rio.h"

/** @brief The services the task calls at most. */
#define PANEL_RIO_SERVICES 4u

/**
 * @brief A service: one turn on the `rio` task.
 * @param ctx The service's own.
 * @param r   The context: its host and port for link code.
 * @param now The clock, ms.
 */
typedef void (*panel_rio_service_t)(void *ctx, rio_t *r, uint32_t now);

/**
 * @brief Add a service; before panel_rio_start().
 * @param fn  The service.
 * @param ctx Its context.
 * @return false for NULL or when PANEL_RIO_SERVICES are taken.
 */
bool panel_rio_add_service(panel_rio_service_t fn, void *ctx);

/** @brief Start the `rio` task; after panel_srv_start(). */
void panel_rio_start(void);

/**
 * @brief Any task: queue a request, copied.  Its callback runs on `rio`.
 * @param req The request: rio_req_ok() is checked here, so a request taken
 *            always reaches its callback.
 * @return false before the start, for a request rio_req_ok() refuses, or
 *         while 4 wait.
 */
bool panel_rio_submit(const rio_req_t *req);

/**
 * @brief Any task: the snapshot as last published.
 * @param out Receives it; NULL does nothing.
 */
void panel_rio_snapshot(rio_snap_t *out);

/**
 * @brief Any task: session failures of the tunnel, counted.
 * @return The count; each new one is an error.
 */
uint32_t panel_rio_errors(void);
