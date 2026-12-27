/**
 * @file
 * @brief The node core's NVS backend (nc_nvs.h): U8 and U16 records with
 *        nvs_get_u8/u16 and nvs_set_u8/u16, texts with nvs_get_str and
 *        nvs_set_str, blobs with nvs_get_blob (the stored size must be the
 *        record's) and nvs_set_blob; every write and erase is committed.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nc_nvs.h"

#include <string.h>

#include "nvs.h"

/**
 * @brief What an NVS read's result says of the record.
 * @param e the result of nvs_open() or nvs_get_*()
 * @return NCORE_READ_*
 */
static ncore_read_t read_of(esp_err_t e)
{
    return e == ESP_OK                  ? NCORE_READ_OK
           : e == ESP_ERR_NVS_NOT_FOUND ? NCORE_READ_NONE
                                        : NCORE_READ_ERROR;
}

/**
 * @brief Read a record (ncore_store_t's get).
 * @param ctx unused
 * @param r   the record
 * @param buf receives the value
 * @param n   its size, checked by ncore_load()
 * @return NCORE_READ_NONE when NVS has no such namespace or key; NCORE_READ_ERROR
 *         when it does not fit or NVS failed
 */
static ncore_read_t nvs_rec_get(void *ctx, const ncore_rec_t *r, void *buf, size_t n)
{
    nvs_handle_t h;
    esp_err_t e;
    size_t len = n;
    (void)ctx;
    e = nvs_open(r->ns, NVS_READONLY, &h);
    if (e != ESP_OK) {
        return read_of(e);
    }
    switch (r->kind) {
    case NCORE_REC_U8:
        e = nvs_get_u8(h, r->key, buf);
        break;
    case NCORE_REC_U16:
        e = nvs_get_u16(h, r->key, buf);
        break;
    case NCORE_REC_STR:
        e = nvs_get_str(h, r->key, buf, &len);
        break;
    default:
        e = nvs_get_blob(h, r->key, buf, &len);
        if (e == ESP_OK && len != n) {
            e = ESP_ERR_NVS_INVALID_LENGTH;
        }
        break;
    }
    nvs_close(h);
    return read_of(e);
}

/**
 * @brief Write a record and commit it (ncore_store_t's set).
 * @param ctx unused
 * @param r   the record
 * @param buf the value
 * @param n   its size, checked by ncore_save()
 * @return false when NVS failed
 */
static bool nvs_rec_set(void *ctx, const ncore_rec_t *r, const void *buf,
                        size_t n)
{
    nvs_handle_t h;
    esp_err_t e;
    (void)ctx;
    if (nvs_open(r->ns, NVS_READWRITE, &h) != ESP_OK) {
        return false;
    }
    switch (r->kind) {
    case NCORE_REC_U8:
        e = nvs_set_u8(h, r->key, *(const uint8_t *)buf);
        break;
    case NCORE_REC_U16: {
        uint16_t v;
        memcpy(&v, buf, sizeof v);
        e = nvs_set_u16(h, r->key, v);
        break;
    }
    case NCORE_REC_STR:
        e = nvs_set_str(h, r->key, buf);
        break;
    default:
        e = nvs_set_blob(h, r->key, buf, n);
        break;
    }
    if (e == ESP_OK) {
        e = nvs_commit(h);
    }
    nvs_close(h);
    return e == ESP_OK;
}

/**
 * @brief Remove a record and commit (ncore_store_t's erase).
 * @param ctx unused
 * @param r   the record
 * @return true when it is gone, also when none was stored
 */
static bool nvs_rec_erase(void *ctx, const ncore_rec_t *r)
{
    nvs_handle_t h;
    (void)ctx;
    if (nvs_open(r->ns, NVS_READWRITE, &h) != ESP_OK) {
        return false;
    }
    esp_err_t e = nvs_erase_key(h, r->key);
    if (e == ESP_ERR_NVS_NOT_FOUND) {
        e = ESP_OK;
    }
    if (e == ESP_OK) {
        e = nvs_commit(h);
    }
    nvs_close(h);
    return e == ESP_OK;
}

const ncore_store_t nc_nvs = {
    .get = nvs_rec_get,
    .set = nvs_rec_set,
    .erase = nvs_rec_erase,
    .ctx = NULL,
};
