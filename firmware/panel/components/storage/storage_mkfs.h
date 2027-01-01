/**
 * @file
 * @brief A partition and an empty volume written to a disk that is a table
 *        of functions, by FatFs's f_mkfs() (ff.c, R0.16).
 *
 * Private to the component.  Nothing here knows a card, so the host suite
 * runs it with FatFs on a disk in memory whose power goes at every write.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "storage_format.h"

/** @brief A disk of 512 byte sectors. */
typedef struct {
    uint32_t sectors;  /**< its size */
    /**
     * @brief Read @p n sectors.
     * @param ctx @p ctx of the disk
     * @param to  takes them
     * @param at  the first
     * @param n   how many
     * @return true when all were read
     */
    bool (*read)(void *ctx, uint8_t *to, uint32_t at, uint32_t n);
    /**
     * @brief Write @p n sectors.
     * @param ctx  @p ctx of the disk
     * @param from what is written, whole sectors
     * @param at   the first
     * @param n    how many
     * @return true when the disk took all
     */
    bool (*write)(void *ctx, const uint8_t *from, uint32_t at, uint32_t n);
    void *ctx;         /**< handed to both */
} storage_disk_t;

/** @brief The sectors storage_mkfs_clear() writes, in two writes. */
#define STORAGE_MKFS_CLEARED 2u

/**
 * @brief Count what a format of @p disk writes, with nothing written: the
 *        same f_mkfs() over a disk that only counts.
 * @param pdrv  a free FatFs drive
 * @param disk  the disk; neither read nor written
 * @param work  the buffer
 * @param size  its bytes
 * @param total takes the sectors, storage_mkfs_clear()'s included
 * @return false where f_mkfs() makes no volume of this size
 */
bool storage_mkfs_count(uint8_t pdrv, const storage_disk_t *disk,
                        uint8_t *work, size_t size, uint32_t *total);

/**
 * @brief Clear sector 0, in a write of its own, then sector 1, where a GPT
 *        (GUID partition table) has its header.  Afterwards the disk holds
 *        no volume.
 *
 * Sector 0 is read back: a card that protects itself can take a write
 * without an error and keep what it held.
 *
 * @param disk the disk
 * @param work the buffer, 1024 bytes or more
 * @return CARD_FMT_OK; CARD_FMT_PROTECTED when sector 0 holds what it
 *         held; CARD_FMT_WRITE for any other failure
 */
card_fmt_code_t storage_mkfs_clear(const storage_disk_t *disk, uint8_t *work);

/**
 * @brief Write the partition and the volume, sector 0 last.
 *
 * f_mkfs() passes over some failed writes; here every write after a failed
 * one is refused, so sector 0 stays clear.
 *
 * @param pdrv     a free FatFs drive
 * @param disk     the disk, cleared
 * @param work     the buffer
 * @param size     its bytes
 * @param total    storage_mkfs_count()'s
 * @param progress called after each write with the sectors done and @p total
 * @param ctx      handed to @p progress
 * @return CARD_FMT_OK or CARD_FMT_WRITE
 */
card_fmt_code_t storage_mkfs_run(uint8_t pdrv, const storage_disk_t *disk,
                               uint8_t *work, size_t size, uint32_t total,
                               void (*progress)(uint32_t done, uint32_t total,
                                                void *ctx),
                               void *ctx);
