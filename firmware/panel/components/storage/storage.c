/**
 * @file
 * @brief The SD card on SDMMC slot 0: mount, unmount, holds, and the look
 *        at a card that does not mount.
 *
 * The SDMMC host is shared with the ESP32-C6's SDIO link on slot 1
 * (c6_link.c).  ESP-IDF v6.1's SDMMC driver takes the controller's mutex
 * for each command and sets the clock of the command's slot inside it
 * (sd_trans_sdmmc.c, sd_host_slot_sdmmc_do_transaction()); starting a slot
 * only registers it.  Whether a mount here costs a C6 transfer time, or
 * esp_hosted's start of slot 1 costs a card transfer time, is not measured.
 * test_storage holds the slot registrations against
 * test/host/storage_stub/storage_fake.c, which registers slots as ESP-IDF
 * v6.1 does; the controller's mutex and clock are not modelled there.
 *
 * SPDX-License-Identifier: MIT
 */

#include "storage.h"
#include "storage_format.h"
#include "storage_priv.h"

#include <errno.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "board_pins.h"
/* ff.h first: diskio_sdmmc.h uses its BYTE without including it. */
#include "ff.h"
#include "diskio_impl.h"
#include "diskio_sdmmc.h"
#include "driver/sdmmc_host.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_vfs_fat.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "log_open.h"
#include "sd_pwr_ctrl_by_on_chip_ldo.h"
#include "sdmmc_cmd.h"

static const char *TAG = "storage";  /**< ESP-IDF log tag. */
/**
 * @brief The tag of ESP-IDF's FAT-on-SD mount (components/fatfs/vfs/
 *        vfs_fat_sdmmc.c).
 */
#define STORAGE_IDF_MOUNT_TAG "vfs_fat_sdmmc"
/**
 * @brief The tags of ESP-IDF's FAT-on-SD disk I/O (components/fatfs/diskio/
 *        diskio_sdmmc.c) and SD commands (components/sdmmc/sdmmc_cmd.c): a
 *        card looked at and found gone logs at E level under both.
 */
#define STORAGE_IDF_DISKIO_TAG "diskio_sdmmc"
/** @brief The tag of ESP-IDF's SD command layer. */
#define STORAGE_IDF_CMD_TAG    "sdmmc_cmd"

/**
 * @brief Who touches the card, and when it may be unmounted.
 *
 * Three tasks reach the card: app_main, which renders (LOGS, the servo
 * programmer's record, the start-up), the runlog task (every write) and
 * the Wi-Fi access's HTTP server (downloads).  Each of them may mount or
 * unmount it; s.lock makes those one at a time and keeps them apart from
 * storage_hold().
 *
 * A volume is unmounted only while nothing holds it.  A hold is taken for
 * every open file and folder and around every path call (mkdir, stat,
 * unlink, rename, a walk): an unmount frees the FatFs work area and the
 * VFS (virtual file system) slot under a call in flight, and a file left
 * open across a remount keeps a descriptor number the next volume hands
 * out again.  A card found gone while held is marked lost: no new hold is
 * given, its holders' calls fail, and the last release unmounts it.
 *
 * mounted and lost are s.lock's; usable and state are read without it,
 * so that the control task and every frame can ask without waiting.
 */
static struct {
    sdmmc_card_t *card;  /**< The SD card; NULL when none is mounted. */
    sd_pwr_ctrl_handle_t pwr;   /**< the card's supply, on-chip LDO channel
                                     4: made once, kept until
                                     storage_deinit() */
    bool mounted;  /**< Whether a volume is mounted; under s.lock. */
    /** @brief Found gone while held: unmounted at the last release. */
    bool lost;
    /** @brief Holds taken by storage_hold() and not yet released; changed
     *         under s.lock, read by storage_held() without it. */
    atomic_uint holds;
    SemaphoreHandle_t lock;  /**< Guards the volume's state. */
    atomic_bool usable;                 /**< mounted && !lost */
    atomic_int state_now;               /**< card_state_t while not usable */
    atomic_uint mounts;                 /**< mounts that worked */
    /**
     * @brief The volume label, or the CID's product name without one: 11 FAT
     *        label characters take up to 33 bytes in UTF-8.
     */
    char name[40];
    /** @brief The FatFs drive of the mounted card, "0:", for f_readdir(). */
    char drive[8];
    /** @brief The volume label as the mount read it, without the product
     *         name in its place; "" for none. */
    char label[STORAGE_LABEL_SIZE];
    /** @brief A format has the card (storage_format_begin()): no hold, no
     *         look and no mount until storage_format_end(); under s.lock. */
    bool formatting;
    /** @brief The card as its last start found it: storage_card_key(). */
    atomic_uint key;
    atomic_uint sectors;                /**< its 512 byte sectors */
    atomic_uint fs_type;                /**< the mounted volume's FS_* */
    char status[48];  /**< The text storage_status() returns. */
} s;  /**< The volume's state. */

