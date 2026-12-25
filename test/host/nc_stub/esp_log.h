/* A stand-in for ESP-IDF, as far as test_nc_glue needs it.
 * SPDX-License-Identifier: MIT */
#pragma once
/** @brief Reads its arguments, as a log line does, and prints nothing. */
__attribute__((format(printf, 2, 3)))
static inline void nc_stub_log(const char *tag, const char *fmt, ...)
{
    (void)tag;
    (void)fmt;
}
#define ESP_LOGE(tag, ...) nc_stub_log(tag, __VA_ARGS__)
#define ESP_LOGW(tag, ...) nc_stub_log(tag, __VA_ARGS__)
#define ESP_LOGI(tag, ...) nc_stub_log(tag, __VA_ARGS__)
