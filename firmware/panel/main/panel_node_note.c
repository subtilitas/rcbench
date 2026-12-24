/**
 * @file panel_node_note.c
 * @brief See panel_node_note.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_node_note.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_log.h"
#include "nvs.h"

#include "outputs_node.h"
#include "servo_node_prep.h"
#include "servo_run.h"
#include "ui_screen.h"

/** @brief The console lines' tag. */
static const char *TAG = "node_note";

/** @brief The note's own namespace: clearing the settings leaves it. */
#define NOTE_SPACE "node_prep"
/** @brief Its key. */
#define NOTE_KEY "note"

/**
 * @brief The note stored, on app_main.
 * @param ctx  Not used.
 * @param note The note.
 * @param n    Its bytes, 0 takes it out.
 * @return true once the flash holds it.
 */
static bool keep(void *ctx, const uint8_t *note, size_t n)
{
    (void)ctx;
    nvs_handle_t h;
    esp_err_t err = nvs_open(NOTE_SPACE, NVS_READWRITE, &h);
    if (err == ESP_OK) {
        err = (n > 0u) ? nvs_set_blob(h, NOTE_KEY, note, n)
                       : nvs_erase_key(h, NOTE_KEY);
        err = (n == 0u && err == ESP_ERR_NVS_NOT_FOUND) ? ESP_OK : err;
        err = (err == ESP_OK) ? nvs_commit(h) : err;
        nvs_close(h);
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%u bytes: %s", (unsigned)n, esp_err_to_name(err));
    }
    return err == ESP_OK;
}

void panel_node_note_init(void)
{
    static uint8_t note[SNP_NOTE_MAX];
    size_t n = 0u;
    nvs_handle_t h;
    if (nvs_open(NOTE_SPACE, NVS_READONLY, &h) == ESP_OK) {
        n = sizeof(note);
        const esp_err_t err = nvs_get_blob(h, NOTE_KEY, note, &n);
        if (err == ESP_ERR_NVS_NOT_FOUND) {
            n = 0u;
        } else if (err != ESP_OK) {
            ESP_LOGE(TAG, "read: %s", esp_err_to_name(err));
            note[0] = 0u;
            n = 1u;                 /* there is one, and it does not read */
        }
        nvs_close(h);
    }
    servo_run_node_store(keep, NULL, note, n);
    outputs_node_set_written(servo_run_node_written);
}

void panel_node_note_frame(void)
{
    const char *say = servo_run_node_say();
    if (say != NULL) {
        ui_router_set_notice(say);
    }
}