/**
 * @brief The lock, made at the first storage_init() or storage_check(): the
 *        splash's, on app_main, before any task that reaches the card exists.
 * @return true when the lock exists; false when there is no memory for it
 */
static bool lock_ready(void)
{
    if (s.lock == NULL) {
        s.lock = xSemaphoreCreateMutex();
    }
    return s.lock != NULL;
}

/** @brief Take s.lock. */
static void lock(void)
{
    (void)xSemaphoreTake(s.lock, portMAX_DELAY);
}

/** @brief Give s.lock back. */
static void unlock(void)
{
    (void)xSemaphoreGive(s.lock);
}

/**
 * @brief Store the card's state for the readers without the lock.
 * @param state the card's state, returned by storage_card_state() while no
 *        volume is mounted
 */
static void set_state(card_state_t state)
{
    atomic_store(&s.state_now, (int)state);
}

/**
 * @brief What the readers without the lock see: usable last, after the name.
 */
static void publish(void)
{
    atomic_store(&s.usable, s.mounted && !s.lost);
}

/**
 * @brief The name's writes and copies, a few bytes each: the render loop
 *        copies it every frame while another task's mount can write it.
 */
static portMUX_TYPE s_name_mux = portMUX_INITIALIZER_UNLOCKED;

/**
 * @brief Set the volume's name under s_name_mux.
 * @param name the name; cut at the room of s.name
 */
static void name_set(const char *name)
{
    taskENTER_CRITICAL(&s_name_mux);
    snprintf(s.name, sizeof(s.name), "%s", name);
    taskEXIT_CRITICAL(&s_name_mux);
}

/**
 * @brief Keep which card the slot started and its size, for
 *        storage_card_key() and storage_card_sectors().
 * @param card the started card; NULL for none
 */
static void note_card(const sdmmc_card_t *card)
{
    atomic_store(&s.sectors,
                 (card != NULL) ? (unsigned)card->csd.capacity : 0u);
    atomic_store(&s.key, (card != NULL) ? storage_key_of(card) : 0u);
}

/**
 * @brief The card's name: its volume label, e.g. "UNITEST", or the product
 *        name in its CID (card identification register), e.g. "SC16G", when
 *        the volume has no label or it does not read.
 *
 * Read once per mount, here, and kept: f_getlabel() reads the root
 * directory from its first sector until it meets the label's entry.  A
 * formatter writes that entry first, so a labelled card costs one 512-byte
 * sector read; a card without a label is read to the directory's end, 16
 * entries per sector, about 125 sectors for 999 runs and their reports.
 */
static void read_name(void)
{
    name_set(s.card->cid.name);
    s.label[0] = '\0';
    if (s.drive[0] == '\0') {
        return;
    }
    const FRESULT fr = f_getlabel(s.drive, s.label, NULL);
    if (fr != FR_OK) {
        s.label[0] = '\0';
        ESP_LOGW(TAG, "volume label did not read: %d", (int)fr);
        return;
    }
    s.label[sizeof(s.label) - 1u] = '\0';
    if (s.label[0] != '\0') {
        name_set(s.label);
    }
}

/**
 * @brief The mounted volume's format, kept for storage_fs_type() and named for
 *        the mount's log line: FAT12, FAT16, FAT32 or exFAT.  After the mount's fat_usage(), whose f_getfree()
 *        counts a FAT32 volume's free clusters once per mount when the volume
 *        does not say; this call then reads the count FatFs keeps.
 * @return the format's name, or "format unread" when FatFs gives no volume or
 *         an unknown type
 */
