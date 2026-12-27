/**
 * @file
 * @brief A card for plane_store.h's plane_io_t on FatFs itself, the source ESP-
 *         IDF builds the panel with, on a disk in memory: 1MiB, sectors and
 *         clusters of 512 bytes.
 *
 * A power loss is a number of sector writes after which none reaches the disk.
 * fat_check() reads the disk without FatFs: whether a folder has two names,
 * and whether a name leads to a cluster that is free or another file's.  The
 * functions are panel_plane.c's on FatFs's own calls.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdlib.h>
#include <string.h>

#include "ff.h"
#include "diskio.h"

#include "plane_store.h"

#define FAT_SECTORS 2048u
#define FAT_SECTOR  512u

static BYTE  g_disk[FAT_SECTORS * FAT_SECTOR];
static FATFS g_fs;
static int   g_cut;         /* sector writes until the cut; -1 for none */
static bool  g_power;       /* the card answers */

/* ------------------------------------------- what FatFs asks of a system */

PARTITION VolToPart[FF_VOLUMES] = { { 0, 0 }, { 1, 0 } };
void *ff_memalloc(UINT msize) { return malloc(msize); }
void ff_memfree(void *mblock) { free(mblock); }
DWORD get_fattime(void) { return ((DWORD)46u << 25) | (12u << 21) | (25u << 16); }
int ff_mutex_create(int vol) { (void)vol; return 1; }
void ff_mutex_delete(int vol) { (void)vol; }
int ff_mutex_take(int vol) { (void)vol; return 1; }
void ff_mutex_give(int vol) { (void)vol; }
DSTATUS disk_initialize(BYTE d) { (void)d; return 0; }
DSTATUS disk_status(BYTE d) { (void)d; return g_power ? 0 : STA_NOINIT; }

DRESULT disk_read(BYTE d, BYTE *to, LBA_t at, UINT n)
{
    (void)d;
    if (!g_power || at + n > FAT_SECTORS) {
        return RES_ERROR;
    }
    memcpy(to, &g_disk[at * FAT_SECTOR], n * FAT_SECTOR);
    return RES_OK;
}

DRESULT disk_write(BYTE d, const BYTE *from, LBA_t at, UINT n)
{
    (void)d;
    for (UINT i = 0u; i < n; ++i) {
        if (!g_power || at + i >= FAT_SECTORS) {
            return RES_ERROR;
        }
        if (g_cut == 0) {
            g_power = false;
            return RES_ERROR;
        }
        g_cut -= (g_cut > 0) ? 1 : 0;
        memcpy(&g_disk[(at + i) * FAT_SECTOR], from + i * FAT_SECTOR,
               FAT_SECTOR);
    }
    return RES_OK;
}

DRESULT disk_ioctl(BYTE d, BYTE cmd, void *out)
{
    (void)d;
    if (cmd == GET_SECTOR_COUNT) {
        *(LBA_t *)out = FAT_SECTORS;
    } else if (cmd == GET_SECTOR_SIZE) {
        *(WORD *)out = FAT_SECTOR;
    } else if (cmd == GET_BLOCK_SIZE) {
        *(DWORD *)out = 1u;
    }
    return g_power ? RES_OK : RES_ERROR;
}

/* ------------------------------------------------------- the card's calls */

static plane_io_res_t fat_res(FRESULT r)
{
    return (r == FR_OK)                          ? PLANE_IO_OK
           : (r == FR_NO_FILE || r == FR_NO_PATH) ? PLANE_IO_MISSING
           : (r == FR_DENIED)                    ? PLANE_IO_DENIED
                                                 : PLANE_IO_ERROR;
}

static bool fat_mounted(void *ctx) { (void)ctx; return g_power; }

static bool fat_walk(void *ctx, const char *dir, plane_visit_fn visit,
                     void *vctx)
{
    (void)ctx;
    FF_DIR d;
    FILINFO i;
    FRESULT r = f_opendir(&d, dir);
    if (r != FR_OK) {
        return r == FR_NO_PATH;
    }
    while ((r = f_readdir(&d, &i)) == FR_OK && i.fname[0] != '\0') {
        visit(vctx, i.fname, (i.fattrib & AM_DIR) != 0);
    }
    return r == FR_OK;
}

static int32_t fat_read(void *ctx, const char *path, char *buf, size_t cap)
{
    (void)ctx;
    static FIL f;
    UINT n = 0u;
    FRESULT r = f_open(&f, path, FA_READ);
    if (r != FR_OK) {
        return (r == FR_NO_FILE || r == FR_NO_PATH) ? -1 : -2;
    }
    r = f_read(&f, buf, (UINT)cap, &n);
    (void)f_close(&f);
    return (r == FR_OK) ? (int32_t)n : -2;
}

static plane_io_res_t fat_write(void *ctx, const char *path, const char *data,
                                size_t len)
{
    (void)ctx;
    static FIL f;
    UINT n = 0u;
    FRESULT r = f_open(&f, path, FA_WRITE | FA_CREATE_ALWAYS);
    if (r != FR_OK) {
        return fat_res(r);
    }
    r = (len > 0u) ? f_write(&f, data, (UINT)len, &n) : FR_OK;
    const FRESULT c = f_close(&f);
    if (r != FR_OK) {
        return fat_res(r);
    }
    return (n < len) ? PLANE_IO_FULL : fat_res(c);
}

