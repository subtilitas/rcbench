/**
 * @file
 * @brief See storage_fake.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "storage_fake.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

log_line_t g_log[LOG_MAX];
unsigned   g_log_n;
esp_log_level_t g_mount_tag_level;
esp_log_level_t g_disk_tag_level;
esp_log_level_t g_cmd_tag_level;
esp_log_level_t g_default_level;
unsigned   g_pwr_news;
bool       g_pwr_on;
esp_err_t  g_pwr_fail;
int        g_mount_width;
int        g_mount_slot;
bool       g_card;
esp_err_t  g_card_start;
FRESULT    g_card_fs;
int        g_probe_fs;
bool       g_probe_card_gone;
esp_err_t  g_dev_fail;
unsigned   g_dev_fail_after;
bool       g_drives_full;
unsigned   g_dev_adds;
unsigned   g_dev_removes;
int        g_dev_live;
int        g_host_slots;
unsigned   g_host_stops;
int        g_drive_live;
int        g_fs_live;
bool       g_slot_in_probe;
static sdmmc_card_t g_sd;
uint64_t   g_total;
BYTE       g_fs_type;
FRESULT    g_getfree;
FRESULT    g_stat_fail;
bool       g_live;
FRESULT    g_read_fail;
const char *g_label;
unsigned   g_mounts;
unsigned   g_unmounts;
unsigned   g_status_asks;
bool       g_status_check;
unsigned   g_lock_misuse;
bool       g_lock_taken;
FRESULT    g_probe_answer;
int        g_pull_after;
sdmmc_cid_t g_cid;
int        g_sectors;
int        g_sector_size;
uint8_t    g_sector0[512];
unsigned   g_writes;
unsigned   g_written;
int        g_write_fail_at;
bool       g_write_pull;
bool       g_write_lost;
bool       g_write_torn;
bool       g_read_sector_fail;
FRESULT    g_mkfs;
unsigned   g_mkfs_n;
bool       g_mkfs_past_end;
MKFS_PARM  g_mkfs_opt;
FRESULT    g_fs_made;
bool       g_pull_at_mount;
FRESULT    g_setlabel;
FRESULT    g_setlabel_new;
static const ff_diskio_impl_t *g_impl;      /* the drive's functions */
static char g_label_made[34];

const vol_entry_t k_vol[4] = {
    { "EDGE1.CSV", 0xFFFFFFFFull,  false },  /* FAT32's largest file */
    { "EDGE2.CSV", 0x100000000ull, false },  /* exFAT only */
    { "HUGE.CSV",  0x200000000ull, false },
    { "SUB",       0u,             true  },
};

const vol_entry_t k_hid[3] = {
    { ".DS_Store", 6148u, false },
    { "KEEP.TXT",  10u,   false },
    { "LLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLL.TXT",
      1u, false },
};

const char *esp_err_to_name(esp_err_t err)
{
    switch (err) {
    case ESP_OK:                return "ESP_OK";
    case ESP_ERR_NO_MEM:        return "ESP_ERR_NO_MEM";
    case ESP_ERR_INVALID_STATE: return "ESP_ERR_INVALID_STATE";
    case ESP_ERR_TIMEOUT:       return "ESP_ERR_TIMEOUT";
    case ESP_ERR_NOT_FOUND:     return "ESP_ERR_NOT_FOUND";
    case ESP_ERR_INVALID_CRC:   return "ESP_ERR_INVALID_CRC";
    case ESP_ERR_LONG_NAME:
        return "ESP_ERR_A_NAME_FAR_LONGER_THAN_ANY_FIELD_IN_STORAGE_C_HOLDS";
    default:                    return "ESP_FAIL";
    }
}

static esp_log_level_t *level_of(const char *tag)
{
    if (strcmp(tag, "vfs_fat_sdmmc") == 0) {
        return &g_mount_tag_level;
    }
    if (strcmp(tag, "diskio_sdmmc") == 0) {
        return &g_disk_tag_level;
    }
    if (strcmp(tag, "sdmmc_cmd") == 0) {
        return &g_cmd_tag_level;
    }
    return &g_default_level;
}

void esp_log_level_set(const char *tag, esp_log_level_t level)
{
    *level_of(tag) = level;
}

esp_log_level_t esp_log_level_get(const char *tag)
{
    return *level_of(tag);
}