static const char *volume_format(void)
{
    DWORD free_clusters = 0u;
    FATFS *fs = NULL;
    atomic_store(&s.fs_type, 0u);
    if (s.drive[0] == '\0'
        || f_getfree(s.drive, &free_clusters, &fs) != FR_OK || fs == NULL) {
        return "format unread";
    }
    atomic_store(&s.fs_type, fs->fs_type);
    switch (fs->fs_type) {
    case FS_FAT12: return "FAT12";
    case FS_FAT16: return "FAT16";
    case FS_FAT32: return "FAT32";
    case FS_EXFAT: return "exFAT";
    default:       return "format unread";
    }
}

/**
 * @brief Start slot 0 on the host that is up, outside ESP-IDF's mount.
 *
 * No slot deinit after a slot that did not start: it has no handle to stop.
 * @param host the host, SDMMC slot 0
 * @param slot the slot's pins and width
 * @return ESP_OK, or ESP-IDF's code with nothing started
 */
static esp_err_t slot_up(const sdmmc_host_t *host,
                         const sdmmc_slot_config_t *slot)
{
    const esp_err_t err = (*host->init)();
    return (err == ESP_OK) ? sdmmc_host_init_slot(host->slot, slot) : err;
}

/**
 * @brief What FatFs says of the card esp_vfs_fat_sdmmc_mount() just gave
 *        up on.
 *
 * That mount answers ESP_FAIL for every FatFs refusal alike, and only after
 * the card has started (its own start-up errors come back as they are): no
 * FAT volume on the card, a read error and an internal error are one code
 * to its caller.  So the card is started again here, the way the mount
 * starts it, and handed to FatFs alone, without the VFS (virtual file
 * system) path: f_mount()'s own answer, e.g. FR_NO_FILESYSTEM (13) for a
 * card that holds NTFS, a GPT or nothing.  The volume is let go before
 * returning; a mount is still storage_init()'s alone.
 *
 * Only on that failure, so a card that mounts costs nothing more.  The
 * work area is on the heap for the call: FATFS holds a sector, 4096 bytes
 * with the panel's CONFIG_FATFS_SECTOR_4096.
 *
 * @param host The host as the mount had it, SDMMC slot 0.
 * @param slot The slot's pins and width as the mount had them.
 * @param why  Set to the error that kept FatFs from being asked, or ESP_OK.
 * @return f_mount()'s FRESULT, or -1 with @p why set when FatFs could not
 *         be asked: no device, a card that no longer starts, no memory.
 */
static int probe_fatfs(const sdmmc_host_t *host,
                       const sdmmc_slot_config_t *slot, esp_err_t *why)
{
    esp_err_t err = slot_up(host, slot);
    if (err != ESP_OK) {
        *why = err;
        return -1;
    }
    int fr = -1;
    BYTE pdrv = 0xffu;
    sdmmc_card_t *card = calloc(1, sizeof(*card));
    FATFS *fs = calloc(1, sizeof(*fs));
    if (card == NULL || fs == NULL) {
        err = ESP_ERR_NO_MEM;
    } else if ((err = sdmmc_card_init(host, card)) == ESP_OK
               && (err = ff_diskio_get_drive(&pdrv)) == ESP_OK) {
        note_card(card);
        ff_diskio_register_sdmmc(pdrv, card);
        const char drv[3] = { (char)('0' + pdrv), ':', '\0' };
        fr = (int)f_mount(fs, drv, 1);
        (void)f_mount(NULL, drv, 0);
        ff_diskio_unregister(pdrv);
    }
    (void)(*host->deinit_p)(host->slot);
    free(fs);
    free(card);
    *why = err;
    return fr;
}

/**
 * @brief A mount that failed after the card started: which kind of card it
 *        is, said once in the log and kept for the screens.
 * @param err The mount's error.
 * @param host The host as the mount had it.
 * @param slot The slot as the mount had it.
 */
static void mount_failed(esp_err_t err, const sdmmc_host_t *host,
                         const sdmmc_slot_config_t *slot)
{
    set_state(CARD_STATE_UNREADABLE);
    if (err != ESP_FAIL) {
        /* The card's start-up or the mount's memory, by ESP-IDF's name. */
        snprintf(s.status, sizeof(s.status), "%s", esp_err_to_name(err));
        ESP_LOGW(TAG, "mount failed: %s", esp_err_to_name(err));
        return;
    }
    esp_err_t why = ESP_OK;
    const int fr = probe_fatfs(host, slot, &why);
    if (fr == (int)FR_NO_FILESYSTEM) {
        set_state(CARD_STATE_NO_FAT);
        snprintf(s.status, sizeof(s.status), "no FAT volume");
        ESP_LOGW(TAG, "card holds no FAT volume (FatFs %d): "
                      "format it FAT32 or exFAT", fr);
    } else if (fr >= 0) {
        snprintf(s.status, sizeof(s.status), "FatFs %d", fr);
        ESP_LOGW(TAG, "mount failed: FatFs %d", fr);
    } else {
        snprintf(s.status, sizeof(s.status), "%s", esp_err_to_name(err));
        ESP_LOGW(TAG, "mount failed: %s, card check: %s",
                 esp_err_to_name(err), esp_err_to_name(why));
    }
}

