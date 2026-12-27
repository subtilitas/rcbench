/**
 * @file panel_hitec.h
 * @brief panel_hitec.c: the Hitec programmer in the control task.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "hitec_link.h"
#include "hitec_prog.h"

/**
 * @brief The Hitec programmer's commands.
 *
 * Queue, made before the tasks start: the render loop sends, the control task
 * takes.
 */
extern QueueHandle_t s_hitec_q;

/** @brief The HITEC page's module (4.23).  Control task only. */
extern hitec_link_t s_hitec_link;

/**
 * @brief The gate the Hitec programmer's commands are claimed at.
 *
 * Claimed by the render loop and the control task; atomic words.
 */
extern hitec_prog_gate_t s_hitec_gate;

/** @brief The Hitec programmer's commands, at most 4 a pass; control task. */
void hitec_commands(void);

/** @brief One pass of the HITEC page's module; control task, every pass.
 *  @param link_up whether the IOmcu answers */
void hitec_pass(bool link_up);

/** @brief Whether the HITEC page holds a port or a request runs.
 *  @return true while it does */
bool hitec_taken(void);

/** @brief The port the HITEC page holds, as last read.
 *  @return 0 to 3; -1 while it holds none */
int hitec_taken_port(void);

/** @brief The Hitec programmer's errors, counted since the panel's start.
 *  @return the count, modulo 2^32 */
uint32_t hitec_faults(void);

/** @brief What the Hitec programmer's model is fed; under the snapshot's
 *         lock.
 *  @param f receives the feed */
void hitec_publish(hitec_prog_feed_t *f);
