/**
 * @file
 * @brief A stand-in for ESP-IDF, as far as settings_nvs.c needs it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
#define ESP_LOGE(tag, ...) ((void)(tag))
#define ESP_LOGW(tag, ...) ((void)(tag))
#define ESP_LOGI(tag, ...) ((void)(tag))