/**
 * @brief Read the volume's total and free bytes from FatFs.
 * @param total receives the volume's size in bytes
 * @param freebytes receives the free bytes
 * @return true when both were read; false leaves the two outputs as they were
 */
static bool fat_usage(uint64_t *total, uint64_t *freebytes)
{
    uint64_t t = 0;
    uint64_t f = 0;
    if (esp_vfs_fat_info(STORAGE_MOUNT_POINT, &t, &f) != ESP_OK) {
        return false;
    }
    *total = t;
    *freebytes = f;
    return true;
}

/**
 * @brief The card's supply on: made once, so a retry after "no card" finds
 *        it on.
 * @return ESP_OK, or the code of a supply that did not come up, with
 *         storage_status() saying so
 */
static esp_err_t supply_up(void)
{
    if (s.pwr != NULL) {
        return ESP_OK;
    }
    const sd_pwr_ctrl_ldo_config_t ldo = {
        .ldo_chan_id = BOARD_SD_LDO_CHAN,
    };
    const esp_err_t err = sd_pwr_ctrl_new_on_chip_ldo(&ldo, &s.pwr);
    if (err != ESP_OK) {
        s.pwr = NULL;
        set_state(CARD_STATE_UNREADABLE);
        snprintf(s.status, sizeof(s.status), "LDO %s", esp_err_to_name(err));
        ESP_LOGW(TAG, "card supply failed: %s", s.status);
    }
    return err;
}

/**
 * @brief SDMMC slot 0, 4-bit, on its IO MUX pins (board_pins.h).
 * @param host takes the host, with the card's supply
 * @param slot takes the slot's pins and width
 */
static void slot_config(sdmmc_host_t *host, sdmmc_slot_config_t *slot)
{
    *host = (sdmmc_host_t)SDMMC_HOST_DEFAULT();
    host->slot = BOARD_SD_SLOT;
    host->max_freq_khz = BOARD_SD_FREQ_KHZ;
    host->pwr_ctrl_handle = s.pwr;

    *slot = (sdmmc_slot_config_t)SDMMC_SLOT_CONFIG_DEFAULT();
    slot->width = BOARD_SD_WIDTH;
    slot->clk = BOARD_SD_PIN_CLK;
    slot->cmd = BOARD_SD_PIN_CMD;
    slot->d0 = BOARD_SD_PIN_D0;
    slot->d1 = BOARD_SD_PIN_D1;
    slot->d2 = BOARD_SD_PIN_D2;
    slot->d3 = BOARD_SD_PIN_D3;
    slot->flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;
}

/**
 * @brief Mount whatever the slot holds, under s.lock, with nothing mounted.
 * @return As storage_init().
 */
