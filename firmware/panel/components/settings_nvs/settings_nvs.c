/**
 * @file
 * @brief NVS (non-volatile storage) backing for the settings model.
 *
 * Values are stored one key at a time rather than as a blob, so a schema that
 * gains or loses an entry does not invalidate the rest: an unknown key is
 * ignored on load and a missing one keeps its default.
 *
 * SPDX-License-Identifier: MIT
 */

#include "settings.h"

#include <string.h>

#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "settings_sensors.h"

/** @brief The log tag. */
static const char *TAG = "settings";
/** @brief The NVS namespace of every setting. */
static const char *NAMESPACE = "bench";

/**
 * @brief The key of the port numbers under way: every number that names a
 *        port of the rbmod carrier with the two keys that say in which order,
 *        as one blob.
 *
 * A save writes one key after the other.  When the order moves, a power cut
 * between them would leave some numbers of the new order beside the old
 * key, and the next start would move them again.  NVS writes a blob whole or
 * not at all: it goes first, a load takes it over the single keys, and it is
 * erased once they are written.  A load that finds it asks for a save, so it
 * does not stay to go over numbers an older image, which does not read it,
 * writes later.
 */
static const char *const PORTS_KEY = "ports_move";

/** @brief The settings PORTS_KEY holds: the order's two keys, two ports and
 *         the SENSORS WATCHES rows. */
#define PORTS_COUNT (4 + SET_INA_CHANNELS)

/**
 * @brief The setting at place @p i of PORTS_KEY.
 * @param i 0 to PORTS_COUNT - 1
 * @return the setting
 */
static setting_id_t ports_id(int i)
{
    static const setting_id_t k_ids[4] = { SET_RBMOD_REV, SET_RBMOD_PORTS,
                                           SET_SERVO_TARGET, SET_RX_PORT };
    return (i < 4) ? k_ids[i] : SET_INA_W(i - 4);
}

/**
 * @brief Read PORTS_KEY.
 * @param h   the open namespace
 * @param raw takes PORTS_COUNT values, x 1000
 * @return whether a whole one is there
 */
static bool ports_read(nvs_handle_t h, int32_t *raw)
{
    size_t len = PORTS_COUNT * sizeof(*raw);
    return nvs_get_blob(h, PORTS_KEY, raw, &len) == ESP_OK
           && len == PORTS_COUNT * sizeof(*raw);
}

/**
 * @brief Whether the order the port numbers are kept in moves with this save.
 * @param h      the open namespace
 * @param values the values to save
 * @return true when one of the order's two keys differs from the kept one
 */
static bool ports_move(nvs_handle_t h, const float *values)
{
    for (int i = 0; i < 2; ++i) {
        const setting_def_t *d = settings_def(ports_id(i));
        int32_t raw = (int32_t)(d->def * 1000.0f);
        (void)nvs_get_i32(h, d->key, &raw);
        if (raw != (int32_t)(values[ports_id(i)] * 1000.0f)) {
            return true;
        }
    }
    return false;
}

/**
 * @brief Load the numbers, each stored x 1000 as an i32 under its key.
 * @param values Takes the values found; the others keep theirs.
 * @param count  The settings.
 * @return Whether at least one value was found.
 */
static bool nvs_load(float *values, int count)
{
    nvs_handle_t h;
    if (nvs_open(NAMESPACE, NVS_READONLY, &h) != ESP_OK) {
        ESP_LOGI(TAG, "no stored settings; using defaults");
        return false;
    }
    int found = 0;
    for (int i = 0; i < count; ++i) {
        const setting_def_t *d = settings_def((setting_id_t)i);
        if (!d || !d->key) {
            continue;
        }
        int32_t raw = 0;
        /* Stored as milli-units so a float survives an integer key without
         * dragging a blob format along. */
        if (nvs_get_i32(h, d->key, &raw) == ESP_OK) {
            values[i] = (float)raw / 1000.0f;
            ++found;
        }
    }
    int32_t ports[PORTS_COUNT];
    if (count == SETTING_COUNT && ports_read(h, ports)) {
        /* The last save was cut: its port numbers, all of one order. */
        for (int i = 0; i < PORTS_COUNT; ++i) {
            values[ports_id(i)] = (float)ports[i] / 1000.0f;
            ++found;
        }
        settings_ask_rewrite();
    }
    nvs_close(h);
    ESP_LOGI(TAG, "loaded %d/%d settings", found, count);
    return found > 0;
}

/**
 * @brief Save the numbers, x 1000 as i32, one key each.
 * @param values The values.
 * @param count  The settings.
 * @return Whether every value and the commit went.
 */
