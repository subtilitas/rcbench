/**
 * @file panel_prnfetch.c
 * @brief PRINTER FILES (panel_prnfetch.h): the bundle's download through
 *        wifi_access's DEVICE job, and its check and card write on the task
 *        `prnfetch`.
 *
 * The frame starts the job from the row's hold and follows the download.
 * Once the bundle is in PSRAM (pseudo-static random-access memory) with
 * the release key's verdict on its `.sig`, `prnfetch` runs prnb_take():
 * the verdict first (only FW_SIG_OK passes, whatever RCBENCH_SIGN_ENFORCE
 * says), every rule of the bundle and every file through prn_parse(), and
 * only then the card writes, each `<id>.NEW` and a rename.  The frame
 * never waits on the card.
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_prnfetch.h"

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "card_tree.h"
#include "panel.h"
#include "panel_devimg.h"
#include "panel_devupd.h"
#include "panel_prnfiles.h"
#include "prn_bundle.h"
#include "rcbench_version.h"
#include "storage.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "upd_prn.h"
#include "upd_screen.h"
#include "wifi_access.h"

/** @brief The console lines' tag. */
static const char *TAG = "prnfetch";

/** @brief `prnfetch`'s stack, bytes: FatFs's calls and prn_parse();
 *         docs/Performance.md holds it. */
#define PRNFETCH_STACK 8192u
/** @brief `prnfetch`'s priority: under the UI loop's, as `devimg`. */
#define PRNFETCH_PRIO  1u
/** @brief `prnfetch`'s core: 0, with the UI. */
#define PRNFETCH_CORE  0
/** @brief wa_fetch_t.asset of the bundle's DEVICE job: past every
 *         devimg_id_t. */
#define PRNFETCH_ASSET 0x50u

_Static_assert(PRNB_NAME_MAX <= WIFI_DEV_NAME_MAX,
               "the download takes the bundle's name");
_Static_assert(PRNB_NAME_MAX + sizeof(".sig") - 1u <= WA_DEV_SIG_NAME_MAX,
               "and its signature's beside it");

/** @brief What `prnfetch` works on, in PSRAM for the one job. */
typedef struct {
    prn_spec_t spec;                   /**< prn_parse()'s scratch */
    char       card[PRN_FILE_MAX + 1u]; /**< a card file's text */
    prnb_t     bl;                     /**< the bundle's files */
} work_t;

/** @brief A fetch's job. */
typedef struct {
    uint8_t   *buf;    /**< the bundle, from the download */
    uint32_t   n;      /**< its bytes */
    fw_sig_t   sig;    /**< the release key's verdict on its .sig */
    work_t    *w;      /**< the scratch */
    bool       ok;     /**< prnb_take() took it */
    bool       held;   /**< the card was held */
    prnb_res_t res;    /**< its verdict */
    prnb_sum_t sum;    /**< what it wrote */
} job_t;

/** @brief The job, the frame's until `prnfetch` starts and after s_done. */
static job_t s_job;

/** @brief The row's view, the frame's own. */
static upd_prn_view_t s_view;
/** @brief A fetch runs: the hold to the card's end. */
static atomic_bool    s_busy;
/** @brief `prnfetch` finished. */
static atomic_bool    s_done;
/** @brief The printer folder's claim: taken whole by `prnfetch`'s card job
 *         and the folder read (panel_prnfetch_scan_begin()), shared by the
 *         driver's read and FILES (panel_prnfetch_share()). */
static prnb_claim_t   s_folder;
/** @brief The DEVICE job's number while it downloads. */
static uint32_t       s_gen;

/**
 * @brief The release the panel runs: the tag the bundle is fetched of.
 * @return the version this firmware was built as
 */
static fw_version_t release(void)
{
    return (fw_version_t){ RCBENCH_VERSION_MAJOR, RCBENCH_VERSION_MINOR,
                           RCBENCH_VERSION_PATCH,
                           RCBENCH_VERSION_RC };
}

bool panel_prnfetch_busy(void)
{
    return atomic_load(&s_busy);
}

/**
 * @brief A card file's full path in the printer folder.
 * @param name the file's name
 * @param out  takes the path
 * @param n    bytes of @p out
 */
static void path_of(const char *name, char *out, size_t n)
{
    storage_path(CARD_PRINTER_CONF, name, out, n);
}

/** @brief The longest path the folder's files take. */
#define PATH_MAX_B (sizeof(STORAGE_MOUNT_POINT) + sizeof(CARD_PRINTER_CONF) \
                    + PRNB_FILE_NAME_MAX + 2u)

