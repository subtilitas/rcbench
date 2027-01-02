/**
 * @file
 * @brief FORMAT CARD on the panel: its requests run on cardjob, one at a time
 *        under the card's job lock (panel_files_run()), and the facts its
 *        hold goes by.
 *
 * A count looks at the slot, then walks the card.  A format is the one caller
 * of storage_format(), which erases the card.  Its gate reads the bench again
 * from cardjob, immediately before the first write, and storage_format() has
 * refused by then if anything holds the card: a download the browser began
 * after the press ends the format with nothing written.
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_fmt.h"

#include <stdatomic.h>
#include <string.h>

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"

#include "card_fmt.h"
#include "panel_c6.h"
#include "panel_card.h"
#include "panel_devimg.h"
#include "panel_devupd.h"
#include "panel_files.h"
#include "panel_log.h"
#include "panel_log_run.h"
#include "panel_pair.h"
#include "panel_plane.h"
#include "panel_print.h"
#include "panel_prnfetch.h"
#include "panel_render.h"
#include "panel_rio_prog.h"
#include "panel_sbk.h"
#include "panel_services.h"
#include "panel_servo.h"
#include "panel_shot.h"
#include "panel_update.h"
#include "storage.h"
#include "storage_format.h"

/** @brief The log tag of the panel's lines. */
static const char *TAG = "rcbench";

/** @brief The request under way; the screen's. */
static card_fmt_req_t *s_req;
/** @brief The screen asked the count under way to end. */
static atomic_bool s_cancel;
/** @brief panel_update_busy() as the last frame of FORMAT CARD read it: that
 *         one is the render loop's to ask. */
static atomic_bool s_updating;
/** @brief The sectors written. */
static atomic_uint s_done;
/** @brief The sectors the format writes. */
static atomic_uint s_total;

/**
 * @brief What holds the bench now, and every card job but those of cardjob
 *        itself.  Any task.
 * @param b takes it; @c held stays as it is
 */
static void bench_busy(card_fmt_busy_t *b)
{
    b->armed = arm_live_or_coming() || atomic_load(&s_servo_testing)
               || !panel_pair_quiet();
    b->supply = supplies_live_or_coming();
    b->run = panel_run_open();
    b->programmer = atomic_load(&s_prog_open) || panel_rio_prog_held()
                    || panel_prog_card_busy();
    b->update = atomic_load(&s_updating) || panel_cu_busy() || panel_c6_busy()
                || panel_devupd_busy() || panel_devimg_busy()
                || panel_prnfetch_busy();
    b->job = panel_shot_busy() || panel_sbk_busy() || panel_plane_busy()
             || panel_print_busy() || panel_servo_new_busy()
             || log_fault_busy();
}

/**
 * @brief storage_format()'s gate, asked by cardjob before the first write.
 * @param ctx unused
 * @return true while nothing but this format runs
 */
static bool go(void *ctx)
{
    (void)ctx;
    card_fmt_busy_t b;
    memset(&b, 0, sizeof(b));
    bench_busy(&b);
    return card_fmt_why(CARD_STATE_MOUNTED, 1u, &b) == CARD_FMT_WHY_NONE;
}

/**
 * @brief storage_format()'s progress.
 * @param done  the sectors written
 * @param total the sectors it writes
 * @param ctx   unused
 */
static void progress(uint32_t done, uint32_t total, void *ctx)
{
    (void)ctx;
    atomic_store(&s_total, total);
    atomic_store(&s_done, done);
}

/** @brief cardjob's buffer for this job. */
typedef struct {
    uint8_t *chunk;  /**< internal and DMA-capable (direct memory access) */
    size_t   size;   /**< its bytes */
} job_t;

/**
 * @brief card_fmt_fn: storage_format() for the request.
 * @param req the request; takes the new format and size
 * @param ctx the job_t with the buffer the format writes from
 * @return how it ended
 */
static card_fmt_code_t format(card_fmt_req_t *req, void *ctx)
{
    const job_t *j = ctx;
    const storage_fmt_req_t r = { .key = req->key, .work = j->chunk,
                                  .work_size = j->size, .go = go,
                                  .progress = progress };
    storage_fmt_info_t info;
    const card_fmt_code_t code = storage_format(&r, &info);
    req->fs_type = info.fs_type;
    req->sectors = info.sectors;
    return code;
}

