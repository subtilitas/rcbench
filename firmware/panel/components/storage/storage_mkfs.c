/**
 * @file
 * @brief See storage_mkfs.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "storage_mkfs.h"

#include <string.h>

/* ff.h first: diskio_impl.h uses its types without including it. */
#include "ff.h"
#include "diskio_impl.h"

/** @brief Bytes of a sector. */
#define SECTOR 512u
/** @brief Sectors up to which the data area starts on 64KiB, the boundary
 *         the SD Association names for cards of 2GiB and less. */
#define SMALL_SECTORS 4194304u
/** @brief The data area's boundary on such a card, sectors: 64KiB. */
#define ALIGN_SMALL 128u
/** @brief The data area's boundary on a larger card, sectors: 4MiB. */
#define ALIGN_LARGE 8192u

/** @brief The disk f_mkfs() writes to and how far it is. */
typedef struct {
    const storage_disk_t *disk;  /**< the disk                            */
    bool     dry;                /**< count only                          */
    bool     failed;             /**< a write failed: no further one      */
    uint32_t done;               /**< sectors written or counted          */
    uint32_t total;              /**< sectors the format writes           */
    /** @brief The caller's progress. */
    void   (*progress)(uint32_t done, uint32_t total, void *ctx);
    void    *ctx;                /**< its context                         */
} mkfs_run_t;

/** @brief The format under way: one runs at a time, under
 *         storage_format_begin(). */
static mkfs_run_t m;

/** @brief ff_diskio_impl_t init and status: the disk is ready.
 *  @param pdrv unused @return 0 */
static DSTATUS mk_status(unsigned char pdrv)
{
    (void)pdrv;
    return 0;
}

/**
 * @brief ff_diskio_impl_t read: f_mkfs() of a whole disk reads nothing, and
 *        gets nothing.
 * @param pdrv   unused
 * @param buff   unused
 * @param sector unused
 * @param count  unused
 * @return RES_ERROR
 */
static DRESULT mk_read(unsigned char pdrv, unsigned char *buff,
                       uint32_t sector, UINT count)
{
    (void)pdrv;
    (void)buff;
    (void)sector;
    (void)count;
    return RES_ERROR;
}

/**
 * @brief ff_diskio_impl_t write: counted, or written and counted.
 * @param pdrv   unused
 * @param buff   what is written, whole sectors
 * @param sector the first sector
 * @param count  how many
 * @return RES_OK, or RES_ERROR from the first failed write on
 */
static DRESULT mk_write(unsigned char pdrv, const unsigned char *buff,
                        uint32_t sector, UINT count)
{
    (void)pdrv;
    if (m.failed || sector >= m.disk->sectors
        || count > m.disk->sectors - sector
        || (!m.dry && !m.disk->write(m.disk->ctx, buff, sector, (uint32_t)count))) {
        m.failed = true;
        return RES_ERROR;
    }
    m.done += (uint32_t)count;
    if (!m.dry) {
        m.progress(m.done, m.total, m.ctx);
    }
    return RES_OK;
}

/**
 * @brief ff_diskio_impl_t ioctl: the disk's size.  CTRL_TRIM is refused:
 *        an erase of a whole card is one command that can take minutes, and
 *        the radio's link shares the SDMMC controller.
 * @param pdrv unused
 * @param cmd  the question
 * @param buff takes the answer
 * @return RES_OK, or RES_ERROR for a question without an answer
 */
static DRESULT mk_ioctl(unsigned char pdrv, unsigned char cmd, void *buff)
{
    (void)pdrv;
    switch (cmd) {
    case CTRL_SYNC:
        return RES_OK;
    case GET_SECTOR_COUNT:
        *(LBA_t *)buff = m.disk->sectors;
        return RES_OK;
    case GET_SECTOR_SIZE:
        *(WORD *)buff = SECTOR;
        return RES_OK;
    default:
        return RES_ERROR;
    }
}

/** @brief The disk as FatFs calls it. */
static const ff_diskio_impl_t k_impl = {
    .init = mk_status, .status = mk_status, .read = mk_read,
    .write = mk_write, .ioctl = mk_ioctl,
};

/**
 * @brief f_mkfs() over m: one partition, two FATs, FatFs's choice of format
 *        and cluster size, the data area on ALIGN_SMALL or ALIGN_LARGE.
 * @param pdrv a free FatFs drive
 * @param work the buffer
 * @param size its bytes
 * @return true when f_mkfs() ended well and no write failed
 */
static bool make(uint8_t pdrv, uint8_t *work, size_t size)
{
    const bool large = m.disk->sectors > SMALL_SECTORS;
    const MKFS_PARM how = {
        .fmt = large ? (FM_FAT32 | FM_EXFAT) : FM_ANY, .n_fat = 2,
        .align = large ? ALIGN_LARGE : ALIGN_SMALL,
    };
    const char drive[3] = { (char)('0' + pdrv), ':', '\0' };
    ff_diskio_register(pdrv, &k_impl);
    const FRESULT fr = f_mkfs(drive, &how, work, (UINT)size);
    ff_diskio_unregister(pdrv);
    return fr == FR_OK && !m.failed;
}

bool storage_mkfs_count(uint8_t pdrv, const storage_disk_t *disk,
                        uint8_t *work, size_t size, uint32_t *total)
{
    memset(&m, 0, sizeof(m));
    m.disk = disk;
    m.dry = true;
    const bool ok = make(pdrv, work, size);
    *total = STORAGE_MKFS_CLEARED + m.done;
    return ok;
}

card_fmt_code_t storage_mkfs_clear(const storage_disk_t *disk, uint8_t *work)
{
    uint8_t *was = work;
    uint8_t *now = work + SECTOR;
    /* A sector that does not read can still be written. */
    const bool known = disk->read(disk->ctx, was, 0u, 1u);
    memset(now, 0, SECTOR);
    const bool wrote = disk->write(disk->ctx, now, 0u, 1u);
    const bool back = disk->read(disk->ctx, now, 0u, 1u);
    bool clear = back;
    bool held = known && back;
    for (size_t i = 0u; i < SECTOR; ++i) {
        clear = clear && now[i] == 0u;
        held = held && now[i] == was[i];
    }
    if (!wrote || !clear) {
        return held ? CARD_FMT_PROTECTED : CARD_FMT_WRITE;
    }
    return disk->write(disk->ctx, now, 1u, 1u) ? CARD_FMT_OK
                                               : CARD_FMT_WRITE;
}

card_fmt_code_t storage_mkfs_run(uint8_t pdrv, const storage_disk_t *disk,
                               uint8_t *work, size_t size, uint32_t total,
                               void (*progress)(uint32_t done, uint32_t total,
                                                void *ctx),
                               void *ctx)
{
    memset(&m, 0, sizeof(m));
    m.disk = disk;
    m.done = STORAGE_MKFS_CLEARED;
    m.total = total;
    m.progress = progress;
    m.ctx = ctx;
    return make(pdrv, work, size) ? CARD_FMT_OK : CARD_FMT_WRITE;
}
