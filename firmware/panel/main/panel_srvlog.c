/**
 * @file panel_srvlog.c
 * @brief The servo node's log on the panel's card (panel_srvlog.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_srvlog.h"

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>          /* fsync() */

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "card_tree.h"
#include "log_name.h"
#include "log_take.h"
#include "panel.h"
#include "panel_log.h"
#include "srv_log.h"
#include "srvn_screen.h"
#include "storage.h"
#include "ui_text.h"

static const char *TAG = "srvlog";  /**< ESP-IDF log tag. */

/** @brief Rows after which the file is committed: 1s at 20 rows a second. */
#define SRVLOG_FLUSH_ROWS 20u
/** @brief A file whose rows have stopped is committed after this, ms. */
#define SRVLOG_QUIET_MS 1000u

static QueueHandle_t s_q;     /**< frame task -> logger, one row each */
static atomic_uint   s_level; /**< the log's level, srv_log_level() */
/** @brief Guards s_word. */
static portMUX_TYPE  s_mux = portMUX_INITIALIZER_UNLOCKED;
/** @brief The logger's last word, for the screen.  Under s_mux. */
static srv_log_card_t s_word;

/* The logger task's own, from here down. */
static FILE          *s_fp;      /**< the open file, NULL none */
static uint32_t       s_id;      /**< the log whose rows are taken, 0 none */
static bool           s_failed;  /**< a write of this file failed */
static unsigned       s_pending; /**< rows since the last commit */
static uint32_t       s_last_ms; /**< the last row's write */
static srv_log_card_t s_mine;    /**< the word as this task keeps it */
static char           s_line[SRV_LOG_LINE_MAX]; /**< a row as it is built */

/**
 * @brief srv_log_io_t's post: the frame task's row into the queue.
 * @param ctx unused
 * @param r the row, copied
 * @return true when it was queued; false for a full queue
 */
static bool post(void *ctx, const srv_log_req_t *r)
{
    (void)ctx;
    return s_q != NULL && xQueueSend(s_q, r, 0) == pdTRUE;
}

/**
 * @brief The screen's read of the logger's word.
 * @param ctx unused
 * @param out receives the logger's word on the log and its file
 */
static void card(void *ctx, srv_log_card_t *out)
{
    (void)ctx;
    taskENTER_CRITICAL(&s_mux);
    *out = s_word;
    taskEXIT_CRITICAL(&s_mux);
}

/** @brief The logger's word, handed to the screen. */
static void publish(void)
{
    taskENTER_CRITICAL(&s_mux);
    s_word = s_mine;
    taskEXIT_CRITICAL(&s_mux);
}

/**
 * @brief srv_log_io_t's level: stored before the log's first row is posted, so
 *        the logger never closes a file its rows still open.
 * @param ctx unused
 * @param id the log's number (srv_log_level())
 */
static void level(void *ctx, uint32_t id)
{
    (void)ctx;
    atomic_store(&s_level, id);
}

/** @brief The rows' sink the screen posts to. */
static const srv_log_io_t k_io = { post, level, NULL };

void panel_srvlog_start(void)
{
    s_q = xQueueCreate(SRVLOG_Q_LEN, sizeof(srv_log_req_t));
    if (s_q == NULL) {
        ESP_LOGE(TAG, "queue not created; no servo node log");
        return;
    }
    srvn_screen_set_log_io(&k_io, card, NULL);
}

/**
 * @brief Commit the rows written: fsync() writes the FAT length.
 * @return true when the rows are on the card
 */
static bool commit(void)
{
    return fflush(s_fp) == 0 && fsync(fileno(s_fp)) == 0;
}

/** @brief A write failed: the file is short; a card fault, said once. */
static void fail(void)
{
    s_failed = true;
    s_mine.st = (uint8_t)SRV_LOG_CARD_FAILED;
    publish();
    ESP_LOGW(TAG, "the servo node log is short: a write failed after %u rows",
             (unsigned)s_mine.rows);
    atomic_fetch_add(&s_card_faults, 1u);
    control_alert(TR(ALERT_CARD_ROWS_PAST));
    if (storage_check() != CARD_STATE_MOUNTED) {
        /* The card is gone: let the volume go now. */
        (void)storage_fclose(s_fp);
        s_fp = NULL;
        log_srv_closed();
    }
}

