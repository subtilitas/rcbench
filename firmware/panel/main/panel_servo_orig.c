/**
 * @file panel_servo_orig.c
 * @brief See panel_servo_orig.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_servo_orig.h"

#include <stddef.h>
#include <stdint.h>

#include "esp_attr.h"
#include "esp_cache.h"
#include "esp_log.h"
#include "nvs.h"

#include "panel_time.h"
#include "servo_orig_keep.h"

/** @brief The console lines' tag. */
static const char *TAG = "servo_orig";

/** @brief The records' own namespace: clearing the settings leaves it. */
#define ORIG_SPACE "servo_orig"
/** @brief Their key. */
#define ORIG_KEY "list"

/** @brief The two copies that a restart leaves and a power-up does not: each
 *         has its own check sum.  An image with another layout of the memory
 *         finds bytes that do not read. */
static __NOINIT_ATTR uint8_t s_mem[2][SERVO_ORIG_BYTES];

/**
 * @brief A copy just written goes from the cache to the memory: a reset by
 *        the watchdog clears the cache, and leaves the memory.
 *
 * On the frame's task.  At most 20 lines of 64 bytes; the time is not
 * measured.
 *
 * @param p The copy.
 * @param n How many bytes.
 */
static void sync(const uint8_t *p, size_t n)
{
    const esp_err_t err =
        esp_cache_msync((void *)(uintptr_t)p, n,
                        ESP_CACHE_MSYNC_FLAG_DIR_C2M
                            | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "cache: %s", esp_err_to_name(err));
    }
}

/**
 * @brief The records into the flash.
 * @param buf The bytes.
 * @param n   How many.
 * @return true once the flash holds them.
 */
static bool store(const uint8_t *buf, size_t n)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open(ORIG_SPACE, NVS_READWRITE, &h);
    if (err == ESP_OK) {
        err = nvs_set_blob(h, ORIG_KEY, buf, n);
        err = (err == ESP_OK) ? nvs_commit(h) : err;
        nvs_close(h);
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%u bytes: %s", (unsigned)n, esp_err_to_name(err));
    }
    return err == ESP_OK;
}

void panel_servo_orig_init(void)
{
    static EXT_RAM_BSS_ATTR uint8_t flash[SERVO_ORIG_BYTES];
    size_t n = 0u;
    nvs_handle_t h;
    if (nvs_open(ORIG_SPACE, NVS_READONLY, &h) == ESP_OK) {
        n = sizeof(flash);
        const esp_err_t err = nvs_get_blob(h, ORIG_KEY, flash, &n);
        if (err != ESP_OK) {
            n = 0u;
            if (err != ESP_ERR_NVS_NOT_FOUND) {
                ESP_LOGE(TAG, "read: %s", esp_err_to_name(err));
            }
        }
        nvs_close(h);
    }
    servo_orig_keep_start(s_mem, flash, n);
    servo_orig_keep_sync(sync);
}

void panel_servo_orig_frame(bool may)
{
    servo_orig_keep_frame(may, now_ms(), store);
}