static bool nvs_save(const float *values, int count)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open(NAMESPACE, NVS_READWRITE, &h);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "nvs_open: %s", esp_err_to_name(err));
        return false;
    }
    int32_t ports[PORTS_COUNT];
    const bool cut = ports_read(h, ports);
    const bool move = count == SETTING_COUNT
                      && (cut || ports_move(h, values));
    if (move) {
        for (int i = 0; i < PORTS_COUNT; ++i) {
            ports[i] = (int32_t)(values[ports_id(i)] * 1000.0f);
        }
        err = nvs_set_blob(h, PORTS_KEY, ports, sizeof(ports));
        if (err != ESP_OK) {
            /* Nothing is written yet: what the last save kept stands. */
            ESP_LOGE(TAG, "nvs_set_blob: %s", esp_err_to_name(err));
            nvs_close(h);
            return false;
        }
    }
    /*
     * Every key is checked.  A refused nvs_set_i32() leaves that key holding
     * what the last successful save wrote, so an unchecked one commits a set
     * that is part new and part old and reads back cleanly at the next boot.
     */
    bool wrote = true;
    for (int i = 0; i < count; ++i) {
        const setting_def_t *d = settings_def((setting_id_t)i);
        if (!d || !d->key) {
            continue;
        }
        if (!wrote && i >= (int)SET_RXP_SUM && i <= (int)SET_RXP_SUM_END) {
            /* The receiver map's last sum says that the keys before it are
             * of one save: none of the map goes after a refused key. */
            continue;
        }
        esp_err_t set = nvs_set_i32(h, d->key,
                                    (int32_t)(values[i] * 1000.0f));
        if (set != ESP_OK) {
            ESP_LOGE(TAG, "nvs_set_i32(%s): %s", d->key,
                     esp_err_to_name(set));
            wrote = false;
        }
    }
    if (move && wrote) {
        const esp_err_t gone = nvs_erase_key(h, PORTS_KEY);
        if (gone != ESP_OK) {
            /* It holds the values just written; the next save tries again. */
            ESP_LOGW(TAG, "nvs_erase_key: %s", esp_err_to_name(gone));
        }
    }
    /*
     * nvs_commit() answers ESP_OK for any valid handle on this version of
     * ESP-IDF, so it cannot report what the writes above did.  It is still
     * checked, because that is a property of the version and not of the
     * interface.
     */
    err = nvs_commit(h);
    nvs_close(h);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "nvs_commit: %s", esp_err_to_name(err));
        return false;
    }
    if (wrote) {
        ESP_LOGI(TAG, "settings saved");
    }
    return wrote;
}

/**
 * @brief Load the strings, one NVS string key each, under the same
 *        namespace.  A key that is missing keeps its default, as a
 *        number's does.
 * @param texts Takes the strings found.
 * @param count The strings.
 * @return Whether the namespace opened.
 */
static bool nvs_load_text(char (*texts)[SETTINGS_TEXT_MAX], int count)
{
    nvs_handle_t h;
    if (nvs_open(NAMESPACE, NVS_READONLY, &h) != ESP_OK) {
        return false;
    }
    for (int i = 0; i < count; ++i) {
        const char *key = settings_text_key((setting_text_id_t)i);
        if (key == NULL) {
            continue;
        }
        char buf[SETTINGS_TEXT_MAX];
        size_t len = sizeof(buf);
        if (nvs_get_str(h, key, buf, &len) == ESP_OK) {
            buf[sizeof(buf) - 1] = '\0';
            memcpy(texts[i], buf, sizeof(buf));
        }
    }
    nvs_close(h);
    return true;
}

/**
 * @brief Save the strings, one key each.
 * @param texts The strings.
 * @param count The strings' count.
 * @return Whether every string and the commit went.
 */
static bool nvs_save_text(const char (*texts)[SETTINGS_TEXT_MAX], int count)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open(NAMESPACE, NVS_READWRITE, &h);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "nvs_open: %s", esp_err_to_name(err));
        return false;
    }
    bool wrote = true;
    for (int i = 0; i < count; ++i) {
        const char *key = settings_text_key((setting_text_id_t)i);
        if (key == NULL) {
            continue;
        }
        const esp_err_t set = nvs_set_str(h, key, texts[i]);
        if (set != ESP_OK) {
            ESP_LOGE(TAG, "nvs_set_str(%s): %s", key, esp_err_to_name(set));
            wrote = false;
        }
    }
    err = nvs_commit(h);
    nvs_close(h);
    return wrote && err == ESP_OK;
}

/** @brief The store settings_nvs_store() hands out. */
static const settings_store_t s_store = { nvs_load, nvs_save, nvs_load_text,
                                          nvs_save_text };

/** @brief The handle nvs_forget() erases through, open in forget_retired(). */
static nvs_handle_t s_forget_h;

/**
 * @brief Erase one retired key.
 * @param key The key.
 * @return Whether NVS held it.
 */
static bool nvs_forget(const char *key)
{
    if (nvs_erase_key(s_forget_h, key) != ESP_OK) {
        return false;
    }
    ESP_LOGI(TAG, "erased the retired key %s", key);
    return true;
}

/** @brief Erase the keys no build reads (settings_forget_retired()). */
static void forget_retired(void)
{
    if (nvs_open(NAMESPACE, NVS_READWRITE, &s_forget_h) != ESP_OK) {
        return;
    }
    if (settings_forget_retired(nvs_forget) > 0) {
        (void)nvs_commit(s_forget_h);
    }
    nvs_close(s_forget_h);
}

/*
 * A store that cannot be brought up must not stop the bench from booting:
 * settings_init() runs on the schema defaults when the store is NULL, which
 * is a working bench with unsaved settings.
 */
const settings_store_t *settings_nvs_store(void)
{
    static bool inited = false;
    static bool usable = false;
    if (!inited) {
        inited = true;
        esp_err_t err = nvs_flash_init();
        if (err == ESP_ERR_NVS_NO_FREE_PAGES ||
            err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
            err = nvs_flash_erase();
            if (err == ESP_OK) {
                err = nvs_flash_init();
            }
        }
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "nvs unavailable (%s); running on defaults",
                     esp_err_to_name(err));
        }
        usable = (err == ESP_OK);
        if (usable) {
            forget_retired();
        }
    }
    return usable ? &s_store : NULL;
}