/**
 * @brief A new log's first row: its file taken and its header written.
 * @param r The row.
 */
static void open_for(const srv_log_req_t *r)
{
    memset(&s_mine, 0, sizeof(s_mine));
    s_mine.id = r->id;
    s_id = r->id;
    s_failed = false;
    s_pending = 0u;
    int number = -1;
    char dir[CARD_DIR_MAX];
    unsigned mount = 0u;
    const log_take_t t = log_take_srv(r->user != 0u, &s_fp, &number, dir, &mount);
    if (t != LOG_TAKE_OK) {
        s_fp = NULL;
        s_mine.st = (uint8_t)(t == LOG_TAKE_NO_CARD ? SRV_LOG_CARD_NO_CARD
                              : t == LOG_TAKE_FULL  ? SRV_LOG_CARD_FULL
                                                    : SRV_LOG_CARD_NO_FILE);
        publish();
        return;
    }
    log_name_build(s_mine.name, sizeof(s_mine.name), LOG_PREFIX_RSRV, number, false);
    memcpy(s_mine.dir, dir, sizeof(s_mine.dir));
    s_mine.mount = mount;
    s_mine.st = (uint8_t)SRV_LOG_CARD_OPEN;
    ESP_LOGI(TAG, "servo node log %s/%s", dir, s_mine.name);
    const size_t n = srv_log_header(s_line, sizeof(s_line));
    if (n == 0u || fwrite(s_line, 1, n, s_fp) != n) {
        fail();
        return;
    }
    publish();
}

/** @brief The open log ends: its file closed, its mark cleared. */
static void close_open(void)
{
    s_id = 0u;
    if (s_fp == NULL) {
        return;
    }
    if (storage_fclose(s_fp) != 0) {
        if (!s_failed) {
            atomic_fetch_add(&s_card_faults, 1u);
            control_alert(TR(ALERT_CARD_LAST_WRITE));
        }
        s_mine.st = (uint8_t)SRV_LOG_CARD_FAILED;
    } else if (!s_failed) {
        s_mine.st = (uint8_t)SRV_LOG_CARD_CLOSED;
        ESP_LOGI(TAG, "%u rows written", (unsigned)s_mine.rows);
    }
    s_fp = NULL;
    log_srv_closed();
    publish();
}

/**
 * @brief One row into the open file.
 * @param r The row.
 */
static void write_row(const srv_log_req_t *r)
{
    const size_t n = srv_log_row(&r->win, r->t_ms, s_line, sizeof(s_line));
    if (n == 0u || fwrite(s_line, 1, n, s_fp) != n) {
        fail();
        return;
    }
    ++s_mine.rows;
    ++s_pending;
    s_last_ms = now_ms();
    if (s_pending >= SRVLOG_FLUSH_ROWS) {
        if (!commit()) {
            fail();
            return;
        }
        s_pending = 0u;
        publish();
    }
}

void panel_srvlog_card_serve(void)
{
    if (s_q == NULL) {
        return;
    }
    srv_log_req_t r;
    while (xQueueReceive(s_q, &r, 0) == pdTRUE) {
        if (r.id != s_id) {
            close_open();
            open_for(&r);
        }
        if (s_fp != NULL && !s_failed) {
            write_row(&r);
        }
    }
    if (s_fp != NULL && !s_failed && s_pending > 0u
        && (uint32_t)(now_ms() - s_last_ms) >= SRVLOG_QUIET_MS) {
        if (commit()) {
            s_pending = 0u;
            publish();
        } else {
            fail();
        }
    }
    /* The end, once the rows in front of it are written. */
    if (s_id != 0u && atomic_load(&s_level) != s_id
        && uxQueueMessagesWaiting(s_q) == 0u) {
        close_open();
    }
}