void fake_log(esp_log_level_t level, const char *tag, const char *text)
{
    if (level > *level_of(tag) || g_log_n >= LOG_MAX) {
        return;                         /* not printed */
    }
    log_line_t *l = &g_log[g_log_n++];
    l->level = level;
    snprintf(l->tag, sizeof(l->tag), "%s", tag);
    snprintf(l->text, sizeof(l->text), "%s", text);
}

static struct fake_pwr { int chan; } g_pwr;

esp_err_t sd_pwr_ctrl_new_on_chip_ldo(const sd_pwr_ctrl_ldo_config_t *cfg,
                                      sd_pwr_ctrl_handle_t *out)
{
    ++g_pwr_news;
    if (g_pwr_fail != ESP_OK) {
        const esp_err_t e = g_pwr_fail;
        g_pwr_fail = ESP_OK;
        return e;
    }
    if (g_pwr_on) {
        /* The channel is taken: ESP-IDF refuses a second owner. */
        return ESP_ERR_INVALID_STATE;
    }
    g_pwr.chan = cfg->ldo_chan_id;
    g_pwr_on = true;
    *out = &g_pwr;
    return ESP_OK;
}

esp_err_t sd_pwr_ctrl_del_on_chip_ldo(sd_pwr_ctrl_handle_t handle)
{
    (void)handle;
    g_pwr_on = false;
    return ESP_OK;
}

/* The card's start-up, as both the mount and the second look run it: no
 * answer without a card, and none from a card on a host that carries no
 * supply. */
static esp_err_t card_start(const sdmmc_host_t *host)
{
    if (!g_pwr_on || host->pwr_ctrl_handle != &g_pwr) {
        return ESP_ERR_TIMEOUT;
    }
    if (!g_card) {
        return ESP_ERR_TIMEOUT;
    }
    return g_card_start;
}

esp_err_t esp_vfs_fat_sdmmc_mount(const char *base, const sdmmc_host_t *host,
                                  const void *slot,
                                  const esp_vfs_fat_sdmmc_mount_config_t *cfg,
                                  sdmmc_card_t **out)
{
    (void)base;
    (void)cfg;
    const sdmmc_slot_config_t *sc = (const sdmmc_slot_config_t *)slot;
    g_mount_width = sc->width;
    g_mount_slot = host->slot;
    /* ESP-IDF v6.1's order (vfs_fat_sdmmc.c): the host, the slot, the card,
     * FatFs; every failure after the host's init stops the slot through
     * deinit_p, the one of a slot that did not start too. */
    esp_err_t err = (*host->init)();
    if (err != ESP_OK) {
        return err;
    }
    err = sdmmc_host_init_slot(host->slot, sc);
    if (err != ESP_OK) {
        ESP_LOGE("vfs_fat_sdmmc", "slot init failed (0x%x).", err);
        (void)(*host->deinit_p)(host->slot);
        return err;
    }
    if (g_pull_at_mount && g_writes > 0u) {
        g_card = false;
    }
    const esp_err_t start = card_start(host);
    if (start != ESP_OK) {
        ESP_LOGE("vfs_fat_sdmmc", "sdmmc_card_init failed (0x%x).", start);
        (void)(*host->deinit_p)(host->slot);
        return start;
    }
    if (g_card_fs != FR_OK) {
        ESP_LOGW("vfs_fat_sdmmc", "failed to mount card (%d)", (int)g_card_fs);
        ESP_LOGE("vfs_fat_sdmmc", "mount_to_vfs failed (0x%x).", ESP_FAIL);
        (void)(*host->deinit_p)(host->slot);
        return ESP_FAIL;
    }
    g_sd.cid = g_cid;
    g_sd.csd.capacity = g_sectors;
    g_sd.csd.sector_size = g_sector_size;
    *out = &g_sd;
    g_live = true;
    ++g_mounts;
    return ESP_OK;
}

esp_err_t sdmmc_host_init(void)
{
    return ESP_OK;
}

/**
 * @brief Start a slot, registered as ESP-IDF v6.1 registers it.
 *
 * sdmmc_host.c (esp_driver_sdmmc/legacy/src) hands the start to
 * sd_host_sdmmc_controller_add_slot(): a slot that is not registered gets
 * registered, a slot that is registered already answers
 * ESP_ERR_INVALID_STATE and nothing changes, a slot that fails to start is
 * not registered.
 *
 * @param slot The slot.
 * @param cfg  Unused.
 * @return g_dev_fail once g_dev_fail_after starts have worked, else
 *         ESP_ERR_INVALID_STATE for slot 0 registered, else ESP_OK.
 */