static esp_err_t mount_locked(void)
{
    s.status[0] = '\0';
    s.label[0] = '\0';
    note_card(NULL);

    esp_err_t err = supply_up();
    if (err != ESP_OK) {
        return err;
    }
    sdmmc_host_t host;
    sdmmc_slot_config_t slot;
    slot_config(&host, &slot);

    esp_vfs_fat_sdmmc_mount_config_t mount = {
        /* A mount never formats: only storage_format() erases a card, after
         * its own checks. */
        .format_if_mount_failed = false,
        .max_files = 4,
        .allocation_unit_size = 16 * 1024,
    };

    /*
     * The SDMMC host is shared with the C6's SDIO link on slot 1, which
     * esp_hosted starts before app_main().  The mount starts slot 0 itself
     * on the host that is up (sdmmc_host_init() returns the existing
     * controller), and stops slot 0 on every failure after that.  A slot
     * that did not start has no handle to stop, so the stop leaves the C6's
     * slot 1 as it is; a stop of slot 0 that started removes slot 0 alone,
     * and the controller stays while slot 1 is registered.  A slot 0
     * started here beforehand would make the mount's own start fail with
     * ESP_ERR_INVALID_STATE.
     *
     * ESP-IDF's mount logs every failure of its own at E level, "no card"
     * among them ("sdmmc_card_init failed (0x107)").  An empty slot is not
     * a fault: its tag is quiet for the call, and the outcome is logged
     * here, once per attempt.
     */
    const esp_log_level_t was = esp_log_level_get(STORAGE_IDF_MOUNT_TAG);
    esp_log_level_set(STORAGE_IDF_MOUNT_TAG, ESP_LOG_NONE);
    err = esp_vfs_fat_sdmmc_mount(STORAGE_MOUNT_POINT, &host, &slot, &mount,
                                  &s.card);
    esp_log_level_set(STORAGE_IDF_MOUNT_TAG, was);
    if (err != ESP_OK) {
        if (err == ESP_ERR_TIMEOUT || err == ESP_ERR_NOT_FOUND ||
            err == ESP_ERR_INVALID_RESPONSE) {
            set_state(CARD_STATE_NONE);
            snprintf(s.status, sizeof(s.status), "no card");
            ESP_LOGI(TAG, "no card (%s)", esp_err_to_name(err));
            return ESP_ERR_NOT_FOUND;
        }
        /* The check starts the card again on its own. */
        mount_failed(err, &host, &slot);
        return err;
    }

    note_card(s.card);
    s.mounted = true;
    s.lost = false;
    set_state(CARD_STATE_MOUNTED);
    s.drive[0] = '\0';
    const BYTE pdrv = ff_diskio_get_pdrv_card(s.card);
    if (pdrv != 0xffu) {
        snprintf(s.drive, sizeof(s.drive), "%u:", (unsigned)pdrv);
    }
    read_name();
    uint64_t total = 0;
    uint64_t freebytes = 0;
    (void)fat_usage(&total, &freebytes);
    const unsigned long long mb = total / (1024ULL * 1024ULL);
    ESP_LOGI(TAG, "%s mounted, %s, %llu MB", s.name, volume_format(), mb);
    /* The name is written: now the readers without the lock may see it. */
    atomic_fetch_add(&s.mounts, 1u);
    publish();
    return ESP_OK;
}

/**
 * @brief Let the volume go, under s.lock, with nothing holding it.
 *
 * No card traffic: f_mount(NULL) forgets the volume without writing, and
 * the slot is let go.  The SDMMC host stays up: the radio's slot 1 shares
 * it.
 */
static void unmount_locked(void)
{
    if (!s.mounted) {
        return;
    }
    /* The state first, then the flag that lets the readers without the
     * lock read it: never "not usable" beside "mounted". */
    if (atomic_load(&s.state_now) == (int)CARD_STATE_MOUNTED) {
        set_state(CARD_STATE_NONE);
    }
    atomic_store(&s.usable, false);
    (void)esp_vfs_fat_sdcard_unmount(STORAGE_MOUNT_POINT, s.card);
    s.card = NULL;
    s.mounted = false;
    s.lost = false;
    s.drive[0] = '\0';
}

/**
 * @brief The mounted volume is not to be used again: its card is gone
 *        (CARD_STATE_NONE) or fails its reads (CARD_STATE_UNREADABLE).  Under
 *        s.lock.  The state is stored before the flag the readers without the
 *        lock go by.  Unmounted at once when nothing holds it, at the last
 *        release otherwise.
 * @param state what storage_card_state() returns from now on: CARD_STATE_NONE
 *        or CARD_STATE_UNREADABLE
 */
static void drop_locked(card_state_t state)
{
    set_state(state);
    s.lost = true;
    publish();
    if (s.holds == 0u) {
        unmount_locked();
    }
}

/**
 * @brief The card the volume was mounted from does not answer: taken out or
 *        swapped.
 * @param fr FatFs's answer (FRESULT) that showed it, for the log line
 * @param how the call that found it, for the log line
 */
static void lose_locked(int fr, const char *how)
{
    if (!s.mounted) {
        return;
    }
    if (!s.lost) {
        ESP_LOGI(TAG, "card gone (%s: FatFs %d)", how, fr);
    }
    snprintf(s.status, sizeof(s.status), "no card");
    note_card(NULL);
    drop_locked(CARD_STATE_NONE);
}

