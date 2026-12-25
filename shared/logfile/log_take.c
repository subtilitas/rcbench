/**
 * @file
 * @brief Taking a run's number in a folder of the card.
 *
 * SPDX-License-Identifier: MIT
 */

#include "log_take.h"

#include "servo_name.h"
#include "servo_take.h"

#include <errno.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

/** @brief log_series_forget_all()'s count: written by any task, read by
 *         the one that takes. */
static atomic_uint s_edits;

void log_series_init(log_series_set_t *set)
{
    if (set != NULL) {
        memset(set, 0, sizeof(*set));
    }
}

void log_series_forget_all(void)
{
    atomic_fetch_add(&s_edits, 1u);
}

unsigned log_series_edits(void)
{
    return atomic_load(&s_edits);
}

/**
 * @brief Whether @p a and @p b name one folder: FAT compares without case.
 *
 * @param a  The first path; NULL counts as "".
 * @param b  The second path; NULL counts as "".
 * @return true when the paths are equal without regard to case.
 */
static bool same_dir(const char *a, const char *b)
{
    return log_name_case_cmp((a != NULL) ? a : "", (b != NULL) ? b : "")
           == 0;
}

bool log_series_follow(log_series_set_t *set, char *took, const char *want)
{
    if (set == NULL || took == NULL || want == NULL
        || strlen(want) >= CARD_DIR_MAX || same_dir(took, want)) {
        return false;
    }
    memcpy(took, want, strlen(want) + 1u);
    log_series_init(set);
    return true;
}

log_series_t *log_series_of(log_series_set_t *set, const char *dir)
{
    if (set == NULL || dir == NULL || strlen(dir) >= CARD_DIR_MAX) {
        return NULL;
    }
    log_series_t *free_slot = NULL;
    for (int i = 0; i < LOG_SERIES_SLOTS; ++i) {
        log_series_t *sl = &set->slot[i];
        if (sl->numbered || sl->dir[0] != '\0') {
            if (same_dir(sl->dir, dir)) {
                return sl;
            }
        } else if (free_slot == NULL) {
            free_slot = sl;
        }
    }
    if (free_slot == NULL) {
        /* A third folder: one series is given up, and walked again when
         * its folder is next written. */
        free_slot = &set->slot[set->evict % LOG_SERIES_SLOTS];
        set->evict = (set->evict + 1u) % LOG_SERIES_SLOTS;
    }
    memset(free_slot, 0, sizeof(*free_slot));
    snprintf(free_slot->dir, sizeof(free_slot->dir), "%s", dir);
    return free_slot;
}

/**
 * @brief The highest number a walk sees, under any prefix, a folder's name too:
 *        a folder called MOTOR003.CSV takes that number as a file does, because
 *        no file of that name can be created beside it.
 *
 * @param name  An entry name.
 * @param ctx   Pointer to the highest number so far, an int.
 */
static void take_highest(const char *name, void *ctx)
{
    int *highest = (int *)ctx;
    const int n = log_name_number(name);
    if (n > *highest) {
        *highest = n;
    }
}

/**
 * @brief One level of the folder, through the caller's make_dir().
 *
 * A card_make_fn, so its context stays a plain pointer.
 *
 * @param ctx    The log_take_io_t the caller passed.
 * @param level  The folder path to make.
 * @return CARD_DIR_OK when the folder is there, else CARD_DIR_FAILED.
 */
// cppcheck-suppress constParameterCallback
static card_dir_t take_level(void *ctx, const char *level)
{
    const log_take_io_t *io = (const log_take_io_t *)ctx;
    return io->make_dir(io->ctx, level) ? CARD_DIR_OK : CARD_DIR_FAILED;
}

log_name_there_t log_name_there_of(int rc, int err)
{
    if (rc == 0) {
        return LOG_NAME_THERE;
    }
    return (err == ENOENT) ? LOG_NAME_FREE : LOG_NAME_UNREAD;
}

log_name_there_t log_take_look(const log_take_io_t *io, const char *dir,
                               const char *name)
{
    const log_name_there_t t = io->exists(io->ctx, dir, name);
    if (t != LOG_NAME_UNREAD) {
        return t;
    }
    io->pause(io->ctx, LOG_TAKE_LOOK_WAIT_MS);
    return io->exists(io->ctx, dir, name);
}

/**
 * @brief Whether one of number @p n's LOG_NAME_FORMS names is in @p dir.
 *
 * @param io   The card functions.
 * @param dir  The folder path.
 * @param n    The run number.
 * @return LOG_NAME_FREE when none is; else the first other answer.
 */