/**
 * @brief prnb_io_t.card: what the card holds as @p name.
 * @param ctx the work_t, whose buffer takes the file's text
 * @param name "<id>.prn"
 * @param version receives the file's version for PRNB_CARD_VERSION
 * @return PRNB_CARD_NONE for no such file, PRNB_CARD_REFUSED for an empty
 *         file, one past PRN_FILE_MAX (8192 bytes) or one the reader refuses,
 *         PRNB_CARD_ERROR for a folder and a card that does not read
 */
static prnb_card_t io_card(void *ctx, const char *name, uint16_t *version)
{
    work_t *w = ctx;
    char path[PATH_MAX_B];
    path_of(name, path, sizeof(path));
    storage_stat_t st;
    const esp_err_t e = storage_stat(path, &st);
    if (e == ESP_ERR_NOT_FOUND) {
        return PRNB_CARD_NONE;
    }
    if (e != ESP_OK || st.is_dir) {
        return PRNB_CARD_ERROR;
    }
    if (st.size == 0u || st.size > PRN_FILE_MAX) {
        return PRNB_CARD_REFUSED;   /* the reader's E01 */
    }
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return PRNB_CARD_ERROR;
    }
    const size_t got = fread(w->card, 1u, (size_t)st.size, f);
    (void)fclose(f);
    if (got != (size_t)st.size) {
        return PRNB_CARD_ERROR;
    }
    return prnb_card_version(w->card, got, name, &w->spec, version);
}

/**
 * @brief prnb_io_t.write: @p n bytes as @p name, synced to the card.
 * @param ctx unused
 * @param name the file's name
 * @param d the bytes
 * @param n how many
 * @return true when every byte is on the card
 */
static bool io_write(void *ctx, const char *name, const uint8_t *d, size_t n)
{
    (void)ctx;
    char path[PATH_MAX_B];
    path_of(name, path, sizeof(path));
    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        return false;
    }
    bool ok = fwrite(d, 1u, n, f) == n;
    ok = (fflush(f) == 0) && ok;
    ok = (fsync(fileno(f)) == 0) && ok;
    ok = (fclose(f) == 0) && ok;
    return ok;
}

/**
 * @brief prnb_io_t.rename: FatFs's, which renames over no file; the bundle's
 *        writer moves the old file aside first (write_one()).
 * @param ctx unused
 * @param from the file's name
 * @param to its new name
 * @return true when it was renamed; false also while a file named @p to exists
 */
static bool io_rename(void *ctx, const char *from, const char *to)
{
    (void)ctx;
    char a[PATH_MAX_B], b[PATH_MAX_B];
    path_of(from, a, sizeof(a));
    path_of(to, b, sizeof(b));
    return rename(a, b) == 0;
}

/**
 * @brief prnb_io_t.remove: delete the file; none there is not an error.
 * @param ctx unused
 * @param name the file's name
 */
static void io_remove(void *ctx, const char *name)
{
    (void)ctx;
    char path[PATH_MAX_B];
    path_of(name, path, sizeof(path));
    (void)unlink(path);
}

/**
 * @brief The printer folder as prnb_io_t, with @p w as scratch.
 * @param w the scratch
 * @return the card's functions
 */
static prnb_io_t io_of(work_t *w)
{
    const prnb_io_t io = { .card = io_card, .write = io_write,
                           .rename = io_rename, .remove = io_remove,
                           .ctx = w };
    return io;
}

/** @brief The `.OLD` files of the printer folder a walk found. */
typedef struct {
    char     id[PRNB_FILES_MAX][PRN_ID_MAX + 1u]; /**< their ids */
    unsigned n;                                    /**< ids kept */
} olds_t;

/** @brief storage_walk()'s callback: one `<id>.OLD`.
 *  @param entry The entry.  @param ctx The olds_t. */
static void old_take(const storage_entry_t *entry, void *ctx)
{
    olds_t *o = ctx;
    if (!entry->is_dir && o->n < PRNB_FILES_MAX
        && prnb_old_id(entry->name, o->id[o->n], sizeof(o->id[0]))) {
        ++o->n;
    }
}

bool panel_prnfetch_scan_begin(atomic_bool *want)
{
    return prnb_scan_due(want, &s_folder);
}

void panel_prnfetch_scan_end(void)
{
    prnb_claim_give(&s_folder);
}