/**
 * @brief Whether the mounted card still answers: one SEND_STATUS (CMD13)
 *        through FatFs, under its volume lock, so it does not cut into a read
 *        or a write another task has under way.
 *
 * FatFs asks the disk's status at the start of every call, and ESP-IDF's
 * SD status only sends CMD13 while its check is on; it is on for this call
 * alone.  f_getfree() answers from the count FatFs keeps once the mount
 * counted it, so a card that answers costs that one command.  A card that
 * does not answer makes FatFs drop the volume (FR_NOT_READY), and every
 * file and folder still open on it fails from then on without card
 * traffic.  ESP-IDF says that at E level, "Check status failed (0x107)";
 * a card looked for and gone is not a fault, so those tags are quiet for
 * the call.
 * @return FatFs's answer (FRESULT): FR_OK for a card that answers, and for a
 *         volume without a drive number, which is not asked
 */
static int probe_locked(void)
{
    if (s.drive[0] < '0' || s.drive[0] > '9') {
        return (int)FR_OK;          /* no drive number: nothing to ask */
    }
    const BYTE pdrv = (BYTE)(s.drive[0] - '0');
    const esp_log_level_t was_disk = esp_log_level_get(STORAGE_IDF_DISKIO_TAG);
    const esp_log_level_t was_cmd = esp_log_level_get(STORAGE_IDF_CMD_TAG);
    esp_log_level_set(STORAGE_IDF_DISKIO_TAG, ESP_LOG_NONE);
    esp_log_level_set(STORAGE_IDF_CMD_TAG, ESP_LOG_NONE);
    ff_sdmmc_set_disk_status_check(pdrv, true);
    DWORD free_clusters = 0u;
    FATFS *fs = NULL;
    const FRESULT fr = f_getfree(s.drive, &free_clusters, &fs);
    ff_sdmmc_set_disk_status_check(pdrv, false);
    esp_log_level_set(STORAGE_IDF_CMD_TAG, was_cmd);
    esp_log_level_set(STORAGE_IDF_DISKIO_TAG, was_disk);
    return (int)fr;
}

/**
 * @brief FatFs's answers that say the card stopped answering rather than that
 *        a name or the volume's contents are wrong.
 * @param fr FatFs's answer (FRESULT)
 * @return true for FR_DISK_ERR, FR_NOT_READY and FR_INVALID_OBJECT
 */
static bool removal_shaped(int fr)
{
    return fr == (int)FR_DISK_ERR || fr == (int)FR_NOT_READY
           || fr == (int)FR_INVALID_OBJECT;
}

esp_err_t storage_init(void)
{
    if (!lock_ready()) {
        return ESP_ERR_NO_MEM;
    }
    lock();
    if (s.mounted && s.lost && s.holds == 0u) {
        unmount_locked();
    }
    esp_err_t err = ESP_OK;
    if (s.formatting) {
        err = ESP_ERR_INVALID_STATE;
    } else if (s.mounted) {
        err = s.lost ? ESP_ERR_INVALID_STATE : ESP_OK;
    } else {
        err = mount_locked();
    }
    unlock();
    return err;
}

/**
 * @brief storage_check() and storage_confirm(): the mounted volume asked
 *        whether its card answers, let go where it does not, and with
 *        @p mount an empty slot mounted.
 * @param mount true to mount a slot with no volume
 * @return storage_card_state() after the look
 */
static card_state_t look(bool mount)
{
    if (!lock_ready()) {
        return CARD_STATE_NONE;
    }
    lock();
    if (s.mounted && !s.lost) {
        /* Only an answer that says the card stopped answering: a volume
         * lock another task holds past FatFs's wait (FR_TIMEOUT) is not a
         * card taken out. */
        const int fr = probe_locked();
        if (removal_shaped(fr)) {
            lose_locked(fr, "check");
        }
    }
    if (s.mounted && s.lost && s.holds == 0u) {
        unmount_locked();
    }
    if (mount && !s.mounted && !s.formatting) {
        (void)mount_locked();
    }
    unlock();
    return storage_card_state();
}

card_state_t storage_check(void)
{
    return look(true);
}

card_state_t storage_confirm(void)
{
    /* No volume usable: nothing to ask, and no lock to wait for. */
    if (!atomic_load(&s.usable)) {
        return storage_card_state();
    }
    return look(false);
}

bool storage_hold(void)
{
    if (s.lock == NULL) {
        return false;
    }
    lock();
    const bool ok = s.mounted && !s.lost;
    if (ok) {
        ++s.holds;
    }
    unlock();
    return ok;
}