static log_name_there_t number_there(const log_take_io_t *io, const char *dir, int n)
{
    for (int form = 0; form < LOG_NAME_FORMS; ++form) {
        char name[LOG_RUN_NAME_MAX];
        log_name_form(name, sizeof(name), n, form);
        const log_name_there_t t = log_take_look(io, dir, name);
        if (t != LOG_NAME_FREE) {
            return t;
        }
    }
    return LOG_NAME_FREE;
}

log_take_t log_take(log_series_set_t *set, const log_take_io_t *io,
                    const char *dir, log_prefix_t prefix, bool report,
                    int *number)
{
    if (number != NULL) {
        *number = -1;
    }
    if (set == NULL || io == NULL || dir == NULL || number == NULL
        || io->mounted == NULL || io->make_dir == NULL || io->walk == NULL
        || io->exists == NULL || io->pause == NULL || io->create == NULL
        || (int)prefix < 0 || (int)prefix >= LOG_PREFIX_WRITTEN
        || strlen(dir) >= CARD_DIR_MAX) {
        return LOG_TAKE_ARG;
    }
    if (!io->mounted(io->ctx)) {
        return LOG_TAKE_NO_CARD;
    }
    if (card_make_dirs(dir, take_level, (void *)io) != CARD_DIR_OK) {
        return LOG_TAKE_NO_FOLDER;
    }
    const unsigned edits = log_series_edits();
    if (edits != set->edits) {
        /* Another hand changed the card's files since the last take. */
        log_series_init(set);
        set->edits = edits;
    }
    log_series_t *sr = log_series_of(set, dir);
    if (sr == NULL) {
        return LOG_TAKE_ARG;
    }
    /*
     * Above every number the folder carries, not in the first gap: a run
     * written into a gap is the newest run wearing an old number, and a
     * full list would rank it last and hide it.  A folder that does not
     * read is a run not recorded, rather than one numbered from 1.
     */
    if (!sr->numbered) {
        int highest = LOG_RUN_FIRST - 1;
        if (!io->walk(io->ctx, dir, take_highest, &highest)) {
            return LOG_TAKE_UNREADABLE;
        }
        sr->next = log_name_next(highest);
        sr->numbered = true;
    }
    unsigned refused = 0u;
    unsigned unread = 0u;
    for (int i = sr->next; i <= LOG_RUN_LAST; ++i) {
        const log_name_there_t t = number_there(io, dir, i);
        if (t == LOG_NAME_UNREAD && ++unread >= LOG_TAKE_UNREAD_TRIES) {
            sr->numbered = false;
            return LOG_TAKE_UNREADABLE;
        }
        if (t != LOG_NAME_FREE) {
            continue;
        }
        char name[LOG_RUN_NAME_MAX];
        log_name_build(name, sizeof(name), prefix, i, report);
        if (io->create(io->ctx, dir, name, i)) {
            sr->next = i + 1;
            *number = i;
            return LOG_TAKE_OK;
        }
        if (++refused >= LOG_TAKE_TRIES) {
            break;      /* the volume, not this name */
        }
    }
    /* Walked again next time: a file deleted in between frees a number. */
    sr->numbered = false;
    return LOG_TAKE_FULL;
}

bool log_marks_busy(const log_marks_t *marks, const char *dir,
                    const char *name)
{
    if (marks == NULL || name == NULL) {
        return false;
    }
    const bool run_here = marks->run_dir != NULL
                          && same_dir(marks->run_dir, dir);
    const bool test_here = marks->test_dir != NULL
                           && same_dir(marks->test_dir, dir);
    if (servo_dir_parse(dir, NULL, 0u)) {
        /* A servo's folder: a run and its report share one mark. */
        servo_kind_t k = SERVO_KIND_COUNT;
        const int n = servo_run_parse(name, &k, NULL);
        const unsigned v = servo_run_mark(k, n);
        return v != 0u
               && ((run_here && v == marks->run)
                   || (test_here && (v == marks->test || v == marks->txt)));
    }
    if (marks->srv != 0u && same_dir(marks->srv_dir, dir)
        && log_name_busy(name, marks->srv, 0u, 0u)) {
        return true;    /* the servo node's log, a series of its folder */
    }
    return log_name_busy(name, run_here ? marks->run : 0u,
                         test_here ? marks->test : 0u,
                         test_here ? marks->txt : 0u);
}
