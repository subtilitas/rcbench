/**
 * @file
 * @brief The test seam of upd_run.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "upd_run.h"

/**
 * @brief What holds the opening back now.
 * @param f the feed; NULL is UPD_RUN_WAIT_NONE
 * @return the first of unsafe, radio and install that holds
 */
upd_run_wait_t upd_run_wait(const upd_run_feed_t *f);

/**
 * @brief The band's line for a wait.
 * @param w the wait
 * @return its text ID; TX_ALERT_RUN_WAIT_SAFE for UPD_RUN_WAIT_NONE
 */
ui_text_id_t upd_run_wait_text(upd_run_wait_t w);
