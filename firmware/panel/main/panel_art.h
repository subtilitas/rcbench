/**
 * @file panel_art.h
 * @brief panel_art.c: the board's drawing, fetched from the IOmcu, kept and
 *        shown.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include "art_store.h"

/**
 * @brief The flash store of the boardart partition, NULL when there is none.
 *
 * Written by bring-up before the tasks start, read by the control task.
 */
extern const art_flash_t *s_artflash;

/**
 * @brief Whether a drawing fetch is under way.
 *
 * Written by the control task, read by the control task and the render loop;
 * atomic.
 */
extern atomic_bool s_artbusy;

/**
 * @brief Whether the kept copy of the drawing is being written.
 *
 * Written by the control task, read by the control task and the render loop;
 * atomic.
 */
extern atomic_bool s_keeping;

/**
 * @brief Guards the published drawing: s_drawpub, its size and its board.
 *
 * Mutex, made before the tasks start; the control task and the render loop
 * take it.
 */
extern SemaphoreHandle_t s_draw_lock;

/**
 * @brief The drawing the control task published, LINK_DRAW_MAX_BYTES in PSRAM.
 *
 * The pointer is set before the tasks start; the bytes are written by the
 * control task and read by the render loop, s_draw_lock.
 */
extern uint8_t *s_drawpub;

/**
 * @brief The render loop's copy of the drawing, in PSRAM.
 *
 * Render loop only.
 */
extern uint8_t *s_drawshow;

/**
 * @brief The picker asks for a board's drawing; UI task only.
 * @param board the board identity
 */
void drawing_for_picker(uint16_t board);

/**
 * @brief Ask again for the drawing when a publication came since the picker
 *        last asked; UI task only.
 */
void drawing_follow(void);

/** @brief One step of the keep of the board's drawing; control task. */
void art_keep_service(void);

/**
 * @brief End the fetch of the board's drawing.
 * @param why the reason, for the log
 */
void art_stop(const char *why);

/**
 * @brief On the link-up edge, withdraw the last drawing and begin the fetch
 *        of this one.
 * @param board the board identity the IOmcu reported
 */
void art_begin(uint16_t board);

/** @brief One bounded slice of the drawing's fetch; control task. */
void art_slice(void);
