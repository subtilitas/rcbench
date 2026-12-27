/**
 * @file panel_esc_card.h
 * @brief panel_esc_card.c: the card requests of the ESC wire programmer and of
 *        programming for YGE ESCs.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#include "esc_card.h"
#include "panel_card_job.h"
#include "yge_card.h"

/**
 * @brief The hand-over of the card requests of the ESC wire programmer.
 *
 * Written by the render loop and the logger task, read by both; its counts
 * are atomics, the rest handed over by them (panel_card_job.h).
 */
extern card_job_t s_esc_card;

/**
 * @brief The request.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_esc_card.
 */
extern esc_card_req_t s_esc_card_req;

/**
 * @brief The answer.
 *
 * Written by the logger task, read by the render loop; handed over by
 * s_esc_card.
 */
extern esc_card_done_t s_esc_card_done;

/** @brief Runs the request handed over, on the logger task; nothing when none
 *         waits. */
void esc_card_serve(void);

/** @brief Whether a file request of the ESC wire programmer is out: handed to the
 *         logger task and not answered.
 *  @return true while one is */
bool esc_card_busy(void);

/**
 * @brief The hand-over of the card requests of programming for YGE ESCs.
 *
 * Written by the render loop and the logger task, read by both; its counts
 * are atomics, the rest handed over by them (panel_card_job.h).
 */
extern card_job_t s_yge_card;

/**
 * @brief The request.
 *
 * Written by the render loop, read by the logger task; handed over by
 * s_yge_card.
 */
extern yge_card_req_t s_yge_card_req;

/**
 * @brief The answer.
 *
 * Written by the logger task, read by the render loop; handed over by
 * s_yge_card.
 */
extern yge_card_done_t s_yge_card_done;

/** @brief Runs the request handed over, on the logger task; nothing when none
 *         waits. */
void yge_card_serve(void);

/** @brief Whether a file request of the YGE programmer is out: handed to the
 *         logger task and not answered.
 *  @return true while one is */
bool yge_card_busy(void);
