/**
 * @file panel_prnfiles.c
 * @brief The label printer files on the panel (panel_prnfiles.h).
 *
 * The index is built by one task at a time (the main task at the start,
 * then the logger task) in s_build and published into s_pub under s_lock.
 * The frame task and the `blec` task copy s_pub under the same lock when
 * its count of reads moved: neither reads a half-written index, and the
 * card is never read under the lock.
 *
 * The driver: the logger task parses the file into s_drv and marks it
 * waiting; the `blec` task hands it to print_ctl_driver() and clears the
 * mark.  While the mark is set the logger task leaves s_drv alone.
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_prnfiles.h"

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include "card_tree.h"
#include "panel_prnfetch.h"
#include "prn_builtin.h"
#include "prn_index.h"
#include "settings.h"
#include "storage.h"

/** @brief The console lines' tag. */
static const char *TAG = "prnfiles";

/** @brief What waits for the `blec` task. */
enum {
    DRV_NONE = 0, /**< nothing */
    DRV_SPEC,     /**< s_drv, to take */
    DRV_NO_FILE,  /**< no file loads: the controller holds none */
    DRV_WAIT      /**< a fetch or the folder read holds the folder: the
                       read waits, the wish stays */
};

/** @brief The index being built, PSRAM. */
static prn_index_t *s_build;
/** @brief The index published, PSRAM, under s_lock. */
static prn_index_t *s_pub;
/** @brief The `blec` task's copy for a scan, PSRAM. */
static prn_index_t *s_scan;
/** @brief A spec to parse into while the index is built, PSRAM. */
static prn_spec_t  *s_parse;
/** @brief The driver for the `blec` task, PSRAM. */
static prn_spec_t  *s_drv;
/** @brief A card file's bytes and one more, PSRAM. */
static char        *s_buf;
/** @brief Guards s_pub. */
static SemaphoreHandle_t s_lock;
/** @brief The start's read is done: the logger task may build. */
static atomic_bool s_ready;
/** @brief Reads published; the frame task's copy is of s_seen. */
static atomic_uint s_reads;
/** @brief The reads the frame task's copy holds. */
static unsigned    s_seen;
/** @brief The reads the scan's copy holds, the `blec` task's. */
static unsigned    s_scan_seen;
/** @brief RESCAN FILES asked. */
static atomic_bool s_want_scan;
/** @brief A driver asked. */
static atomic_bool s_want_drv;
/** @brief The logger task parses the driver asked: set before s_want_drv
 *         is cleared, cleared after s_drv_state is set, so
 *         panel_prnfiles_pending() sees no gap. */
static atomic_bool s_parsing;
/** @brief DRV_*, what waits for the `blec` task. */
static atomic_int  s_drv_state;
/** @brief Guards s_drv_id. */
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
/** @brief The id asked, `prn_drv`'s. */
static char        s_drv_id[PRN_ID_MAX + 1u];

/** @brief Names a walk of the folder collected: one past the index's
 *         room, so the files over it are counted. */
typedef struct {
    char     name[PRN_INDEX_CARD][STORAGE_NAME_MAX]; /**< the names */
    unsigned held;   /**< names kept */
    unsigned files;  /**< `.prn` files the walk found */
} walk_t;

/** @brief storage_walk()'s callback: one file's name.
 *  @param entry The entry.  @param ctx The walk_t. */
static void walk_take(const storage_entry_t *entry, void *ctx)
{
    walk_t *w = (walk_t *)ctx;
    if (entry->is_dir) {
        return;
    }
    ++w->files;
    if (w->held < PRN_INDEX_CARD) {
        memcpy(w->name[w->held], entry->name, STORAGE_NAME_MAX);
        w->name[w->held][STORAGE_NAME_MAX - 1u] = '\0';
        ++w->held;
    }
}

/**
 * @brief Read one card file whole into s_buf.
 * @param name The file's name in the folder.
 * @param len  Receives its bytes; PRN_FILE_MAX + 1 for a longer file.
 * @return false for a file that will not open or a read error.
 */
static bool read_file(const char *name, size_t *len)
{
    char path[STORAGE_NAME_MAX + sizeof(CARD_PRINTER_CONF) + 16u];
    storage_path(CARD_PRINTER_CONF, name, path, sizeof(path));
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return false;
    }
    *len = fread(s_buf, 1u, PRN_FILE_MAX + 1u, f);
    const bool bad = ferror(f) != 0;
    fclose(f);
    return !bad;
}

/**
 * @brief Build the index in s_build: the built-in files, then the card
 *        folder's, the card held across the walk and the reads.
 * @param card read the card folder: the read panel_prnfetch_scan_begin()
 *        started; false while a fetch holds the folder
 */
