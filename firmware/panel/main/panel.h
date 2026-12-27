/**
 * @file panel.h
 * @brief The parts nearly every file of firmware/panel/main uses: the clock
 *        and the snapshot with the band's alerts.
 *
 * Every other header here belongs to one file of the same name and holds what
 * that file defines and another file uses; a file's own state stays static in
 * that file.  What main.c defines is in panel_snap.h, panel_samples.h,
 * panel_cmd.h, panel_touch.h, panel_bench.h, panel_outputs.h,
 * panel_supply_ask.h and panel_log_run.h.  A file includes the headers it
 * uses.
 *
 * Each variable names the task that writes it, the tasks that read it and
 * what protects it.  The tasks:
 * - the control task (core 1, panel_control.c);
 * - the render loop, app_main after bring-up (panel_frame.c).  Bring-up runs
 *   on the same task before the other tasks start (panel_boot.c);
 * - the logger task `runlog`, the only one that writes the run log
 *   (panel_log.c);
 * - `blec`, the Bluetooth LE (Low Energy) clients (panel_blec.c), and the
 *   Bluetooth host task (panel_ble.c);
 * - `rio`, the servo node's IOmcu (panel_rio.c).
 *
 * Nothing in shared/ includes these headers.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "panel_snap.h"
#include "panel_time.h"
