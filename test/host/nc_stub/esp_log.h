/**
 * @file
 * @brief A stand-in for ESP-IDF, as far as test_nc_glue needs it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
#ifdef NC_STUB_LOG
/** @brief The suite's own log (the define names it). */
__attribute__((format(printf, 2, 3)))
void NC_STUB_LOG(const char *tag, const char *fmt, ...);
#define nc_stub_log NC_STUB_LOG
#else
/** @brief Reads its arguments, as a log line does, and prints nothing. */
__attribute__((format(printf, 2, 3)))
static inline void nc_stub_log(const char *tag, const char *fmt, ...)
{
    (void)tag;
    (void)fmt;
}
#endif
#define ESP_LOGE(tag, ...) nc_stub_log(tag, __VA_ARGS__)
#define ESP_LOGW(tag, ...) nc_stub_log(tag, __VA_ARGS__)
#define ESP_LOGI(tag, ...) nc_stub_log(tag, __VA_ARGS__)
