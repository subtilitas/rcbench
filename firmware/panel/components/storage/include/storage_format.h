/**
 * @file
 * @brief Erase the SD (Secure Digital) card and put a new, empty volume on
 *        it: FAT32 (File Allocation Table) below 32GiB, exFAT (extended FAT)
 *        from there, FAT16 up to 2GiB.
 *
 * The one call in the panel that erases a card.  It is made by cardjob for
 * the screen FORMAT CARD and nowhere else (test/tools/
 * test_format_callers.py holds that), under the card's job lock.
 *
 * Nothing is written before every check has passed: no hold on the card
 * (storage_hold()), the card of the press in the slot (storage_card_key()),
 * a size FatFs can format, the format run once without writing, and the
 * caller's own gate, asked last.
 *
 * The first write clears sector 0 and the last one writes the partition
 * table into it, so a card whose power goes, or which is pulled out, in
 * between reads as not formatted and can be formatted again.  It never
 * reads as a volume with damaged files.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "card_fmt_code.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The fewest sectors of 512 bytes a card needs: 32MiB. */
#define STORAGE_FMT_SECTORS_MIN 65536u
/** @brief The least a format's buffer holds: 4KiB. */
#define STORAGE_FMT_WORK_MIN    4096u

/** @brief What a format is asked with. */
typedef struct {
    /** @brief The card of the press, storage_card_key(); 0 is refused. */
    uint32_t key;
    /** @brief The writes' buffer, internal and DMA-capable (direct memory
     *         access), STORAGE_FMT_WORK_MIN bytes or more. */
    uint8_t *work;
    size_t   work_size;  /**< its bytes */
    /**
     * @brief The caller's gate, asked once, immediately before the first
     *        write.
     * @param ctx @p ctx of the request
     * @return false to refuse the format with nothing written
     */
    bool (*go)(void *ctx);
    /**
     * @brief A write is done.
     * @param done  the sectors written
     * @param total the sectors the format writes
     * @param ctx   @p ctx of the request
     */
    void (*progress)(uint32_t done, uint32_t total, void *ctx);
    void *ctx;           /**< handed to @p go and @p progress */
} storage_fmt_req_t;

/** @brief The new volume. */
typedef struct {
    uint8_t  fs_type;     /**< FatFs's FS_FAT12 (1) to FS_EXFAT (4)      */
    uint16_t cluster_kb;  /**< a cluster, KiB                            */
    uint32_t sectors;     /**< the card's sectors of 512 bytes           */
} storage_fmt_info_t;

/**
 * @brief Erase the card in the slot and mount an empty volume with the old
 *        label, or RCBENCH where there was none.
 *
 * Takes seconds: a 32GB card takes 485 writes of 7.8MB in all, a 64GB card
 * 159 of 2.2MB.  Meanwhile storage_hold() refuses, storage_check() does not
 * mount and storage_card_state() is CARD_STATE_NONE; neither waits.  On
 * every return the card in the slot is mounted again where it mounts.
 *
 * @param req the request; @p req->go and @p req->progress set
 * @param out takes the new volume on CARD_FMT_OK, zeros otherwise
 * @return how it ended
 */
card_fmt_code_t storage_format(const storage_fmt_req_t *req,
                             storage_fmt_info_t *out);

#ifdef __cplusplus
}
#endif