esp_err_t sdmmc_host_init_slot(int slot, const sdmmc_slot_config_t *cfg)
{
    (void)cfg;
    ++g_dev_adds;
    if (g_dev_fail != ESP_OK && g_dev_fail_after > 0u) {
        --g_dev_fail_after;
    } else if (g_dev_fail != ESP_OK) {
        const esp_err_t e = g_dev_fail;
        g_dev_fail = ESP_OK;
        return e;
    }
    if (slot == 0 && g_dev_live > 0) {
        return ESP_ERR_INVALID_STATE;
    }
    ++g_host_slots;
    if (slot == 0) {
        g_dev_live = 1;
    }
    return ESP_OK;
}

/**
 * @brief Stop a slot, as ESP-IDF v6.1 does.
 *
 * sdmmc_host_deinit_slot() removes the slot's handle; a slot that never
 * started has none, and the call answers ESP_ERR_INVALID_ARG with nothing
 * changed.  A removed slot counts the registrations down, and the
 * controller goes (g_host_stops) when none is left, the C6's slot 1 with it.
 *
 * @param slot The slot.
 * @return ESP_OK, or ESP_ERR_INVALID_ARG for slot 0 that is not registered.
 */
esp_err_t sdmmc_host_deinit_slot(int slot)
{
    ++g_dev_removes;
    if (slot == 0 && g_dev_live == 0) {
        return ESP_ERR_INVALID_ARG;
    }
    if (slot == 0) {
        g_dev_live = 0;
    }
    if (g_host_slots > 0) {
        --g_host_slots;
        if (g_host_slots == 0) {
            ++g_host_stops;
        }
    }
    return ESP_OK;
}

esp_err_t sdmmc_card_init(const sdmmc_host_t *host, sdmmc_card_t *card)
{
    card->cid = g_cid;
    card->csd.capacity = g_sectors;
    card->csd.sector_size = g_sector_size;
    g_slot_in_probe = g_dev_live > 0;
    if (g_probe_card_gone) {
        g_card = false;
    }
    return card_start(host);
}

esp_err_t ff_diskio_get_drive(BYTE *out_pdrv)
{
    if (g_drives_full) {
        return ESP_ERR_NOT_FOUND;
    }
    *out_pdrv = 0u;
    return ESP_OK;
}

void ff_diskio_register_sdmmc(unsigned char pdrv, sdmmc_card_t *card)
{
    (void)pdrv;
    (void)card;
    ++g_drive_live;
}

void ff_diskio_register(BYTE pdrv, const ff_diskio_impl_t *impl)
{
    (void)pdrv;
    g_impl = impl;
    ++g_drive_live;
}

void fake_diskio_unregister(BYTE pdrv)
{
    (void)pdrv;
    g_impl = NULL;
    --g_drive_live;
}

FRESULT f_mount(FATFS *fs, const char *path, BYTE opt)
{
    (void)opt;
    if (path == NULL || strcmp(path, "0:") != 0) {
        return FR_INT_ERR;
    }
    if (fs == NULL) {
        g_fs_live = 0;
        return FR_OK;
    }
    if (g_drive_live <= 0) {
        return FR_NOT_READY;            /* no drive behind "0:" */
    }
    fs->win[0] = 0u;                    /* the work area takes a sector */
    g_fs_live = 1;
    return (g_probe_fs >= 0) ? (FRESULT)g_probe_fs : g_card_fs;
}

esp_err_t esp_vfs_fat_sdcard_unmount(const char *base, sdmmc_card_t *card)
{
    (void)base;
    (void)card;
    ++g_unmounts;
    g_live = false;
    (void)sdmmc_host_deinit_slot(0);    /* as ESP-IDF's unmount does */
    return ESP_OK;
}

void ff_sdmmc_set_disk_status_check(BYTE pdrv, bool enable)
{
    (void)pdrv;
    g_status_check = enable;
}

/* A read of the mounted card: FR_DISK_ERR and ESP-IDF's E line when the
 * card it was mounted from is gone, the injected failure otherwise. */