bool panel_prnfetch_share(const char *path, bool moves, bool *held)
{
    *held = false;
    if (!prnb_path_in_folder(CARD_PRINTER_CONF, path, moves)) {
        return true;
    }
    *held = prnb_claim_share(&s_folder);
    return *held;
}

void panel_prnfetch_unshare(void)
{
    prnb_claim_unshare(&s_folder);
}

void panel_prnfetch_recover(void)
{
    /* 384B of ids: static, off the reading task's stack. */
    static olds_t o;
    memset(&o, 0, sizeof(o));
    work_t *w = NULL;
    if (storage_walk(CARD_PRINTER_CONF, ".old", old_take, &o, NULL) <= 0
        || o.n == 0u
        || (w = heap_caps_malloc(sizeof(work_t), MALLOC_CAP_SPIRAM))
               == NULL) {
        return;
    }
    const prnb_io_t io = io_of(w);
    for (unsigned i = 0; i < o.n; ++i) {
        uint16_t v = 0u;
        const prnb_card_t c = prnb_recover(o.id[i], &io, &v);
        ESP_LOGI(TAG, "%s.OLD found: %s.prn is %d after the recovery",
                 o.id[i], o.id[i], (int)c);
    }
    heap_caps_free(w);
}

/**
 * @brief `prnfetch`: the bundle's checks and the card's writes, then gone.
 * @param arg unused
 */
static void prnfetch_task(void *arg)
{
    (void)arg;
    const prnb_io_t io = io_of(s_job.w);
    s_job.held = storage_hold();
    if (s_job.held) {
        if (card_make_dirs(CARD_PRINTER_CONF, panel_card_make_dir, NULL)
            == CARD_DIR_OK) {
            s_job.ok = prnb_take(s_job.buf, s_job.n, release(), s_job.sig,
                                 &s_job.w->spec, &io, &s_job.w->bl,
                                 &s_job.res, &s_job.sum);
        } else {
            s_job.held = false;
        }
        storage_release();
    }
    prnb_claim_give(&s_folder);
    atomic_store(&s_done, true);
    vTaskDelete(NULL);
}

/**
 * @brief The fetch ended without writing: the row's line, the band and the
 *        console.
 * @param code the code: Bnn or Dnn
 * @param why  the reason
 */
static void fail(const char *code, const char *why)
{
    s_view.phase = UPD_PRN_FAILED;
    snprintf(s_view.code, sizeof(s_view.code), "%s", code);
    snprintf(s_view.why, sizeof(s_view.why), "%s", why);
    char line[UI_ALERT_MAX];
    snprintf(line, sizeof(line), TR(UPD_PRN_BAND_FAILED), code, why);
    ui_router_set_notice(line);
    ESP_LOGW(TAG, "%s", line);
    atomic_store(&s_busy, false);
}

/**
 * @brief How a start or a download ended, in the words of UPDATES' own
 *        download (upd_result_text()).
 * @param f the job as it ended
 * @param out takes the text
 * @param n bytes of @p out
 */
static void download_text(const wa_fetch_t *f, char *out, size_t n)
{
    static upd_view_t v;   /* off the stack, as panel_devimg.c's */
    memset(&v, 0, sizeof(v));
    v.job = UPD_JOB_DOWNLOAD;
    v.phase = UPD_PH_ENDED;
    v.got = (upd_got_t)f->got;
    v.why = (upd_why_t)f->why;
    v.join = (wifi_join_t)f->join;
    v.rel = (upd_rel_t)f->rel;
    v.status = f->status;
    v.budget_s = f->budget_ms / 1000u;
    v.have_net = true;
    char second[96];
    upd_result_text(&v, out, n, second, sizeof(second));
}

/**
 * @brief The download failed: Dnn with the job's end.
 * @param f the job as it ended
 */
static void fail_download(const wa_fetch_t *f)
{
    char code[4], why[UI_ALERT_MAX];
    snprintf(code, sizeof(code), "D%02u", (unsigned)f->got % 100u);
    download_text(f, why, sizeof(why));
    fail(code, why);
}

/**
 * @brief The hold is complete: start the DEVICE job, or say why not on the
 *        band.
 * @param armed true while the bench is armed, which refuses the job
 */
