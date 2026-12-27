/**
 * @file
 * @brief The critical sections of freertos/task.h, and the calls of a file that
 *         makes a task: its suite defines them.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
#include "freertos/FreeRTOS.h"
#define pdPASS 1
#define pdMS_TO_TICKS(ms) ((TickType_t)(ms))
typedef void *TaskHandle_t;
void vTaskDelay(TickType_t ticks);
BaseType_t xTaskCreatePinnedToCore(void (*fn)(void *arg), const char *name,
                                   uint32_t stack, void *arg, UBaseType_t prio,
                                   TaskHandle_t *out, int core);