static void build(bool card)
{
    /* 1KiB of names: static, off the reading task's stack. */
    static walk_t w;
    prn_index_clear(s_build);
    (void)prn_index_add_builtins(s_build, s_parse);
    memset(&w, 0, sizeof(w));
    if (!card) {
        ESP_LOGI(TAG, "a fetch works in the folder: built-in files until "
                      "it ends");
        return;
    }
    if (!storage_hold()) {
        ESP_LOGI(TAG, "no card: the built-in printer files only");
        return;
    }
    /* A fetch cut between its renames left `<id>.OLD`: it is the file
     * the card had, so it is read under its name. */
    panel_prnfetch_recover();
    const int found = storage_walk(CARD_PRINTER_CONF, ".prn", walk_take, &w,
                                   NULL);
    s_build->card_read = found >= 0 || found == STORAGE_WALK_NO_DIR;
    for (unsigned i = 0u; i < w.held; ++i) {
        size_t len = 0u;
        int k;
        if (!read_file(w.name[i], &len)) {
            k = prn_index_add_unread(s_build, w.name[i]);
        } else {
            k = prn_index_add(s_build, w.name[i], s_buf, len, false, s_parse);
        }
        if (k >= 0 && s_build->e[k].code != 0u) {
            ESP_LOGW(TAG, "%s refused: E%02u line %u", w.name[i],
                     (unsigned)s_build->e[k].code,
                     (unsigned)s_build->e[k].line);
        } else if (k >= 0) {
            ESP_LOGI(TAG, "%s: %s version %u", w.name[i], s_build->e[k].name,
                     (unsigned)s_build->e[k].version);
        }
    }
    s_build->over = (uint16_t)(w.files > w.held ? w.files - w.held : 0u);
    storage_release();
    if (s_build->over > 0u) {
        ESP_LOGW(TAG, "%u files in /%s, the first %u read: E31",
                 w.files, CARD_PRINTER_CONF, w.held);
    }
}

/** @brief Publish s_build. */
static void publish(void)
{
    (void)xSemaphoreTake(s_lock, portMAX_DELAY);
    *s_pub = *s_build;
    (void)xSemaphoreGive(s_lock);
    atomic_fetch_add(&s_reads, 1u);
    ESP_LOGI(TAG, "%u printer files: %u on the card, %u not read",
             (unsigned)s_build->n, (unsigned)s_build->card,
             (unsigned)s_build->over);
}

/**
 * @brief Parse the file that drives @p id into s_drv, from s_build (the
 *        reading task's own copy).
 * @param id The id.
 * @return DRV_SPEC, DRV_NO_FILE, or DRV_WAIT while a fetch or the folder
 *         read holds the folder
 */
static int resolve(const char *id)
{
    const int d = prn_index_driver(s_build, id);
    if (d < 0) {
        ESP_LOGW(TAG, "driver %s: no file loads", id);
        return DRV_NO_FILE;
    }
    const prn_entry_t *e = &s_build->e[d];
    prn_perr_t err = { 0u, 0u };
    bool ok = false;
    if (e->builtin) {
        ok = print_builtin_spec(e->id, s_drv, &err);
    } else {
        bool held = false;
        if (!panel_prnfetch_share(CARD_PRINTER_CONF, false, &held)) {
            return DRV_WAIT;
        }
        if (storage_hold()) {
            size_t len = 0u;
            ok = read_file(e->file, &len)
                 && prn_parse(s_buf, len, e->file, s_drv, &err);
            storage_release();
        }
        panel_prnfetch_unshare();
    }
    if (!ok || strcmp(s_drv->id, id) != 0) {
        /* Changed on the card since the read: RESCAN FILES shows why. */
        ESP_LOGW(TAG, "driver %s: %s refused at the take: E%02u line %u",
                 id, e->file, (unsigned)err.code, (unsigned)err.line);
        return DRV_NO_FILE;
    }
    ESP_LOGI(TAG, "driver %s: %s version %u, %s", id, e->file,
             (unsigned)e->version, e->builtin ? "built in" : "card");
    return DRV_SPEC;
}

/** @brief The driver asked, when the `blec` task took the last one. */
static void drive(void)
{
    if (!atomic_load(&s_want_drv) || atomic_load(&s_drv_state) != DRV_NONE) {
        return;
    }
    atomic_store(&s_parsing, true);
    atomic_store(&s_want_drv, false);
    char id[PRN_ID_MAX + 1u];
    taskENTER_CRITICAL(&s_mux);
    memcpy(id, s_drv_id, sizeof(id));
    taskEXIT_CRITICAL(&s_mux);
    const int r = resolve(id);
    if (r == DRV_WAIT) {
        /* Asked again on a later frame, once the folder is free. */
        atomic_store(&s_want_drv, true);
    } else {
        atomic_store(&s_drv_state, r);
    }
    atomic_store(&s_parsing, false);
}

