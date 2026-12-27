/**
 * @file
 * @brief A stand-in for NimBLE's port on ESP-IDF, as nc_ble.c starts it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
typedef int esp_err_t;
#define ESP_OK 0
struct ble_npl_eventq;
esp_err_t nimble_port_init(void);
void nimble_port_run(void);
struct ble_npl_eventq *nimble_port_get_dflt_eventq(void);
const char *esp_err_to_name(esp_err_t e);