bool storage_hold_mount(unsigned mount)
{
    if (s.lock == NULL) {
        return false;
    }
    lock();
    const bool ok = s.mounted && !s.lost
                    && atomic_load(&s.mounts) == mount;
    if (ok) {
        ++s.holds;
    }
    unlock();
    return ok;
}

void storage_release(void)
{
    if (s.lock == NULL) {
        return;
    }
    lock();
    if (s.holds > 0u) {
        --s.holds;
    }
    if (s.holds == 0u && s.mounted && s.lost) {
        unmount_locked();
    }
    unlock();
}

FILE *storage_fopen(const char *path, const char *mode)
{
    if (path == NULL || mode == NULL || !storage_hold()) {
        return NULL;
    }
    FILE *f = fopen(path, mode);
    if (f == NULL) {
        storage_release();
    }
    return f;
}

FILE *storage_fopen_new(const char *path)
{
    if (path == NULL || !storage_hold()) {
        errno = ENODEV;
        return NULL;
    }
    FILE *f = log_open_new(path);
    if (f == NULL) {
        const int err = errno;   /* the release can unmount */
        storage_release();
        errno = err;
    }
    return f;
}

int storage_fclose(FILE *f)
{
    if (f == NULL) {
        return EOF;
    }
    const int r = fclose(f);
    storage_release();
    return r;
}

void storage_deinit(void)
{
    if (s.lock != NULL) {
        lock();
        if (s.formatting) {         /* its card is not let go under it */
            unlock();
            return;
        }
    }
    /* The end: nothing may still be open, so no hold is waited for. */
    s.holds = 0u;
    unmount_locked();
    if (s.pwr != NULL) {
        (void)sd_pwr_ctrl_del_on_chip_ldo(s.pwr);
        s.pwr = NULL;
    }
    /* Nothing is known of the slot until the next storage_init(). */
    set_state(CARD_STATE_NONE);
    note_card(NULL);
    s.status[0] = '\0';
    if (s.lock != NULL) {
        unlock();
    }
}

unsigned storage_mount_count(void)
{
    return atomic_load(&s.mounts);
}

bool storage_held(void)
{
    return atomic_load(&s.holds) != 0u;
}

uint8_t storage_fs_type(void)
{
    return atomic_load(&s.usable) ? (uint8_t)atomic_load(&s.fs_type) : 0u;
}

bool storage_mounted(void)
{
    return atomic_load(&s.usable);
}

void storage_card_name(char *out, size_t n)
{
    if (out == NULL || n == 0u) {
        return;
    }
    taskENTER_CRITICAL(&s_name_mux);
    snprintf(out, n, "%s", atomic_load(&s.usable) ? s.name : "");
    taskEXIT_CRITICAL(&s_name_mux);
}

const char *storage_status(void)
{
    return s.status;
}

card_state_t storage_card_state(void)
{
    return atomic_load(&s.usable) ? CARD_STATE_MOUNTED
                                  : (card_state_t)atomic_load(&s.state_now);
}

uint32_t storage_card_key(void)
{
    return atomic_load(&s.key);
}

uint32_t storage_card_sectors(void)
{
    return atomic_load(&s.sectors);
}

uint64_t storage_total_bytes(void)
{
    uint64_t t = 0;
    uint64_t f = 0;
    if (!storage_hold()) {
        return 0;
    }
    const bool ok = fat_usage(&t, &f);
    storage_release();
    return ok ? t : 0;
}

uint64_t storage_free_bytes(void)
{
    uint64_t t = 0;
    uint64_t f = 0;
    if (!storage_hold()) {
        return 0;
    }
    const bool ok = fat_usage(&t, &f);
    storage_release();
    return ok ? f : 0;
}

/**
 * @brief A read of the mounted card failed with @p fr.  Under s.lock, with
 *        the caller's hold given back.  A failure that does not say the card
 *        stopped answering leaves the volume as it is.  One that does is
 *        asked about (probe_locked()): a card that does not answer is taken
 *        out or swapped (lose_locked()).  One that answers fails its reads on
 *        its own: it is unreadable and let go, and not mounted again by this
 *        call, so a card that fails every read costs one mount per look and
 *        not a loop.  An answer that says neither, such as FatFs's volume
 *        lock not taken in time, leaves the volume as it is.
 * @param fr FatFs's answer (FRESULT) to the read
 * @param how the call that read, for the log line
 * @return whether the volume was let go for a card gone and may be
 *         mounted again now.
 */