static void request(bool armed)
{
    if (atomic_load(&s_busy)) {
        ui_router_set_notice(TR(UPD_PRN_WHY_RUNNING));
        return;
    }
    if (!s_wifi_ok) {
        /* wifi_access_init() failed: none of its calls may run. */
        ui_router_set_notice(TR(UPD_PRN_WHY_NO_WIFI));
        return;
    }
    if (panel_devimg_busy() || panel_devupd_busy()) {
        ui_router_set_notice(TR(UPD_PRN_WHY_BUSY));
        return;
    }
    if (!storage_mounted()) {
        ui_router_set_notice(TR(UPD_PRN_NO_CARD));
        return;
    }
    char name[PRNB_NAME_MAX];
    if (!prnb_asset_name(release(), name, sizeof(name))) {
        return;
    }
    const wa_got_t got = wifi_access_fetch_dev(PRNFETCH_ASSET, release(),
                                               name, PRNB_BYTES_MAX,
                                               upd_dev_gate(armed));
    wa_fetch_t f;
    wifi_access_fetch_get(&f);
    if (got != WA_GOT_NONE) {
        f.got = got;
        if (wa_fetch_busy(&f)) {
            f.why = WA_WHY_BUSY;
        }
        char why[UI_ALERT_MAX];
        download_text(&f, why, sizeof(why));
        ui_router_set_notice(why);
        return;
    }
    s_gen = f.gen;
    s_view.phase = UPD_PRN_FETCH;
    s_view.percent = 0u;
    atomic_store(&s_busy, true);
    ESP_LOGI(TAG, "%s: download, job %lu", name, (unsigned long)s_gen);
}

/** @brief The download under way, once a frame: its share and its end. */
static void fetch_service(void)
{
    wa_fetch_t f;
    wifi_access_fetch_get(&f);
    if (f.gen != s_gen || f.job != WA_JOB_DEVICE) {
        /* Another job replaced it: none starts while it runs, so it ended
         * unseen. */
        f.got = WA_GOT_ABORTED;
        f.why = WA_WHY_BUSY;
        fail_download(&f);
        return;
    }
    if (f.total > 0u) {
        s_view.percent = (uint8_t)((uint64_t)f.done * 100u / f.total);
    }
    if (wa_fetch_busy(&f)) {
        return;
    }
    if (f.got == WA_GOT_STAGED && !prnb_claim_take(&s_folder)) {
        /* The folder read or a share runs: the bundle waits in
         * wifi_access for the next frame. */
        return;
    }
    uint8_t *buf = NULL;
    uint32_t n = 0u;
    fw_sig_t sig = FW_SIG_NONE;
    if (f.got != WA_GOT_STAGED
        || !wifi_access_dev_take(s_gen, &buf, &n, &sig)) {
        if (f.got == WA_GOT_STAGED) {
            prnb_claim_give(&s_folder);
        }
        fail_download(&f);
        return;
    }
    memset(&s_job, 0, sizeof(s_job));
    s_job.buf = buf;
    s_job.n = n;
    s_job.sig = sig;
    s_job.w = heap_caps_malloc(sizeof(work_t), MALLOC_CAP_SPIRAM);
    atomic_store(&s_done, false);
    if (s_job.w == NULL
        || xTaskCreatePinnedToCore(prnfetch_task, "prnfetch", PRNFETCH_STACK,
                                   NULL, PRNFETCH_PRIO, NULL, PRNFETCH_CORE)
               != pdPASS) {
        heap_caps_free(s_job.w);
        heap_caps_free(buf);
        s_job.w = NULL;
        s_job.buf = NULL;
        prnb_claim_give(&s_folder);
        fail("D00", TR(UPD_FETCH_MEMORY));
        return;
    }
    s_view.phase = UPD_PRN_CHECK;
    ESP_LOGI(TAG, "%lu bytes, SHA-256 as SHA256SUMS, %s; checking",
             (unsigned long)n, fw_sig_str(sig));
}

/**
 * @brief The text of a refusal of prnb_take().
 * @param r   the verdict
 * @param out takes the text
 * @param n   bytes of @p out
 */