/**
 * @brief card_fmt_count()'s stop.
 * @param ctx unused
 * @return true once the screen was left
 */
static bool stop(void *ctx)
{
    (void)ctx;
    return atomic_load(&s_cancel);
}

/**
 * @brief The count: the slot looked at, then the card walked.  A count that
 *        was not finished says so (@c partial).
 * @param req the request; takes the answer
 */
static void count(card_fmt_req_t *req)
{
    (void)storage_check();
    /* The mount first: a card put in between the two reads is another mount
     * on the next frame, and the screen counts again. */
    req->mount = storage_mount_count();
    req->key = storage_card_key();
    if (!storage_mounted()) {
        return;
    }
    char *work = heap_caps_malloc(CARD_FMT_WORK, MALLOC_CAP_SPIRAM);
    const fm_err_t err = (work == NULL)
        ? FM_ERR_ARG
        : card_fmt_count(panel_files_card(), req->mount, &req->count, work,
                         CARD_FMT_WORK, stop, NULL);
    heap_caps_free(work);
    req->count.partial = req->count.partial || err != FM_OK;
}

/**
 * @brief The request, on cardjob, under the card's job lock.
 * @param chunk cardjob's buffer
 * @param size  its bytes
 * @param ctx   the request
 */
static void run(uint8_t *chunk, size_t size, void *ctx)
{
    card_fmt_req_t *req = ctx;
    const int64_t t0 = esp_timer_get_time();
    if (req->ask == CARD_FMT_COUNT) {
        count(req);
        ESP_LOGI(TAG, "format: %lu files counted in %lldms",
                 (unsigned long)req->count.files,
                 (long long)((esp_timer_get_time() - t0) / 1000));
        return;
    }
    job_t j = { chunk, size };
    card_fmt_run(panel_files_card(), req, format, &j);
    ESP_LOGI(TAG, "format: code %u after %lldms", (unsigned)req->code,
             (long long)((esp_timer_get_time() - t0) / 1000));
}

/**
 * @brief fmt_io_t submit().
 * @param req the request
 * @param ctx unused
 * @return false while cardjob has another request, or without the task
 */
static bool fio_submit(card_fmt_req_t *req, void *ctx)
{
    (void)ctx;
    atomic_store(&s_cancel, false);
    atomic_store(&s_done, 0u);
    atomic_store(&s_total, 0u);
    if (!panel_files_run(run, req)) {
        return false;
    }
    s_req = req;
    return true;
}

/**
 * @brief fmt_io_t idle().
 * @param ctx unused
 * @return true with the request answered
 */
static bool fio_idle(void *ctx)
{
    if (s_req != NULL && k_files_io.idle(ctx)) {
        s_req = NULL;
    }
    return s_req == NULL;
}

/**
 * @brief fmt_io_t progress().
 * @param done  takes the sectors written
 * @param total takes the sectors to write
 * @param ctx   unused
 */
static void fio_progress(uint32_t *done, uint32_t *total, void *ctx)
{
    (void)ctx;
    *done = atomic_load(&s_done);
    *total = atomic_load(&s_total);
}

/**
 * @brief fmt_io_t cancel(): a count ends; a format does not.
 * @param ctx unused
 */
static void fio_cancel(void *ctx)
{
    (void)ctx;
    atomic_store(&s_cancel, true);
}

/**
 * @brief fmt_io_t now().
 * @param out takes the slot and the bench
 * @param ctx unused
 */
static void fio_now(fmt_now_t *out, void *ctx)
{
    (void)ctx;
    out->state = storage_card_state();
    out->key = storage_card_key();
    out->mount = storage_mount_count();
    out->sectors = storage_card_sectors();
    out->fs_type = storage_fs_type();
    storage_card_name(out->name, sizeof(out->name));
    atomic_store(&s_updating, panel_update_busy());
    bench_busy(&out->busy);
    out->busy.job = out->busy.job || panel_files_busy();
    out->busy.held = storage_held();
}

const fmt_io_t k_fmt_io = {
    .submit = fio_submit, .idle = fio_idle, .progress = fio_progress,
    .cancel = fio_cancel, .now = fio_now, .ctx = NULL,
};
