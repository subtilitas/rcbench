/**
 * @file hitec_files.h
 * @brief hitec_files.c: the Hitec programmer's servo files.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#include "hitec_card.h"
#include "panel_card_job.h"

/**
 * @brief The hand-over of the Hitec programmer's servo file request.
 *
 * Written by the render loop and the logger task, read by both; its counts
 * are atomics, the rest handed over by them (panel_card_job.h).
 */
extern card_job_t s_hitec_card;

/**
 * @brief The request.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_hitec_card.
 */
extern hitec_card_req_t s_hitec_card_req;

/**
 * @brief The answer.
 *
 * Written by the logger task, read by the render loop; handed over by
 * s_hitec_card.
 */
extern hitec_card_done_t s_hitec_card_done;

/**
 * @brief Run the request handed over on the logger task.  Nothing when
 *        none waits.
 */
void hitec_card_serve(void);

/** @brief Whether a file request of the Hitec programmer is out: handed to the
 *         logger task and not answered.
 *  @return true while one is */
bool hitec_card_busy(void);
