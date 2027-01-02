/**
 * @file
 * @brief A card in memory for test_storage_mkfs_fat: up to 2TiB of sectors
 *         of which only the written ones take memory, under FatFs as the panel
 *         builds it, with a power cut after any number of writes, and the
 *         cards it holds before a format.
 *
 * A cut leaves the write it falls into either out or half done: a card takes
 * the sectors of one write in their order.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "ff.h"
#include "diskio_impl.h"
#include "storage_mkfs.h"

#define RIG_SECTOR 512u
#define RIG_CHUNK  256u                 /* sectors kept together */

static uint8_t **g_chunk;               /* NULL: never written, reads 0 */
static uint32_t  g_size;                /* sectors */
static int       g_cut;                 /* writes until the power goes; -1 */
static bool      g_half;                /* the cut's write is half done */
static bool      g_power;
static unsigned  g_writes;              /* write calls taken */
static uint64_t  g_bytes;
static bool      g_first_was_0;         /* the first write is sector 0 alone */
static uint32_t  g_last_at;             /* the last write's first sector */
static const ff_diskio_impl_t *g_impl;  /* while a format has the drive */
static FATFS     g_fs;

static void rig_free(void)
{
    for (uint32_t i = 0u; g_chunk != NULL && i <= (g_size - 1u) / RIG_CHUNK;
         ++i) {
        free(g_chunk[i]);
    }
    free((void *)g_chunk);
    g_chunk = NULL;
}

static void rig_power(void)
{
    g_power = true;
    g_cut = -1;
    g_half = false;
    g_writes = 0u;
    g_bytes = 0u;
    g_first_was_0 = false;
}

/* A card of @p sectors that was never written. */
static void rig_new(uint32_t sectors)
{
    (void)f_mount(NULL, "0:", 0);
    rig_free();
    g_size = sectors;
    g_chunk = (uint8_t **)calloc((sectors - 1u) / RIG_CHUNK + 1u, sizeof(*g_chunk));
    if (g_chunk == NULL) {
        abort();
    }
    rig_power();
}

static uint8_t *rig_sector(uint32_t at, bool make)
{
    uint8_t **c = &g_chunk[at / RIG_CHUNK];
    if (*c == NULL && make) {
        *c = calloc(RIG_CHUNK, RIG_SECTOR);
        if (*c == NULL) {
            abort();
        }
    }
    return (*c == NULL) ? NULL : *c + (at % RIG_CHUNK) * RIG_SECTOR;
}

static bool rig_get(void *ctx, uint8_t *to, uint32_t at, uint32_t n)
{
    (void)ctx;
    if (!g_power || at >= g_size || n > g_size - at) {
        return false;
    }
    for (uint32_t i = 0u; i < n; ++i) {
        const uint8_t *s = rig_sector(at + i, false);
        if (s == NULL) {
            memset(to + i * RIG_SECTOR, 0, RIG_SECTOR);
        } else {
            memcpy(to + i * RIG_SECTOR, s, RIG_SECTOR);
        }
    }
    return true;
}

static bool rig_put(void *ctx, const uint8_t *from, uint32_t at, uint32_t n)
{
    (void)ctx;
    if (!g_power || at >= g_size || n > g_size - at) {
        return false;
    }
    uint32_t take = n;
    if (g_cut == 0) {
        g_power = false;
        take = g_half ? n / 2u : 0u;
    }
    g_cut -= (g_cut > 0) ? 1 : 0;
    for (uint32_t i = 0u; i < take; ++i) {
        memcpy(rig_sector(at + i, true), from + i * RIG_SECTOR, RIG_SECTOR);
    }
    g_first_was_0 = (g_writes == 0u) ? (at == 0u && n == 1u) : g_first_was_0;
    g_last_at = at;
    g_writes += g_power ? 1u : 0u;
    g_bytes += (uint64_t)take * RIG_SECTOR;
    return g_power;
}

/* The disk a format is given. */
static storage_disk_t rig_disk(void)
{
    return (storage_disk_t){ .sectors = g_size, .read = rig_get,
                             .write = rig_put };
}

/* ------------------------------------------- what FatFs asks of a system */

PARTITION VolToPart[FF_VOLUMES] = { { 0, 0 }, { 1, 0 } };
void *ff_memalloc(UINT msize) { return malloc(msize); }
void ff_memfree(void *mblock) { free(mblock); }
DWORD get_fattime(void) { return ((DWORD)47u << 25) | (1u << 21) | (1u << 16); }
int ff_mutex_create(int vol) { (void)vol; return 1; }
void ff_mutex_delete(int vol) { (void)vol; }
int ff_mutex_take(int vol) { (void)vol; return 1; }
void ff_mutex_give(int vol) { (void)vol; }