void panel_prnfiles_start(void)
{
    const uint32_t caps = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT;
    s_build = heap_caps_calloc(1u, sizeof(prn_index_t), caps);
    s_pub = heap_caps_calloc(1u, sizeof(prn_index_t), caps);
    s_scan = heap_caps_calloc(1u, sizeof(prn_index_t), caps);
    s_parse = heap_caps_calloc(1u, sizeof(prn_spec_t), caps);
    s_drv = heap_caps_calloc(1u, sizeof(prn_spec_t), caps);
    s_buf = heap_caps_malloc(PRN_FILE_MAX + 1u, caps);
    s_lock = xSemaphoreCreateMutex();
    if (s_build == NULL || s_pub == NULL || s_scan == NULL || s_parse == NULL
        || s_drv == NULL || s_buf == NULL || s_lock == NULL) {
        ESP_LOGE(TAG, "no memory: the built-in printer file only");
        s_lock = NULL;
        return;
    }
    /* No fetch runs before the first frame; should one hold the folder,
     * the wish stays and panel_prnfiles_serve() reads it after. */
    atomic_store(&s_want_scan, true);
    const bool card = panel_prnfetch_scan_begin(&s_want_scan);
    build(card);
    if (card) {
        panel_prnfetch_scan_end();
    }
    publish();
    panel_prnfiles_driver(settings_text(SET_TEXT_PRN_DRV));
    drive();
    atomic_store(&s_ready, true);
}

bool panel_prnfiles_rescan(void)
{
    if (!atomic_load(&s_ready)) {
        return false;
    }
    atomic_store(&s_want_scan, true);
    return true;
}

void panel_prnfiles_driver(const char *id)
{
    taskENTER_CRITICAL(&s_mux);
    (void)snprintf(s_drv_id, sizeof(s_drv_id), "%s", id != NULL ? id : "");
    taskEXIT_CRITICAL(&s_mux);
    atomic_store(&s_want_drv, true);
}

void panel_prnfiles_serve(void)
{
    if (!atomic_load(&s_ready)) {
        return;
    }
    /* While a fetch holds the folder the whole read waits: the wish
     * stays, and this runs it on the first frame after the fetch. */
    if (panel_prnfetch_scan_begin(&s_want_scan)) {
        build(true);
        panel_prnfetch_scan_end();
        publish();
        atomic_store(&s_want_drv, true);
    }
    drive();
}

void panel_prnfiles_frame(void)
{
    const unsigned reads = atomic_load(&s_reads);
    if (s_lock == NULL || reads == s_seen) {
        return;
    }
    (void)xSemaphoreTake(s_lock, portMAX_DELAY);
    prn_index_show(s_pub);
    (void)xSemaphoreGive(s_lock);
    s_seen = reads;
}

bool panel_prnfiles_pending(void)
{
    /* Read against the order drive() writes in. */
    return atomic_load(&s_ready)
           && (atomic_load(&s_want_drv) || atomic_load(&s_parsing)
               || atomic_load(&s_drv_state) != DRV_NONE);
}

void panel_prnfiles_blec(print_ctl_t *c, uint32_t now)
{
    const int st = atomic_load(&s_drv_state);
    if (st == DRV_SPEC) {
        if (c->spec_ok && memcmp(&c->spec, s_drv, sizeof(c->spec)) == 0) {
            /* The same file again (a RESCAN): the link and the roll stay. */
            atomic_store(&s_drv_state, DRV_NONE);
        } else if (print_ctl_driver(c, s_drv, now)) {
            atomic_store(&s_drv_state, DRV_NONE);
        } else if (print_ctl_no_driver(c, now)) {
            /* Refused for the file, not for a job: a job or a scan in work
             * refuses both, a request that waits for it neither. */
            ESP_LOGW(TAG, "driver %s refused by the controller", s_drv->id);
            atomic_store(&s_drv_state, DRV_NONE);
        }
    } else if (st == DRV_NO_FILE && print_ctl_no_driver(c, now)) {
        atomic_store(&s_drv_state, DRV_NONE);
    }
}

void panel_prnfiles_scan(print_ctl_t *c)
{
    const unsigned reads = atomic_load(&s_reads);
    if (s_lock == NULL || print_ctl_busy(c)) {
        return;
    }
    if (reads != s_scan_seen || c->index == NULL) {
        (void)xSemaphoreTake(s_lock, portMAX_DELAY);
        *s_scan = *s_pub;
        (void)xSemaphoreGive(s_lock);
        s_scan_seen = reads;
        /* The last list named the old index's files. */
        bleu_list_clear(&c->b.list);
    }
    print_ctl_index(c, s_scan);
}

void panel_prnfiles_print(void)
{
    const prn_index_t *x = prn_index_now();
    printf("printer files: %u, %u on the card%s, %u not read (E31)\n",
           (unsigned)x->n, (unsigned)x->card,
           x->card_read ? "" : " (card not read)", (unsigned)x->over);
    for (unsigned i = 0u; i < x->n; ++i) {
        const prn_entry_t *e = &x->e[i];
        if (e->code != 0u) {
            printf("  %s %s: E%02u line %u\n", e->builtin ? "built in" : "card",
                   e->file, (unsigned)e->code, (unsigned)e->line);
        } else {
            printf("  %s %s: %s, %s version %u%s\n",
                   e->builtin ? "built in" : "card", e->file, e->id, e->name,
                   (unsigned)e->version,
                   prn_index_in_force(x, (int)i) ? ", in force" : "");
        }
    }
}
