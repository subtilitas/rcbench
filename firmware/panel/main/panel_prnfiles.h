/**
 * @file panel_prnfiles.h
 * @brief The label printer files on the panel: the card folder
 *        BENCH/PRINTER/CONF read into the index (prn_index.h) at start and
 *        on RESCAN FILES, the file that drives the bound printer parsed
 *        and handed to the `blec` task's controller, and the copies of the
 *        index the frame task and a scan read.
 *
 * Who runs what:
 *
 * - The main task: panel_prnfiles_start(), once, before the `blec` task
 *   starts: the card read, the built-in files, the driver.
 * - The logger task: panel_prnfiles_serve() each pass: a RESCAN FILES and
 *   a driver change asked.
 * - The frame task: panel_prnfiles_rescan(), panel_prnfiles_driver(),
 *   panel_prnfiles_frame().
 * - The `blec` task: panel_prnfiles_blec(), panel_prnfiles_pending(),
 *   panel_prnfiles_scan().
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "print_ctl.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Read the card folder and the built-in files, and take the
 *         driver `prn_drv` names; the main task, once. */
void panel_prnfiles_start(void);

/**
 * @brief Ask RESCAN FILES: the logger task reads the folder again, then
 *        the driver.
 * @return false before the start.
 */
bool panel_prnfiles_rescan(void);

/**
 * @brief Ask the driver of @p id: the logger task parses its file, the
 *        `blec` task takes it.
 * @param id `prn_drv`'s id.
 */
void panel_prnfiles_driver(const char *id);

/** @brief The logger task, each pass: a rescan and a driver asked. */
void panel_prnfiles_serve(void);

/** @brief The frame task, each frame: the index it shows, renewed after a
 *         read. */
void panel_prnfiles_frame(void);

/**
 * @brief The `blec` task, each poll: a driver that waits, to the
 *        controller.
 * @param c   The controller.
 * @param now The clock.
 */
void panel_prnfiles_blec(print_ctl_t *c, uint32_t now);

/**
 * @brief A driver asked and not yet handed to the controller: a label,
 *        test label or query taken meanwhile waits for it
 *        (print_ctl_drv_wait()).  false before the start.
 * @return true while one is on its way.
 */
bool panel_prnfiles_pending(void);

/**
 * @brief The `blec` task, before a scan request: the index the scan
 *        matches, copied while no scan runs.
 * @param c The controller.
 */
void panel_prnfiles_scan(print_ctl_t *c);

/** @brief The console's `print files`: every file of the index with its
 *         state. */
void panel_prnfiles_print(void);

#ifdef __cplusplus
}
#endif
