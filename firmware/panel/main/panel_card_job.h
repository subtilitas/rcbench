/**
 * @file panel_card_job.h
 * @brief panel_card_job.c: a programmer's request to the card, handed from the
 *        render loop to the logger task and back, and the card functions its
 *        files are reached through.
 *
 * A programmer has a card_job_t for each thing it asks of the card, with its
 * folder in it, and the request and the answer beside it.  One request at a
 * time:
 *
 * 1. The render loop, with card_job_idle(): fills the request, then
 *    card_job_send().
 * 2. The logger task: card_job_begin(), runs the request, writes the answer,
 *    card_job_end().  No card call blocks the render loop.
 * 3. The render loop: card_job_answered() is true once, the answer is read.
 *
 * The two counts hand the request and the answer over: each is raised after
 * what it hands over is written.
 *
 * The servo files go through servo_store_io_t with the job as its context
 * (CARD_JOB_IO()).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "card_tree.h"
#include "servo_store.h"

/** @brief Room for a job's folder and its terminator: the longest one,
 *         BENCH/HITEC/CONF. */
#define CARD_JOB_DIR_MAX sizeof(CARD_HITEC_CONF)

/** @brief One hand-over between the render loop and the logger task. */
typedef struct {
    const char *dir;       /**< the programmer's folder, CARD_*_CONF; under
                                CARD_JOB_DIR_MAX characters                */
    atomic_uint sent;      /**< requests handed over; the render loop's    */
    atomic_uint answered;  /**< requests answered; the logger task's       */
    unsigned    mount;     /**< the mount the request is for: written
                                before sent is raised                      */
    bool        out;       /**< a request whose answer the render loop has
                                not taken; the render loop's               */
    bool        held;      /**< the logger task holds that volume; its own */
} card_job_t;

/**
 * @brief Whether the next request can be filled in.  Render loop only.
 * @param job The job.
 * @return false while one is out.
 */
bool card_job_idle(const card_job_t *job);

/**
 * @brief Hand the request over, filled in before.  Render loop only.
 * @param job   The job, idle.
 * @param mount The mount it is for (storage_mount_count()): it runs on that
 *              volume or finds no card.
 */
void card_job_send(card_job_t *job, unsigned mount);

/**
 * @brief Whether the answer is there: true once for a request.  Render loop
 *        only.
 * @param job The job.
 * @return true when the answer is to be read now.
 */
bool card_job_answered(card_job_t *job);

/**
 * @brief Whether a request is handed over and not answered.  Any task.
 * @param job The job.
 * @return true while one is.
 */
bool card_job_busy(const card_job_t *job);

/**
 * @brief Take the request that waits and hold the volume it is for until
 *        card_job_end().  Logger task only.
 *
 * A card mounted in that one's place since holds other files under the same
 * names: the volume is not held then, and the request finds no card.
 *
 * @param job The job.
 * @return false when none waits: no card_job_end().
 */
bool card_job_begin(card_job_t *job);

/**
 * @brief Let the volume go and hand the answer over, written before.  Logger
 *        task only.
 * @param job The job card_job_begin() took.
 */
void card_job_end(card_job_t *job);

/**
 * @brief Replace a text in the job's folder: written to @p name_new, then
 *        renamed to @p name.  Between card_job_begin() and card_job_end().
 *
 * What the card or the supply ends leaves one of the two whole.  FAT has no
 * rename over a file, so the old one is removed between the two.
 *
 * @param job      The job.
 * @param name_new The name while it is written.
 * @param name     Its name.
 * @param text     The bytes.
 * @param len      Their count.
 * @return Whether the card took it whole; false without the volume.
 */
bool card_job_replace(const card_job_t *job, const char *name_new,
                      const char *name, const char *text, size_t len);

/**
 * @brief The full path of a name in the job's folder.
 * @param job      The job.
 * @param name     The name; "" for the folder itself.
 * @param out      Receives the path.
 * @param out_size Bytes at @p out.
 */
void card_job_path(const card_job_t *job, const char *name, char *out,
                   size_t out_size);

/**
 * @brief A text file, terminated.  The caller holds the volume.
 * @param path The file (card_job_path()).
 * @param buf  Receives up to @p cap - 1 bytes and a 0.
 * @param cap  Bytes at @p buf.
 * @param len  Receives the count; 0 for a file that does not read.
 * @return false for no file, with @p len untouched.
 */
bool card_job_read_text(const char *path, char *buf, size_t cap, size_t *len);

/** @brief servo_store_io_t.mounted.  @param ctx The job.  @return Whether the
 *         logger task holds the request's volume. */
bool card_job_mounted(void *ctx);

/**
 * @brief servo_store_io_t.walk over the folder's ".txt" files.
 * @param ctx       The job.
 * @param visit     Receives each entry.
 * @param visit_ctx Passed to @p visit.
 * @return false when the folder does not read to its end.
 */
bool card_job_walk(void *ctx, servo_store_visit_fn visit, void *visit_ctx);

/**
 * @brief servo_store_io_t.size.
 * @param ctx  The job.
 * @param name The file.
 * @return Its bytes; -1 for no such file, for a folder and for a file past
 *         INT32_MAX bytes.
 */
int32_t card_job_size(void *ctx, const char *name);

/**
 * @brief servo_store_io_t.read.
 * @param ctx  The job.
 * @param name The file.
 * @param buf  Receives up to @p cap bytes, not terminated.
 * @param cap  Bytes at @p buf.
 * @return The count; -1 for a file that does not open or does not read.
 */
int32_t card_job_read(void *ctx, const char *name, char *buf, size_t cap);

/**
 * @brief servo_store_io_t.create: the folder made where it is missing, the
 *        file created new, written, committed and closed; removed again after
 *        a failed step.
 * @param ctx  The job.
 * @param name The file.
 * @param data Its bytes.
 * @param len  Their count.
 * @return servo_store_io_result_t.
 */
servo_store_io_result_t card_job_create(void *ctx, const char *name,
                                        const char *data, size_t len);

/**
 * @brief servo_store_io_t.remove, for a programmer that removes files.
 * @param ctx  The job.
 * @param name The file.
 * @return SERVO_STORE_IO_OK, SERVO_STORE_IO_DENIED for a card that takes no
 *         change, else SERVO_STORE_IO_ERROR.
 */
servo_store_io_result_t card_job_remove(void *ctx, const char *name);

/** @brief The card functions of a servo_store_io_t whose files go through
 *         the job @p job, a card_job_t; its stem stands beside them, and
 *         card_job_remove() where the programmer removes files. */
#define CARD_JOB_IO(job)                                                    \
    .ctx = &(job), .mounted = card_job_mounted, .walk = card_job_walk,      \
    .size = card_job_size, .read = card_job_read, .create = card_job_create
