/**
 * @file
 * @brief Taking a run's number in a folder of the card, and which open file
 *        keeps a listed name out of reach.
 *
 * The logger writes each run under a number from its folder's series
 * (log_name.h): one above the highest number the folder holds, under any
 * prefix, read by one directory walk the first time the folder is written
 * and remembered after that.  Before a number is taken its 14 names
 * (LOG_NAME_FORMS) are probed, so a file written since the walk is stepped
 * over and not overwritten.  A number with a name the card does not look
 * up, asked twice (log_take_look()), counts as taken; after LOG_TAKE_UNREAD_TRIES of them the take ends.
 *
 * The folder is made on the way, one level at a time: "BENCH", then
 * "BENCH/LOGS".  A level that is there already is not an error; a level
 * whose name a file holds is, and so is a card that takes no new folder.
 *
 * A failed take forgets the folder's number, so the next take walks the
 * folder again: the operator's answer to a full folder is to delete a file,
 * and that deletion counts from the next run on.
 *
 * The card is reached through log_take_io_t, functions the caller
 * supplies, so the rules run on a host without a card.  Pure C, no ESP-IDF
 * (Espressif Internet-of-Things Development Framework).
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "card_tree.h"
#include "log_name.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief How many free numbers a failing create is given before the folder is
 *        called full.
 *
 * The walk has put the number above every one the folder holds, so a refused
 * create is the volume answering and not a name.
 */
#define LOG_TAKE_TRIES 3u

/**
 * @brief How many numbers whose names the card does not look up a take steps
 *        over before it ends as LOG_TAKE_UNREADABLE.
 *
 * One read error costs a number and not the run; a card that reads nothing
 * ends the take after this many look-ups rather than 999 numbers of them.
 */
#define LOG_TAKE_UNREAD_TRIES 3u

/**
 * @brief The wait before a name the card did not look up is looked up once
 *        more, ms.  Errors of one cause can fall within a few milliseconds.
 */
#define LOG_TAKE_LOOK_WAIT_MS 100u

/** @brief What the card says of a name. */
typedef enum {
    LOG_NAME_FREE = 0,  /**< nothing has the name                       */
    LOG_NAME_THERE,     /**< a file or a folder has it                  */
    LOG_NAME_UNREAD,    /**< the card does not say: never written over  */
} log_name_there_t;

/**
 * @brief A stat() as the card's word on the name.
 * @param rc   What stat() returned.
 * @param err  errno after it, read for a @p rc other than 0.
 * @return LOG_NAME_THERE for 0, LOG_NAME_FREE for ENOENT, LOG_NAME_UNREAD for
 *         every other error.
 */
log_name_there_t log_name_there_of(int rc, int err);

/**
 * @brief Receives one directory entry's name; it does not outlive the call.
 */
typedef void (*log_take_visit_fn)(const char *name, void *visit_ctx);

/**
 * @brief The card.  @p dir is a path from the root, CARD_ROOT the root itself.
 *
 * All 6 functions are set.
 */
typedef struct {
    void *ctx;                  /**< passed to every function               */
    /**
     * @brief Whether a card is mounted.
     */
    bool (*mounted)(void *ctx);
    /**
     * @brief Make @p dir a folder.
     *
     * True when it is one now: made, or there before.  False when a file holds
     * the name, or the card takes no new folder (write-protected or full).
     */
    bool (*make_dir)(void *ctx, const char *dir);
    /**
     * @brief Hand the name of every entry of @p dir, files and folders, to @p
     *        visit.
     *
     * False when the folder does not read to its end.
     */
    bool (*walk)(void *ctx, const char *dir, log_take_visit_fn visit,
                 void *visit_ctx);
    /**
     * @brief Whether @p dir holds an entry named @p name, in any case.
     */
    log_name_there_t (*exists)(void *ctx, const char *dir, const char *name);
    /**
     * @brief Let @p ms pass (LOG_TAKE_LOOK_WAIT_MS).
     */
    void (*pause)(void *ctx, uint32_t ms);
    /**
     * @brief Create @p name in @p dir as the file of run @p number and keep it
     *        open for the caller.
     *
     * True when it is open.  A file of that name fails the call and keeps
     * its contents.
     */
    bool (*create)(void *ctx, const char *dir, const char *name, int number);
} log_take_io_t;

/**
 * @brief Whether @p dir holds @p name; one the card does not look up is asked
 *        once more after LOG_TAKE_LOOK_WAIT_MS.
 * @param io   The card functions.
 * @param dir  The folder path.
 * @param name The entry's name.
 * @return The card's word; LOG_NAME_UNREAD when neither look-up says.
 */
log_name_there_t log_take_look(const log_take_io_t *io, const char *dir,
                               const char *name);

/**
 * @brief One folder's numbering.
 */
typedef struct {
    char dir[CARD_DIR_MAX];  /**< "" with the slot unused, or the folder */
    int  next;               /**< the first number to try                */
    bool numbered;           /**< next is above what the folder holds    */
} log_series_t;

/**
 * @brief The folders a run can be written to: the auto logs' and the user's.
 */
#define LOG_SERIES_SLOTS 2

/** @brief Numbering of the folders a run can be written to. */
typedef struct {
    log_series_t slot[LOG_SERIES_SLOTS];  /**< one per folder kept        */
    unsigned     evict;      /**< the slot a third folder takes next */
    unsigned     edits;      /**< log_series_forget_all()'s count as this
                                  set last took a number               */
} log_series_set_t;