static FRESULT card_read(void)
{
    if (!g_live) {
        ESP_LOGE("sdmmc_cmd", "sdmmc_read_sectors_dma: sdmmc_send_cmd "
                              "returned 0x107");
        ESP_LOGE("diskio_sdmmc", "sdmmc_read_blocks failed (0x107)");
        return FR_DISK_ERR;
    }
    return g_read_fail;
}

esp_err_t sdmmc_read_sectors(sdmmc_card_t *card, void *dst, size_t at,
                             size_t n)
{
    (void)card;
    if (!g_card || g_read_sector_fail) {
        return ESP_ERR_TIMEOUT;
    }
    memset(dst, 0, n * 512u);
    if (at == 0u) {
        memcpy(dst, g_sector0, sizeof(g_sector0));
    }
    return ESP_OK;
}

esp_err_t sdmmc_write_sectors(sdmmc_card_t *card, const void *src, size_t at,
                              size_t n)
{
    (void)card;
    const bool fails = g_write_fail_at >= 0
                       && g_writes == (unsigned)g_write_fail_at;
    ++g_writes;
    if (fails && g_write_pull) {
        g_card = false;
    }
    if (fails && g_write_torn) {
        g_sector0[0] ^= 0xFFu;
        g_card_fs = FR_NO_FILESYSTEM;
    }
    if (!g_card || fails) {
        return ESP_ERR_TIMEOUT;
    }
    g_written += (unsigned)n;
    if (at == 0u && !g_write_lost) {
        memcpy(g_sector0, src, sizeof(g_sector0));
        g_card_fs = (g_sector0[510] == 0x55u) ? g_fs_made : FR_NO_FILESYSTEM;
        g_label = (g_card_fs == FR_OK) ? "" : g_label;
    }
    return ESP_OK;
}

/* f_mkfs() as ff.c writes: the volume's own sectors first, one of them with
 * its answer passed over, as ff.c passes over a backup sector's, and the
 * partition table in sector 0 last. */
FRESULT f_mkfs(const char *path, const MKFS_PARM *opt, void *work, UINT len)
{
    ++g_mkfs_n;
    g_mkfs_opt = *opt;
    BYTE *buf = work;
    LBA_t sectors = 0u;
    WORD size = 0u;
    DWORD block = 0u;
    if (strcmp(path, "0:") != 0 || g_impl == NULL || len < 4096u
        || g_impl->init(0u) != 0u || g_impl->status(0u) != 0u) {
        return FR_NOT_READY;
    }
    if (g_impl->ioctl(0u, GET_SECTOR_COUNT, &sectors) != RES_OK
        || g_impl->ioctl(0u, GET_SECTOR_SIZE, &size) != RES_OK || size != 512u
        || g_impl->ioctl(0u, GET_BLOCK_SIZE, &block) == RES_OK
        || g_impl->ioctl(0u, CTRL_TRIM, &block) == RES_OK
        || g_impl->read(0u, buf, 0u, 1u) == RES_OK) {
        return FR_DISK_ERR;
    }
    if (g_mkfs != FR_OK) {
        return g_mkfs;
    }
    memset(buf, 0, 4096u);
    (void)g_impl->write(0u, buf, 69u, 1u);
    if (g_impl->write(0u, buf, g_mkfs_past_end ? sectors - 1u : 8192u, 8u)
        != RES_OK) {
        return FR_DISK_ERR;
    }
    buf[510] = 0x55u;
    buf[511] = 0xAAu;
    return (g_impl->write(0u, buf, 0u, 1u) == RES_OK) ? FR_OK : FR_DISK_ERR;
}

FRESULT f_setlabel(const char *label)
{
    const FRESULT fr = (strcmp(label, "0:RCBENCH") == 0) ? g_setlabel_new
                                                         : g_setlabel;
    if (fr == FR_OK) {
        snprintf(g_label_made, sizeof(g_label_made), "%s", label + 2);
        g_label = g_label_made;
    }
    return fr;
}

SemaphoreHandle_t xSemaphoreCreateMutex(void)
{
    static StaticSemaphore_t sem;
    sem.taken = 0;
    return &sem;
}

BaseType_t xSemaphoreTake(SemaphoreHandle_t sem, TickType_t wait)
{
    (void)wait;
    if (sem->taken != 0) {
        ++g_lock_misuse;            /* a deadlock on the panel */
    }
    sem->taken = 1;
    g_lock_taken = true;
    return pdTRUE;
}

