/**
 * @file panel_yge.h
 * @brief panel_yge.c: programming for YGE ESCs in the control task.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "yge_link.h"
#include "yge_prog.h"

/** @brief The YGE_PROG page's module (4.42).  Control task only. */
extern yge_link_t s_yge_link;

/**
 * @brief The gate the commands of programming for YGE ESCs are claimed at.
 *
 * Claimed by the render loop and the control task; atomic words.
 */
extern yge_prog_gate_t s_yge_gate;

/**
 * @brief The commands of programming for YGE ESCs.
 *
 * Queue, made before the tasks start: the render loop sends, the control task
 * takes.
 */
extern QueueHandle_t s_yge_q;

/** @brief Those commands; control task, before yge_pass(). */
void yge_commands(void);

/** @brief What the model of programming for YGE ESCs is fed; under the
 *         snapshot's lock.
 *  @param f receives the feed */
void yge_publish(yge_prog_feed_t *f);

/** @brief One pass of the YGE_PROG page's module and a stop; control task,
 *         every pass.
 *  @param link_up whether the IOmcu answers */
void yge_pass(bool link_up);

/** @brief Whether the YGE_PROG page holds a pin.
 *  @return true while it does */
bool yge_taken(void);

/** @brief The programming port the YGE_PROG page holds, as last read.
 *  @return 0 to 3; -1 while it holds none */
int yge_taken_port(void);

/** @brief The YGE programmer's errors, counted since the panel's start.
 *  @return the count, modulo 2^32 */
uint32_t yge_faults(void);