/**
 * @brief Every folder's numbering forgotten: the next take walks its folder.
 *
 * @param set  The numbering set.
 */
void log_series_init(log_series_set_t *set);

/**
 * @brief Every set forgets every folder's numbering before its next take:
 *        the card's files were changed by another hand than the logger's
 *        (FILES' copy, move, rename, new entry or delete), so a folder may
 *        hold a higher number than a set handed out last.
 *
 * A count, safe to call from any task: log_take() compares it with the
 * set's own and walks the folder when it moved.
 */
void log_series_forget_all(void);

/**
 * @brief log_series_forget_all()'s count: a taker that keeps numbers of its
 *        own (servo_take.h) walks again when it moved.
 * @return The count; it wraps.
 */
unsigned log_series_edits(void);

/**
 * @brief The numbering of folder @p dir, case folded: its slot, or a free one,
 *        or the slot @p set gives up next, cleared.
 *
 * Two kinds of run in one folder share one series.  NULL for a NULL argument or
 * a @p dir that does not fit CARD_DIR_MAX.
 *
 * @param set  The numbering set.
 * @param dir  The folder path.
 * @return The slot of the folder, or NULL.
 */
log_series_t *log_series_of(log_series_set_t *set, const char *dir);

/**
 * @brief One kind of file follows its folder setting: @p want is the folder of
 *        its next take, and @p took (CARD_DIR_MAX bytes) the folder of the last
 *        one.
 *
 * A folder other than @p took, case folded, is copied into it and forgets every
 * folder's numbering in @p set, so the next take of each kind walks its folder
 * and numbers from what that folder holds.  A file already open stays in the
 * folder it was opened in.  True when the folder changed; false for the same
 * folder, a NULL or a @p want that does not fit.
 *
 * @param set   The numbering set.
 * @param took  The folder of the last take, CARD_DIR_MAX bytes.
 * @param want  The folder of the next take.
 * @return true when the folder changed.
 */
bool log_series_follow(log_series_set_t *set, char *took, const char *want);

/**
 * @brief What a take came to.
 */
typedef enum {
    LOG_TAKE_OK = 0,
    LOG_TAKE_ARG,          /**< a NULL, a prefix not written, a long dir */
    LOG_TAKE_NO_CARD,      /**< no card is mounted                       */
    LOG_TAKE_NO_FOLDER,    /**< a level of the folder cannot be made     */
    LOG_TAKE_UNREADABLE,   /**< the folder does not read to its end, or
                                LOG_TAKE_UNREAD_TRIES numbers' names are
                                not looked up                            */
    LOG_TAKE_FULL,         /**< no free number, or LOG_TAKE_TRIES creates
                                refused                                  */
} log_take_t;

/**
 * @brief Make folder @p dir, take the next free number of its series and create
 *        the run's file under @p prefix: the CSV, or with @p report the TXT. @p
 *        number takes the number on LOG_TAKE_OK and -1 otherwise.
 *
 * @p prefix is one this firmware writes (below LOG_PREFIX_WRITTEN).
 *
 * @param set     The numbering set.
 * @param io      The card functions.
 * @param dir     The folder, from the root.
 * @param prefix  The file prefix.
 * @param report  true for the TXT report, false for the CSV.
 * @param number  Receives the run number on LOG_TAKE_OK, else -1.
 * @return LOG_TAKE_OK, or the reason no number was taken.
 */
log_take_t log_take(log_series_set_t *set, const log_take_io_t *io,
                    const char *dir, log_prefix_t prefix, bool report,
                    int *number);

/**
 * @brief The files the logger has open, each with the folder it is in: the
 *        automatic log's run in @p run_dir, a test's CSV and report in @p
 *        test_dir, and the servo node's RSRVnnn.CSV in @p srv_dir.
 *
 * A number of 0 is no file open.  In a servo's folder (servo_name.h) a
 * mark is servo_run_mark(): 1,000 to 4,999, so that folder's run 000 is
 * marked too.
 */
typedef struct {
    const char *run_dir;   /**< folder of the automatic log's run          */
    unsigned    run;       /**< its run number, 0 when none is open        */
    const char *test_dir;  /**< folder of the test's files                 */
    unsigned    test;      /**< the test's run number, 0 when none is open */
    unsigned    txt;       /**< report number, 0 when none is open         */
    char        srv_dir[CARD_DIR_MAX]; /**< folder of the servo node's log */
    unsigned    srv;       /**< its run number, 0 when none is open        */
} log_marks_t;

/**
 * @brief Whether @p name in folder @p dir is a file the logger is still
 *        writing, or one whose deletion would remove such a file
 *        (log_name_busy()), by the marks of that folder alone: an open
 *        USER/LOGS/ATEST005.CSV does not hold back BENCH/LOGS/SERVO005.CSV.
 *
 * Folders compare with case folded.  With both kinds in one folder, both kinds'
 * marks apply.  In a servo's folder `Servos/<id>` a name servo_run_parse()
 * takes is busy when its servo_run_mark() is an open mark: a run's CSV and
 * its report share one; any other name there is free.
 *
 * @param marks  The open files.
 * @param dir    The folder of the file.
 * @param name   The file name.
 * @return true when the file is busy.
 */
bool log_marks_busy(const log_marks_t *marks, const char *dir,
                    const char *name);

#ifdef __cplusplus
}
#endif