void ff_diskio_register(BYTE pdrv, const ff_diskio_impl_t *impl)
{
    (void)pdrv;
    g_impl = impl;
}

DSTATUS disk_initialize(BYTE d)
{
    return (g_impl != NULL) ? g_impl->init(d) : g_power ? 0 : STA_NOINIT;
}

DSTATUS disk_status(BYTE d)
{
    return (g_impl != NULL) ? g_impl->status(d) : g_power ? 0 : STA_NOINIT;
}

DRESULT disk_read(BYTE d, BYTE *to, LBA_t at, UINT n)
{
    if (g_impl != NULL) {
        return g_impl->read(d, to, at, n);
    }
    return rig_get(NULL, to, at, (uint32_t)n) ? RES_OK : RES_ERROR;
}

DRESULT disk_write(BYTE d, const BYTE *from, LBA_t at, UINT n)
{
    if (g_impl != NULL) {
        return g_impl->write(d, from, at, n);
    }
    return rig_put(NULL, from, at, (uint32_t)n) ? RES_OK : RES_ERROR;
}

DRESULT disk_ioctl(BYTE d, BYTE cmd, void *out)
{
    if (g_impl != NULL) {
        return g_impl->ioctl(d, cmd, out);
    }
    if (cmd == GET_SECTOR_COUNT) {
        *(LBA_t *)out = g_size;
    } else if (cmd == GET_SECTOR_SIZE) {
        *(WORD *)out = RIG_SECTOR;
    } else if (cmd != CTRL_SYNC) {
        return RES_ERROR;
    }
    return g_power ? RES_OK : RES_ERROR;
}

/* ------------------------------------------------ what the card holds before */

typedef enum {
    OLD_FAT32 = 0,      /* a FAT32 volume with a file */
    OLD_EXFAT,          /* an exFAT volume with a file */
    OLD_GPT,            /* a GUID partition table, no volume FatFs reads */
    OLD_NTFS,           /* an NTFS boot sector in sector 0 */
    OLD_BLANK,          /* nothing */
    OLD_COUNT
} old_t;

#define OLD_FILE "0:/SERVO.CSV"
#define OLD_TEXT "deg;V;A\n"

static void old_card(old_t kind, uint32_t sectors)
{
    static BYTE work[16384];
    rig_new(sectors);
    if (kind == OLD_FAT32 || kind == OLD_EXFAT) {
        const MKFS_PARM o = { .fmt = (kind == OLD_EXFAT) ? FM_EXFAT : FM_FAT32,
                              .n_fat = 2 };
        FIL f;
        UINT n = 0u;
        CHECK_EQ(f_mkfs("0:", &o, work, sizeof(work)), FR_OK);
        CHECK_EQ(f_mount(&g_fs, "0:", 1), FR_OK);
        CHECK_EQ(f_open(&f, OLD_FILE, FA_WRITE | FA_CREATE_NEW), FR_OK);
        CHECK_EQ(f_write(&f, OLD_TEXT, sizeof(OLD_TEXT), &n), FR_OK);
        CHECK_EQ(f_close(&f), FR_OK);
        CHECK_EQ(f_mount(NULL, "0:", 0), FR_OK);
    } else if (kind == OLD_GPT || kind == OLD_NTFS) {
        uint8_t *s = rig_sector(0u, true);
        s[510] = 0x55u;
        s[511] = 0xAAu;
        if (kind == OLD_NTFS) {
            memcpy(s, "\xEB\x52\x90NTFS    ", 11u);
        } else {
            s[446 + 4] = 0xEEu;         /* the protective partition */
            s[446 + 8] = 1u;
            memcpy(rig_sector(1u, true), "EFI PART", 8u);
        }
    }
    rig_power();
}

/* The old card still holds its file whole. */
static bool old_whole(void)
{
    FIL f;
    UINT n = 0u;
    char text[sizeof(OLD_TEXT)] = { 0 };
    const bool ok = f_mount(&g_fs, "0:", 1) == FR_OK
                    && f_open(&f, OLD_FILE, FA_READ) == FR_OK
                    && f_read(&f, text, sizeof(text), &n) == FR_OK
                    && strcmp(text, OLD_TEXT) == 0;
    (void)f_mount(NULL, "0:", 0);
    return ok;
}