static bool read_failed_locked(int fr, const char *how)
{
    if (!s.mounted || s.lost || !removal_shaped(fr)) {
        return false;
    }
    const int asked = probe_locked();
    if (removal_shaped(asked)) {
        lose_locked(asked, how);
        return !s.mounted;
    }
    if (asked != (int)FR_OK) {
        return false;
    }
    ESP_LOGW(TAG, "card answers and does not read (%s: FatFs %d)", how, fr);
    snprintf(s.status, sizeof(s.status), "FatFs %d", fr);
    drop_locked(CARD_STATE_UNREADABLE);
    return false;
}

const char *storage_drive(void)
{
    return s.drive;
}

bool storage_read_end(int fr, const char *how, bool may_mount)
{
    lock();
    if (s.holds > 0u) {
        --s.holds;
    }
    bool mounted_again = false;
    if (read_failed_locked(fr, how) && may_mount) {
        mounted_again = (mount_locked() == ESP_OK);
    }
    /* The last hold of a volume another task found gone, as
     * storage_release() lets it go. */
    if (s.holds == 0u && s.mounted && s.lost) {
        unmount_locked();
    }
    unlock();
    return mounted_again;
}

/* -------------------------------------------------- the card for a format */

card_fmt_code_t storage_format_begin(void)
{
    if (!lock_ready()) {
        return CARD_FMT_MEMORY;
    }
    lock();
    card_fmt_code_t r = CARD_FMT_OK;
    if (s.formatting || s.holds != 0u) {
        r = CARD_FMT_IN_USE;
    } else {
        /* Holds and mounts refuse from here on; the lock itself is given
         * back, so no frame waits for the format. */
        s.formatting = true;
        unmount_locked();
        set_state(CARD_STATE_NONE);
    }
    unlock();
    return r;
}

esp_err_t storage_format_card_up(sdmmc_card_t *card)
{
    esp_err_t err = supply_up();
    if (err != ESP_OK) {
        return err;
    }
    sdmmc_host_t host;
    sdmmc_slot_config_t slot;
    slot_config(&host, &slot);
    err = slot_up(&host, &slot);
    if (err != ESP_OK) {
        return err;
    }
    err = sdmmc_card_init(&host, card);
    if (err != ESP_OK) {
        (void)(*host.deinit_p)(host.slot);
    }
    return err;
}

void storage_format_card_down(void)
{
    (void)sdmmc_host_deinit_slot(BOARD_SD_SLOT);
}

void storage_format_label(char out[STORAGE_LABEL_SIZE])
{
    lock();
    memcpy(out, s.label, STORAGE_LABEL_SIZE);
    unlock();
}

/**
 * @brief Name the volume: @p label, or STORAGE_LABEL_NEW where FatFs does
 *        not take it, as a FAT label takes fewer characters than an exFAT
 *        one.
 * @param label the label, UTF-8; "" for STORAGE_LABEL_NEW
 * @return FatFs's answer
 */
static FRESULT set_label(const char *label)
{
    char name[sizeof(s.drive) + STORAGE_LABEL_SIZE];
    FRESULT fr = FR_INVALID_NAME;
    if (label[0] != '\0') {
        snprintf(name, sizeof(name), "%s%s", s.drive, label);
        fr = f_setlabel(name);
    }
    if (fr == FR_INVALID_NAME) {
        snprintf(name, sizeof(name), "%s%s", s.drive, STORAGE_LABEL_NEW);
        fr = f_setlabel(name);
    }
    return fr;
}

esp_err_t storage_format_end(const char *label, storage_fmt_info_t *out)
{
    lock();
    s.formatting = false;
    esp_err_t err = mount_locked();
    if (err == ESP_OK && label != NULL) {
        const FRESULT fr = set_label(label);
        DWORD free_clusters = 0u;
        FATFS *fs = NULL;
        if (fr != FR_OK || f_getfree(s.drive, &free_clusters, &fs) != FR_OK
            || fs == NULL) {
            ESP_LOGW(TAG, "the new volume does not take its label: FatFs %d",
                     (int)fr);
            err = ESP_FAIL;
        } else {
            out->fs_type = fs->fs_type;
            out->cluster_kb = (uint16_t)(fs->csize / 2u);
            out->sectors = (uint32_t)s.card->csd.capacity;
        }
        read_name();
    }
    unlock();
    return err;
}
