/**
 * @file
 * @brief A stand-in for ESP-IDF, as far as the suites of the node core and of
 *         node_vals.c need it: the suite defines the calls.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
#include "freertos/FreeRTOS.h"
void vTaskDelay(TickType_t ticks);
int xTaskCreate(void (*task)(void *), const char *name, uint32_t stack,
                void *arg, unsigned prio, void *handle);
void nc_stub_enter(portMUX_TYPE *m);
void nc_stub_exit(portMUX_TYPE *m);
#define taskENTER_CRITICAL(m) nc_stub_enter(m)
#define taskEXIT_CRITICAL(m)  nc_stub_exit(m)