static void refusal_text(const prnb_res_t *r, char *out, size_t n)
{
    static const ui_text_id_t k_why[PRNB_E_COUNT_OF] = {
        [PRNB_E_SIZE] = TX_UPD_PRN_B01,    [PRNB_E_HEAD] = TX_UPD_PRN_B02,
        [PRNB_E_RELEASE] = TX_UPD_PRN_B03, [PRNB_E_INDEX] = TX_UPD_PRN_B04,
        [PRNB_E_COUNT] = TX_UPD_PRN_B05,   [PRNB_E_TWICE] = TX_UPD_PRN_B06,
        [PRNB_E_BEGIN] = TX_UPD_PRN_B07,   [PRNB_E_BLOCK] = TX_UPD_PRN_B08,
        [PRNB_E_HASH] = TX_UPD_PRN_B09,    [PRNB_E_FILE] = TX_UPD_PRN_B10,
        [PRNB_E_VERSION] = TX_UPD_PRN_B11, [PRNB_E_END] = TX_UPD_PRN_B12,
        [PRNB_E_UNSIGNED] = TX_UPD_PRN_B13, [PRNB_E_SIG] = TX_UPD_PRN_B14,
    };
    if (r->err == PRNB_E_FILE) {
        snprintf(out, n, TR(UPD_PRN_B10), r->id, (unsigned)r->perr.code,
                 (unsigned)r->perr.line);
        return;
    }
    const unsigned e = (unsigned)r->err < (unsigned)PRNB_E_COUNT_OF
                           ? (unsigned)r->err : 0u;
    snprintf(out, n, "%s", e != 0u ? ui_tr(k_why[e]) : "");
}

/** @brief `prnfetch`'s end: the result on the row and the band. */
static void job_service(void)
{
    if (!atomic_load(&s_done)) {
        return;
    }
    atomic_store(&s_done, false);
    heap_caps_free(s_job.buf);
    s_job.buf = NULL;
    if (!s_job.held) {
        heap_caps_free(s_job.w);
        s_job.w = NULL;
        fail("S01", TR(UPD_PRN_NO_CARD));
        return;
    }
    if (!s_job.ok) {
        char code[4], why[sizeof(s_view.why)];
        prnb_err_code(s_job.res.err, code);
        refusal_text(&s_job.res, why, sizeof(why));
        heap_caps_free(s_job.w);
        s_job.w = NULL;
        ESP_LOGW(TAG, "bundle refused at line %lu",
                 (unsigned long)s_job.res.line);
        fail(code, why);
        return;
    }
    int backup = -1;   /* the first file whose backup stands */
    for (unsigned i = 0; i < s_job.w->bl.n; ++i) {
        ESP_LOGI(TAG, "%s version %u: %u", s_job.w->bl.f[i].id,
                 (unsigned)s_job.w->bl.f[i].version,
                 (unsigned)s_job.sum.act[i]);
        if (s_job.sum.act[i] == PRNB_ACT_BACKUP && backup < 0) {
            backup = (int)i;
        }
    }
    char backup_line[UI_ALERT_MAX];
    backup_line[0] = '\0';
    if (backup >= 0) {
        const char *id = s_job.w->bl.f[backup].id;
        snprintf(backup_line, sizeof(backup_line), TR(UPD_PRN_BAND_BACKUP),
                 id, id);
        ESP_LOGW(TAG, "%s", backup_line);
    }
    heap_caps_free(s_job.w);
    s_job.w = NULL;
    s_view.phase = UPD_PRN_DONE;
    s_view.written = (uint8_t)s_job.sum.written;
    s_view.kept = (uint8_t)s_job.sum.kept;
    s_view.failed = (uint8_t)s_job.sum.failed;
    char rel[FW_VERSION_TEXT_MAX], line[UI_ALERT_MAX];
    snprintf(rel, sizeof(rel), "%s", RCBENCH_VERSION_STRING);
    snprintf(line, sizeof(line), TR(UPD_PRN_BAND_DONE), rel,
             (unsigned)s_job.sum.written, (unsigned)s_job.sum.kept,
             (unsigned)s_job.sum.failed);
    /* A backup left standing outranks the counts on the band. */
    if (backup_line[0] != '\0') {
        ui_router_set_notice(backup_line);
    } else if (prnb_sum_good(&s_job.sum)) {
        ui_router_set_success(line);
    } else {
        ui_router_set_notice(line);
    }
    ESP_LOGI(TAG, "%s", line);
    atomic_store(&s_busy, false);
    if (s_job.sum.written > 0u) {
        (void)panel_prnfiles_rescan();
    }
}

void prnfetch_service(bool armed)
{
    if (atomic_load(&s_busy)) {
        if (s_view.phase == UPD_PRN_FETCH) {
            fetch_service();
        } else {
            job_service();
        }
    }
    s_view.rel = release();
    s_view.other = panel_devimg_busy() || panel_devupd_busy()
                   || panel_c6_busy() || panel_cu_busy() || panel_fw_busy();
    s_view.no_wifi = !s_wifi_ok;
    upd_prn_set(&s_view);
    if (upd_prn_take()) {
        request(armed);
    }
}