static plane_io_res_t fat_rename(void *ctx, const char *from, const char *to)
{
    (void)ctx;
    return fat_res(f_rename(from, to));
}

static plane_io_res_t fat_remove(void *ctx, const char *path)
{
    (void)ctx;
    return fat_res(f_unlink(path));
}

static plane_io_res_t fat_remove_dir(void *ctx, const char *dir)
{
    (void)ctx;
    FILINFO i;
    const FRESULT r = f_stat(dir, &i);
    return (r != FR_OK)                     ? fat_res(r)
           : (i.fattrib & AM_DIR) == 0      ? PLANE_IO_ERROR
                                            : fat_res(f_unlink(dir));
}

static plane_io_res_t fat_make_dir(void *ctx, const char *dir)
{
    (void)ctx;
    const FRESULT r = f_mkdir(dir);
    return (r == FR_EXIST) ? PLANE_IO_OK : fat_res(r);
}

static const plane_io_t k_fat_io = {
    .ctx = NULL, .mounted = fat_mounted, .walk = fat_walk, .read = fat_read,
    .write = fat_write, .rename = fat_rename, .remove = fat_remove,
    .remove_dir = fat_remove_dir, .make_dir = fat_make_dir,
};

/* The card put in: what the disk holds, and no cut. */
static void fat_mount(void)
{
    g_power = true;
    g_cut = -1;
    CHECK_EQ(f_mount(&g_fs, "", 1), FR_OK);
}

static void fat_fresh(void)
{
    static BYTE work[4096];
    const MKFS_PARM o = { .fmt = FM_FAT | FM_SFD, .n_fat = 1,
                          .au_size = FAT_SECTOR };
    memset(g_disk, 0, sizeof(g_disk));
    g_power = true;
    g_cut = -1;
    CHECK_EQ(f_mkfs("", &o, work, sizeof(work)), FR_OK);
    fat_mount();
}

/* ------------------------------------------------- the disk without FatFs */

typedef struct {
    unsigned shared;        /* folders with two names                    */
    unsigned broken;        /* names of a free cluster, or of another
                               file's                                    */
    BYTE     used[FAT_SECTORS];
} fat_check_t;

static unsigned fat_u16(unsigned at)
{
    return g_disk[at] | ((unsigned)g_disk[at + 1u] << 8);
}

/* The next cluster in the 12 bit table at @p table. */
static unsigned fat_next(unsigned table, unsigned c)
{
    const unsigned two = fat_u16(table + c + c / 2u);
    return ((c & 1u) != 0u) ? two >> 4 : two & 0xFFFu;
}

/* What a computer's repair makes of the second of two names for one folder:
 * the entry with the short name @p name, 11 bytes, leads to no cluster.
 * false for a disk without it.  The card has to be put in anew. */
static bool fat_empty(const char *name)
{
    const unsigned data = (fat_u16(14u) + fat_u16(22u)) * FAT_SECTOR;
    for (unsigned e = data; e < sizeof(g_disk); e += 32u) {
        if (memcmp(&g_disk[e], name, 11u) == 0 && g_disk[e + 11u] == 0x10u) {
            g_disk[e + 26u] = g_disk[e + 27u] = 0u;
            return true;
        }
    }
    return false;
}

/* The entries in @p n sectors from byte @p at, and of a folder's chain. */
static void fat_entries(fat_check_t *k, unsigned at, unsigned n, unsigned c)
{
    const unsigned table = fat_u16(14u) * FAT_SECTOR;
    const unsigned root = table + fat_u16(22u) * FAT_SECTOR;
    const unsigned data = root + fat_u16(17u) * 32u;
    for (;;) {
        for (unsigned e = at; e < at + n * FAT_SECTOR; e += 32u) {
            const BYTE first = g_disk[e], kind = g_disk[e + 11u];
            const unsigned start = fat_u16(e + 26u);
            if (first == 0u) {
                return;
            }
            if (first == 0xE5u || first == '.' || (kind & 0x08u) != 0u
                || start == 0u) {
                continue;
            }
            const bool dir = (kind & 0x10u) != 0u;
            if (dir && k->used[start] == 2u) {
                ++k->shared;
                continue;
            }
            for (unsigned s = start; s < 0xFF8u; s = fat_next(table, s)) {
                if (s < 2u || s >= FAT_SECTORS || fat_next(table, s) == 0u
                    || k->used[s] != 0u) {
                    ++k->broken;
                    break;
                }
                k->used[s] = (dir && s == start) ? 2u : 1u;
            }
            if (dir && fat_next(table, start) != 0u) {
                fat_entries(k, data + (start - 2u) * FAT_SECTOR, 1u, start);
            }
        }
        if (c == 0u || (c = fat_next(table, c)) >= 0xFF8u || c < 2u) {
            return;
        }
        at = data + (c - 2u) * FAT_SECTOR;
    }
}

static fat_check_t fat_check(void)
{
    static fat_check_t k;
    memset(&k, 0, sizeof(k));
    fat_entries(&k, (fat_u16(14u) + fat_u16(22u)) * FAT_SECTOR,
                fat_u16(17u) * 32u / FAT_SECTOR, 0u);
    return k;
}
