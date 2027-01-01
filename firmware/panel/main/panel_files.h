/**
 * @file
 * @brief panel_files.c: FILES' and the Wi-Fi page's way to the card.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "files_screen.h"
#include "fm_io.h"
#include "fm_rules.h"
#include "log_take.h"

/**
 * @brief FILES' way to the card: its requests run on the task cardjob.
 *
 * Constant.
 */
extern const files_io_t k_files_io;

/**
 * @brief A job of another screen on cardjob, under the card's job lock.
 * @param chunk cardjob's buffer, internal and DMA-capable (direct memory
 *              access)
 * @param size  its bytes, FM_CHUNK
 * @param ctx   the caller's context
 */
typedef void (*panel_files_job_t)(uint8_t *chunk, size_t size, void *ctx);

/**
 * @brief Run @p job on cardjob; k_files_io's idle() says when it has ended.
 *        Render task.
 * @param job the job
 * @param ctx handed to it
 * @return false with a request of FILES or another job under way, or
 *         without the task
 */
bool panel_files_run(panel_files_job_t job, void *ctx);

/**
 * @brief The card as FILES' core sees it (fm_io.h), for the Wi-Fi page's
 *        file API, which calls it from the page server's task.
 * @return the card's table of functions
 */
const fm_io_t *panel_files_card(void);

/**
 * @brief Make the card's job lock, which FILES' task and the Wi-Fi page's
 *        writes share; once at start-up, again from FILES' first request
 *        if it failed then.
 * @return false with no RAM for it: FILES does not start, the page's
 *         writes answer PANEL_BUSY
 */
bool panel_files_lock_init(void);

/**
 * @brief Take the card's job lock for one write of the Wi-Fi page.
 * @param wait_ms  how long to wait for a FILES job to end, ms
 * @return false when FILES held it that long, or no lock was made
 */
bool panel_files_lock(uint32_t wait_ms);

/**
 * @brief Whether a card job runs: a FILES request handed to cardjob and not
 *        answered, or the job lock held (cardjob, a write of the Wi-Fi
 *        page, a logic analyser save).  Any task.
 * @return true while one does
 */
bool panel_files_busy(void);

/**
 * @brief Give the card's job lock back after panel_files_lock().
 * @param wrote  the write changed the card: the logs' numbering is read
 *               again at the next run
 */
void panel_files_unlock(bool wrote);

/**
 * @brief The bench now: ARMED or an arm asked, the IOmcu link and the
 *        logger's open files, into a task's own marks.
 * @param out       takes the bench
 * @param marks     takes the open files; outlives the bench's use
 * @param run_dir   takes their run's folder, CARD_RUN_DIR_MAX bytes
 * @param test_dir  takes their test's folder, CARD_RUN_DIR_MAX bytes
 */
void panel_files_bench(fm_bench_t *out, log_marks_t *marks, char *run_dir,
                       char *test_dir);

/**
 * @brief The bench for the page server's task: ARMED, the IOmcu link and
 *        the logger's open files now, into marks of that task's own.
 * @param out  takes the bench
 * @param ctx  unused
 */
void panel_files_web_bench(fm_bench_t *out, void *ctx);

/**
 * @brief Give the Wi-Fi page's file manager the words, the span cap and
 *        the colours the text viewer classes and draws a line with
 *        (wifi_access_set_hl()), once at start-up.
 */
void panel_files_web_hl(void);
