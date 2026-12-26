/**
 * @file panel_update.h
 * @brief panel_update.c: the updates of the IOmcu and of the panel, and the
 *        WI-FI screen's service.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#include "bench_state.h"
#include "link_msg.h"
#include "panel_snap.h"

/**
 * @brief Whether an update runs: the IOmcu's, the panel's install or its
 *        download.  Render task.
 * @return true while one does
 */
bool panel_update_busy(void);

/**
 * @brief Whether the IOmcu's update runs, or the BUY of an image on trial.
 *        Any task.
 * @return true while one does
 */
bool panel_cu_busy(void);

/**
 * @brief Ask the control task to switch the IOmcu to its logic analyser
 *        image or back to its normal one: SETUP > IOMCU's holds.  The
 *        control task refuses it with an alert while the link is down, the
 *        bench is ARMED or an arm waits, the image is not carried, or the
 *        radio is on or the panel installs.  Render task.
 * @param la The logic analyser image (true) or the normal one.
 */
void panel_cu_switch(bool la);

/**
 * @brief Whether the panel's own download or install runs.  Render task.
 * @return true from its hold until it has failed
 */
bool panel_fw_busy(void);

/**
 * @brief An install about to write the flash asks the control task to stand
 *        still.
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_bool s_fw_quiet_req;

/**
 * @brief The control task stands still.
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_bool s_fw_quiet_ack;

/**
 * @brief False when wifi_access_init() failed.
 *
 * Written by bring-up before the tasks start, read by any task.
 */
extern bool s_wifi_ok;

/**
 * @brief Whether the IOmcu's update may start: see fw_coproc_may_start().
 *        From any task.
 * @return true when the IOmcu's update may start
 */
bool cu_may_start(void);

/**
 * @brief The IOmcu update's check, for an IOmcu that just answered.
 * @param reply the identity answer
 */
void cu_link_up(const link_msg_t *reply);

/**
 * @brief One pass of the IOmcu's update, before the poll: true while the
 *        update holds the link.  Control task.
 * @param link_up the poll's link flag
 * @param bench the bench sample
 * @param last_poll the bench poll gate's clock
 * @param last_status the status gate's clock
 * @return true while the update holds the link
 */
bool cu_service(bool *link_up, bench_state_t *bench,
                uint32_t *last_poll, uint32_t *last_status);

/**
 * @brief Serve the WI-FI screen's radio, STOP and requests; once a frame on
 *        app_main.
 * @param armed ARMED, or an arm waiting
 * @param stops_now STOP presses since the start; a change is a STOP
 */
void wifi_service(bool armed, uint32_t stops_now);

/**
 * @brief Serve the update reminder; once a frame on app_main.
 * @param armed ARMED, or an arm waiting
 * @param unsafe ARMED, an arm waiting, or the supply's output on or coming on
 * @param cs the IOmcu update's state this frame
 */
void upd_remind_service(bool armed, bool unsafe, const cu_snap_t *cs);

/**
 * @brief SETUP > UPDATES, the reminder and the download, once a frame.
 * @param armed     ARMED, or an arm waiting
 * @param unsafe    ARMED, an arm waiting, or the supply's output on or
 *                  coming on
 * @param stops_now STOP presses since the start; a change is a STOP
 * @param cs        the IOmcu update's state this frame
 */
void upd_service(bool armed, bool unsafe, uint32_t stops_now,
                 const cu_snap_t *cs);

/**
 * @brief Drive the IOmcu update's offer and progress; once a frame on the
 *        render side, after updrun_service().
 * @param unsafe ARMED, an arm waiting, or the supply's output on or coming
 * @param link_up whether the link to the IOmcu answers
 * @param cs the IOmcu update's state this frame
 * @param run_waits an update run waits to open UPDATES: the band line is
 *                  the run's, and an offer neither speaks nor opens
 */
void cu_render_service(bool unsafe, bool link_up, const cu_snap_t *cs,
                       bool run_waits);
