/**
 * @file
 * @brief The format of the card in the slot: the checks in their order, the
 *        card started afresh, FatFs's format over it (storage_mkfs.h) and
 *        the mount after it.  See storage_format.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "storage_format.h"

#include <stdlib.h>
#include <string.h>

/* ff.h first: diskio_impl.h uses its types without including it. */
#include "ff.h"
#include "diskio_impl.h"
#include "esp_log.h"
#include "sdmmc_cmd.h"
#include "storage.h"
#include "storage_mkfs.h"
#include "storage_priv.h"

/** @brief The log tag of the storage component. */
static const char *TAG = "storage";

/**
 * @brief Take @p n bytes into an FNV-1a hash (Fowler, Noll, Vo).
 * @param h the hash so far
 * @param p the bytes, first one first
 * @param n how many
 * @return the hash
 */
static uint32_t fnv(uint32_t h, const void *p, size_t n)
{
    const uint8_t *b = p;
    for (size_t i = 0u; i < n; ++i) {
        h = (h ^ b[i]) * 16777619u;
    }
    return h;
}

uint32_t storage_key_of(const sdmmc_card_t *card)
{
    const sdmmc_cid_t *c = &card->cid;
    const int field[] = { c->mfg_id, c->oem_id, c->revision, c->serial,
                          c->date, card->csd.capacity };
    const uint32_t h = fnv(fnv(2166136261u, field, sizeof(field)), c->name,
                           strnlen(c->name, sizeof(c->name)));
    return (h != 0u) ? h : 1u;
}

/**
 * @brief storage_disk_t read: the started card.
 * @param ctx the started card, an sdmmc_card_t
 * @param to  takes the sectors
 * @param at  the first
 * @param n   how many
 * @return true when all were read
 */
static bool card_get(void *ctx, uint8_t *to, uint32_t at, uint32_t n)
{
    return sdmmc_read_sectors(ctx, to, at, n) == ESP_OK;
}

/**
 * @brief storage_disk_t write: the started card.
 * @param ctx  the started card, an sdmmc_card_t
 * @param from what is written, DMA-capable
 * @param at   the first sector
 * @param n    how many
 * @return true when the card took all
 */
static bool card_put(void *ctx, const uint8_t *from, uint32_t at, uint32_t n)
{
    return sdmmc_write_sectors(ctx, from, at, n) == ESP_OK;
}

/**
 * @brief The checks the started card itself answers, then the writes.
 * @param req  the request
 * @param card the started card
 * @return CARD_FMT_OK with every write taken; else how it ended
 */
static card_fmt_code_t run(const storage_fmt_req_t *req, sdmmc_card_t *card)
{
    if (storage_key_of(card) != req->key) {
        return CARD_FMT_CHANGED;
    }
    const storage_disk_t disk = {
        /* ESP-IDF keeps the count in an int; 2TiB and more reads as 0 or as
         * what is left of it, 1TiB to 2TiB as a negative number. */
        .sectors = (uint32_t)card->csd.capacity,
        .read = card_get, .write = card_put, .ctx = card,
    };
    BYTE pdrv = 0xffu;
    if (card->csd.sector_size != 512
        || disk.sectors < STORAGE_FMT_SECTORS_MIN) {
        return CARD_FMT_SIZE;
    }
    if (ff_diskio_get_drive(&pdrv) != ESP_OK) {
        return CARD_FMT_MEMORY;
    }
    uint32_t total = 0u;
    if (!storage_mkfs_count(pdrv, &disk, req->work, req->work_size, &total)) {
        return CARD_FMT_SIZE;
    }
    /* The last check; the next call writes. */
    if (!req->go(req->ctx)) {
        return CARD_FMT_REFUSED;
    }
    ESP_LOGW(TAG, "format: the card is erased, %lu sectors written",
             (unsigned long)total);
    card_fmt_code_t r = storage_mkfs_clear(&disk, req->work);
    if (r == CARD_FMT_OK) {
        req->progress(STORAGE_MKFS_CLEARED, total, req->ctx);
        r = storage_mkfs_run(pdrv, &disk, req->work, req->work_size, total,
                             req->progress, req->ctx);
    }
    return r;
}

card_fmt_code_t storage_format(const storage_fmt_req_t *req,
                             storage_fmt_info_t *out)
{
    memset(out, 0, sizeof(*out));
    if (req->key == 0u) {
        return CARD_FMT_GONE;
    }
    if (req->work == NULL || req->work_size < STORAGE_FMT_WORK_MIN) {
        return CARD_FMT_MEMORY;
    }
    card_fmt_code_t r = storage_format_begin();
    if (r != CARD_FMT_OK) {
        return r;
    }
    char label[STORAGE_LABEL_SIZE];
    storage_format_label(label);
    sdmmc_card_t *card = calloc(1, sizeof(*card));
    if (card == NULL) {
        r = CARD_FMT_MEMORY;
    } else if (storage_format_card_up(card) != ESP_OK) {
        r = CARD_FMT_GONE;
    } else {
        r = run(req, card);
        storage_format_card_down();
    }
    free(card);
    const esp_err_t err = storage_format_end(
        (r == CARD_FMT_OK) ? label : NULL, out);
    if (r == CARD_FMT_OK && err != ESP_OK) {
        /* A card taken out behind the last write is no bad card. */
        r = (storage_card_state() == CARD_STATE_NONE) ? CARD_FMT_WRITE
                                                      : CARD_FMT_MOUNT;
    }
    if (r == CARD_FMT_OK) {
        ESP_LOGI(TAG, "format: done, type %u, clusters of %ukB",
                 (unsigned)out->fs_type, (unsigned)out->cluster_kb);
    } else {
        ESP_LOGW(TAG, "format: ended with code %u", (unsigned)r);
    }
    return r;
}