BaseType_t xSemaphoreGive(SemaphoreHandle_t sem)
{
    if (sem->taken == 0) {
        ++g_lock_misuse;
    }
    sem->taken = 0;
    g_lock_taken = false;
    return pdTRUE;
}

esp_err_t esp_vfs_fat_info(const char *base, uint64_t *total, uint64_t *free)
{
    (void)base;
    *total = g_total;
    *free  = *total / 2u;
    return ESP_OK;
}

BYTE ff_diskio_get_pdrv_card(const sdmmc_card_t *card)
{
    (void)card;
    return 0u;
}

FRESULT f_getlabel(const char *path, char *label, uint32_t *vsn)
{
    (void)path;
    (void)vsn;
    snprintf(label, 34, "%s", (g_label != NULL) ? g_label : "UNITEST");
    return FR_OK;
}

FRESULT f_getfree(const char *path, DWORD *nclst, FATFS **fatfs)
{
    static FATFS fs;
    (void)path;
    *nclst = 0u;
    fs.fs_type = g_fs_type;
    fs.csize = 64u;
    *fatfs = &fs;
    if (g_status_check) {
        ++g_status_asks;
        if (!g_live) {
            /* FatFs asks again at the volume's start-up, and both fail. */
            ESP_LOGE("diskio_sdmmc", "Check status failed (0x107)");
            ESP_LOGE("diskio_sdmmc", "Check status failed (0x107)");
            return FR_NOT_READY;
        }
        if (g_probe_answer != FR_OK) {
            return g_probe_answer;
        }
    }
    return g_getfree;
}

FRESULT f_opendir(FF_DIR *dp, const char *path)
{
    dp->pos = 0;
    dp->folder = (strcmp(path, HID_DIR) == 0) ? 1 : 0;
    const FRESULT fr = card_read();
    if (fr != FR_OK) {
        return fr;
    }
    return (strcmp(path, VOL_DIR) == 0 || strcmp(path, HID_DIR) == 0)
               ? FR_OK
               : FR_NO_PATH;
}

static void vol_fill(FILINFO *fno, const vol_entry_t *e)
{
    memset(fno, 0, sizeof(*fno));
    snprintf(fno->fname, sizeof(fno->fname), "%s", e->name);
    fno->fattrib = e->dir ? AM_DIR : 0u;
    fno->fsize = e->dir ? 0u : e->size;
    fno->fdate = VOL_FDATE;
    fno->ftime = VOL_FTIME;
}

FRESULT f_readdir(FF_DIR *dp, FILINFO *fno)
{
    if (g_pull_after >= 0 && dp->pos >= g_pull_after) {
        g_live = false;                 /* gone part way through */
        g_pull_after = -1;
    }
    const FRESULT fr = card_read();
    if (fr != FR_OK) {
        return fr;
    }
    const vol_entry_t *list = (dp->folder == 1) ? k_hid : k_vol;
    const size_t n = (dp->folder == 1) ? HID_N : VOL_N;
    if ((size_t)dp->pos >= n) {
        fno->fname[0] = '\0';
        return FR_OK;
    }
    vol_fill(fno, &list[dp->pos++]);
    return FR_OK;
}

FRESULT f_closedir(FF_DIR *dp)
{
    (void)dp;
    return FR_OK;
}

FRESULT f_stat(const char *path, FILINFO *fno)
{
    const FRESULT fr = card_read();
    if (fr != FR_OK) {
        return fr;
    }
    if (strcmp(path, VOL_DIR) == 0) {
        static const vol_entry_t dir = { "BIG", 0u, true };
        vol_fill(fno, &dir);
        return FR_OK;
    }
    const size_t n = strlen(VOL_DIR);
    if (strncmp(path, VOL_DIR "/", n + 1u) != 0) {
        return FR_NO_PATH;
    }
    for (size_t i = 0u; i < VOL_N; ++i) {
        if (strcmp(path + n + 1u, k_vol[i].name) == 0) {
            if (g_stat_fail != FR_OK) {
                return g_stat_fail;
            }
            vol_fill(fno, &k_vol[i]);
            return FR_OK;
        }
    }
    return FR_NO_FILE;
}


void slot_empty(void)
{
    storage_deinit();
    memset(g_log, 0, sizeof(g_log));
    g_log_n = 0u;
    g_mount_tag_level = ESP_LOG_INFO;
    g_disk_tag_level  = ESP_LOG_INFO;
    g_cmd_tag_level   = ESP_LOG_INFO;
    g_default_level   = ESP_LOG_INFO;
    g_pwr_news   = 0u;
    g_pwr_on     = false;
    g_pwr_fail   = ESP_OK;
    g_mount_width = -1;
    g_mount_slot  = -1;
    g_card       = false;
    g_card_start = ESP_OK;
    g_card_fs    = FR_OK;
    g_probe_fs   = -1;
    g_probe_card_gone = false;
    g_dev_fail   = ESP_OK;
    g_dev_fail_after = 0u;
    g_drives_full = false;
    g_dev_adds   = 0u;
    g_dev_removes = 0u;
    g_dev_live   = 0;
    g_host_slots = 1;                   /* the C6's slot 1, from start-up */
    g_host_stops = 0u;
    g_drive_live = 0;
    g_fs_live    = 0;
    g_slot_in_probe = false;
    g_total      = 16ull * 1024u * 1024u * 1024u;
    g_fs_type    = FS_FAT32;
    g_getfree    = FR_OK;
    g_stat_fail  = FR_OK;
    g_live       = false;
    g_read_fail  = FR_OK;
    g_label      = "UNITEST";
    g_mounts     = 0u;
    g_unmounts   = 0u;
    g_status_asks = 0u;
    g_status_check = false;
    g_lock_misuse = 0u;
    g_probe_answer = FR_OK;
    g_pull_after = -1;
    g_cid = (sdmmc_cid_t){ .mfg_id = 3, .oem_id = 0x5344, .name = "SC16G",
                           .revision = 128, .serial = 4711, .date = 0x18A };
    g_sectors = 31116288;                   /* a 16GB card */
    g_sector_size = 512;
    memset(g_sector0, 0xA5, sizeof(g_sector0));
    g_writes = 0u;
    g_written = 0u;
    g_write_fail_at = -1;
    g_write_pull = false;
    g_write_lost = false;
    g_write_torn = false;
    g_read_sector_fail = false;
    g_mkfs = FR_OK;
    g_mkfs_n = 0u;
    g_mkfs_past_end = false;
    g_fs_made = FR_OK;
    g_pull_at_mount = false;
    g_setlabel = FR_OK;
    g_setlabel_new = FR_OK;
}

/* The second look let go of all it took, and the host still counts the
 * C6's slot 1. */
bool probe_left_nothing(void)
{
    return g_dev_live == 0 && g_drive_live == 0 && g_fs_live == 0
           && g_host_slots == 1 && g_host_stops == 0u;
}

void card_in(BYTE fs_type, uint64_t total)
{
    slot_empty();
    g_card = true;
    g_fs_type = fs_type;
    g_total = total;
    if (storage_init() != ESP_OK) {
        fprintf(stderr, "card_in: the card did not mount\n");
        abort();
    }
}

/* The last line logged, or an empty one with none. */
const log_line_t *last_line(void)
{
    static const log_line_t none;
    return (g_log_n > 0u) ? &g_log[g_log_n - 1u] : &none;
}

/* What mktime() makes of VOL_FDATE and VOL_FTIME, in the same zone. */
int64_t vol_mtime(void)
{
    struct tm tm = {
        .tm_year = 2024 - 1900, .tm_mon = 5 - 1, .tm_mday = 17,
        .tm_hour = 12, .tm_min = 34, .tm_sec = 56, .tm_isdst = -1,
    };
    return (int64_t)mktime(&tm);
}

void see(const storage_entry_t *e, void *ctx)
{
    seen_t *v = ctx;
    if (v->n < sizeof(v->got) / sizeof(v->got[0])) {
        v->got[v->n++] = *e;
    }
}

unsigned lines_at(esp_log_level_t level)
{
    unsigned n = 0u;
    for (unsigned i = 0u; i < g_log_n; ++i) {
        n += (g_log[i].level == level) ? 1u : 0u;
    }
    return n;
}

const char *name_now(void)
{
    static char name[STORAGE_NAME_MAX];
    memset(name, 'x', sizeof(name));        /* every byte written over */
    storage_card_name(name, sizeof(name));
    return name;
}
