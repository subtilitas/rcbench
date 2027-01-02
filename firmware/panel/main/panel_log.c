/**
 * @file
 * @brief The logger: the runlog task, which makes every card call of a run, a
 * servo test and the fault log.  A run is written to AUTO LOG FOLDER, a
 * test to USER LOG FOLDER (SETUP > SD CARD; CARD_AUTO_LOGS and
 * CARD_USER_LOGS by default, card_tree.h), each under its folder's next
 * number (log_take.h).  With a labelled servo active, a SERVO run and a
 * test go to the servo's folder `Servos/<id>` under the next number of
 * their kind (servo_take.h).  The control task's side, which numbers
 * the runs and posts the rows, is in main.c.
 *
 * SPDX-License-Identifier: MIT
 */
#include <errno.h>
#include <stdint.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>        /* mkdir(), stat() */
#include <time.h>
#include <unistd.h>          /* fsync(), which is what commits a row to FAT */

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "card_tree.h"
#include "error_sites.h"
#include "esp_timer.h"
#include "fault_log.h"
#include "fm_logname.h"
#include "freertos/semphr.h"
#include "hitec_files.h"
#include "hitec_record.h"
#include "link_bringup.h"
#include "log_cadence.h"
#include "log_cols.h"
#include "log_event.h"
#include "log_name.h"
#include "log_take.h"
#include "log_info.h"
#include "log_viewer_screen.h"
#include "log_writer.h"
#include "panel.h"
#include "panel_card.h"
#include "panel_esc_card.h"
#include "panel_link.h"
#include "panel_log.h"
#include "panel_log_rename.h"
#include "panel_log_run.h"
#include "panel_plane.h"
#include "panel_sbk.h"
#include "panel_sense.h"
#include "panel_servo.h"
#include "panel_srvlog.h"
#include "panel_start.h"
#include "panel_bal.h"
#include "panel_trial.h"
#include "panel_prnfiles.h"
#include "prog_hold.h"
#include "run_info.h"
#include "servo_name.h"
#include "servo_take.h"
#include "servo_test_io.h"
#include "settings.h"
#include "storage.h"
#include "ui_card_text.h"
#include "ui_text.h"

static const char *TAG = "rcbench";  /**< ESP-IDF log tag. */

/*
 * A run is written while the bench is armed and closed when it disarms; that
 * is the bench's definition of a run.  The file format is the one the log
 * viewer reads, and a host test writes a run and parses it back.
 *
 * The control task touches no file.  It beats the safety line, its ceiling is
 * HEARTBEAT_MAX_GAP_MS (150ms) and the IOmcu calls the link silent
 * after 200ms, while the SD (Secure Digital) specification allows a card
 * 250ms to finish a single-block write before a host may give it up.  How
 * long this board's card takes is not measured.  A card write on that task is
 * therefore a dropped heartbeat and an IOmcu that fails safe, not a late
 * row -- so rows cross to a task of its own and every fopen, fwrite, fsync
 * and fclose happens there.
 *
 * That task holds the run's handle.  It is not the only handle on the card:
 * the viewer opens a log from the task that renders, and the Wi-Fi access
 * reads from its HTTP server.  Each open file and each path call is made
 * under a hold of the storage component (storage_hold(), storage_fopen()),
 * and a volume is unmounted only with no hold left, so a card swapped while
 * the panel runs is let go after the last handle on it is closed and never
 * from under one.
 */

/**
 * @brief How long the logger waits for a row before looking at the run again.
 *        It bounds how long after the disarm the file is closed and how often
 *        a run whose rows have stopped is offered a commit.
 */
#define LOG_TICK_MS    20u
/**
 * @brief A run whose rows have stopped -- the far end gone quiet with the
 *        bench still armed -- is committed anyway once this long has passed
 *        since the last row, so its tail is not held for the rest of the run.
 */
#define LOG_QUIET_MS   1000u

QueueHandle_t s_log_q;    /**< control task -> logger, one row each */
QueueHandle_t s_note_q;   /**< control task -> logger, one line each */
QueueHandle_t s_console_q; /**< control task -> logger, a link report each */
SemaphoreHandle_t s_note_mx;

/*
 * Which run is being recorded, or 0 for none.
 *
 * A level rather than a queued event, for the reason send_cmd() gives for the
 * disarm: a queue drops its oldest entry when it is full, and an arm or a
 * disarm that was dropped would lose a run or leave a file open across the
 * next one.  A number rather than a flag, so that two runs are two runs even
 * when the logger never saw the gap between them.  Written by the control
 * task on a run's edges, read by the logger; atomic because the two are
 * different tasks and either can be preempted mid-word.  Both are pinned to
 * core 1, the control task at priority 10 and the logger at 3, so the
 * preemption that matters is the control task taking the core back.
 */
atomic_uint s_log_run_now;

/**
 * @brief The run the logger has open, as a run number, or 0 for none.
 *
 * Written by the runlog task and read by the task that renders, by the file
 * manager's job and by the page server's task (log_open_marks()).  A run whose
 * file is still open is not a run this viewer can read: FAT keeps a file's
 * length in its directory entry and f_close is what writes it, so the size
 * the walk sees is the size at the last commit and the rows since then are
 * not in it.  The viewer would show a run that is still growing as a
 * finished one, and the operator has no way to tell the two apart.
 *
 * So it is left out of the list until the logger closes it, which is one
 * pass of the logger after the queue drains.  A stalled card makes that
 * window long, which is exactly when the difference matters.
 */
static atomic_uint s_log_open_run;

/**
 * @brief The servo test's CSV while the logger writes it, as a run number,
 *        or 0: held back from the viewer for the reason s_log_open_run is.
 *        A bench run and a test run are open at once, so it is a second
 *        marker.
 */
static atomic_uint s_test_open_run;

/**
 * @brief The servo node's RSRVnnn.CSV while the logger writes it, as a run
 *        number, or 0 (panel_srvlog.c): held back from the viewer for the
 *        reason s_log_open_run is, in the folder log_open_marks() names.
 */
static atomic_uint s_srv_open_run;

/**
 * @brief A test's report, ATESTnnn.TXT or LIMITnnn.TXT, from its open to its
 *        close, as a run number, or 0: the automatic test's after its CSV,
 *        and the limit run's, which has no CSV.  An open report is an open
 *        run (panel_run_open()).
 */
static atomic_uint s_test_open_txt;

/* The logger task's own, from here down: nothing else reads or writes them. */
/** @brief The open log file; NULL when no run is open or its open failed. */
static FILE        *s_log_file;
/**
 * @brief Which run this task has a file open for, or 0 for none.  Not the
 *        same question as whether a file is open: a card that is full or
 *        unwritable leaves s_log_file NULL, and reading the run's existence
 *        off that pointer would make every pass look like a fresh run and run
 *        the whole file-name scan again for as long as the run lasted.  A
 *        failed open is a run without a log, not a retry.
 */
static uint32_t     s_log_run_id;
/**
 * @brief Where each folder's numbering got to (log_take.h): one directory
 *        read at the first run a folder takes since the start, or since a
 *        take in it failed, puts it above every number the folder carries;
 *        after that it starts from what it handed out last.  The logger
 *        task's own.
 */
static log_series_set_t s_series;
/**
 * @brief The mount s_series numbers the folders of (storage_mount_count()):
 *        another mount is another card, or the same card edited elsewhere,
 *        and every folder is walked again.  The logger task's own.
 */
static unsigned s_series_mount;
/**
 * @brief The numbering of the servo folder taken last (servo_take.h),
 *        forgotten at another mount as s_series is.  The logger task's own.
 */
static servo_series_t s_servo_series;

/*
 * The log folders.  s_dir_want is what SETUP > SD CARD names, written by
 * the text observer on app_main (log_set_folder()); s_dir_open is the
 * folder of each kind's open file, written by this task as it takes one
 * and read by the task that renders with the markers (log_open_marks()).
 * Both under s_dir_mux: a folder is 24 bytes, not one word.  A folder of
 * a kind changes only while that kind has no file open: a run is closed
 * before the next is opened, and a test's CSV and report share one take.
 */
/** @brief Guards s_dir_want, s_dir_open and the open markers' folders. */
static portMUX_TYPE s_dir_mux = portMUX_INITIALIZER_UNLOCKED;
/** @brief The folder of the servo node's open log (log_take_srv()).  Under
 *         s_dir_mux. */
static char s_srv_dir[CARD_DIR_MAX];
/**
 * @brief The folder each kind's next file goes to, as the setting names it.
 */
static char s_dir_want[LOG_FOLDERS][CARD_DIR_MAX] = { CARD_AUTO_LOGS,
                                                      CARD_USER_LOGS };
/** @brief The folder each kind's open file was opened in: a log folder,
 *         or a servo's `Servos/<id>`. */
static char s_dir_open[LOG_FOLDERS][CARD_RUN_DIR_MAX] = { CARD_AUTO_LOGS,
                                                          CARD_USER_LOGS };
/**
 * @brief The folders this task took last; a change forgets every folder's
 *        numbering, so the next take walks its folder.  The logger task's
 *        own.
 */
static char s_dir_took[LOG_FOLDERS][CARD_DIR_MAX] = { CARD_AUTO_LOGS,
                                                      CARD_USER_LOGS };

/** @brief The open run's kind.  The logger task's own. */
static log_run_kind_t s_log_open_kind;
/** @brief The open run's file as RENAME LOG names it once closed: its
 *         name, folder and mount.  The logger task's own. */
static fm_logname_t   s_log_open;
/**
 * @brief The MOTOR log closed last since power-on (fm_logname.h), name ""
 *        for none: written by this task at a close and a rename, read by
 *        the render loop each frame.  Under s_dir_mux: 88 bytes, not one
 *        word.
 */
static fm_logname_t   s_log_last;
/**
 * @brief The SUPPL log closed last since power-on, name "" for none: what
 *        SUPPLY's GRAPH opens.  Under s_dir_mux, as s_log_last.
 */
static fm_logname_t   s_log_last_suppl;

void log_last_motor(fm_logname_t *out)
{
    taskENTER_CRITICAL(&s_dir_mux);
    *out = s_log_last;
    taskEXIT_CRITICAL(&s_dir_mux);
}

void log_last_suppl(fm_logname_t *out)
{
    taskENTER_CRITICAL(&s_dir_mux);
    *out = s_log_last_suppl;
    taskEXIT_CRITICAL(&s_dir_mux);
}

void log_last_motor_named(const char *name)
{
    taskENTER_CRITICAL(&s_dir_mux);
    snprintf(s_log_last.name, sizeof(s_log_last.name), "%s", name);
    taskEXIT_CRITICAL(&s_dir_mux);
}

/**
 * @brief The run's file is closed, or let go: a MOTOR run's is the log
 *        RENAME LOG renames and MOTOR & ESC's GRAPH opens, a SUPPLY run's
 *        the log SUPPLY's GRAPH opens.  The logger task's.
 */
static void log_remember(void)
{
    if (s_log_open.name[0] != '\0'
        && (s_log_open_kind == LOG_RUN_MOTOR
            || s_log_open_kind == LOG_RUN_SUPPLY)) {
        taskENTER_CRITICAL(&s_dir_mux);
        if (s_log_open_kind == LOG_RUN_MOTOR) {
            s_log_last = s_log_open;
        } else {
            s_log_last_suppl = s_log_open;
        }
        taskEXIT_CRITICAL(&s_dir_mux);
    }
    s_log_open.name[0] = '\0';
}

void log_set_folder(log_folder_t kind, const char *dir)
{
    if (kind < 0 || kind >= LOG_FOLDERS || dir == NULL) {
        return;
    }
    taskENTER_CRITICAL(&s_dir_mux);
    snprintf(s_dir_want[kind], CARD_DIR_MAX, "%s", dir);
    taskEXIT_CRITICAL(&s_dir_mux);
}

/** @brief DUT NAME and RUN NOTE as the text observer last said them, for a
 *         bench run's info cell.  Under s_dir_mux: 24 bytes each. */
static char s_run_text[2][SETTINGS_TEXT_MAX] = { "SERVO", "" };

/** @brief The active servo as the frame task last copied it, for a SERVO
 *         run's file; "" for none.  Under s_dir_mux. */
static char s_run_servo[SERVO_ID_SIZE];
/** @brief The servo each recent run started with (log_bind_run()).  Under
 *         s_dir_mux. */
static servo_bind_t s_run_bind;

void log_bind_run(uint32_t run, log_run_kind_t kind)
{
    taskENTER_CRITICAL(&s_dir_mux);
    servo_bind_put(&s_run_bind, run,
                   (kind == LOG_RUN_SERVO) ? s_run_servo : "");
    taskEXIT_CRITICAL(&s_dir_mux);
}

void log_set_run_servo(const char *id)
{
    char copy[SERVO_ID_SIZE];
    snprintf(copy, sizeof(copy), "%s", (id != NULL) ? id : "");
    taskENTER_CRITICAL(&s_dir_mux);
    memcpy(s_run_servo, copy, sizeof(copy));
    taskEXIT_CRITICAL(&s_dir_mux);
}

/** @brief The last run filed in a servo's folder.  Under s_dir_mux. */
static log_filed_t s_filed;

void log_filed(log_filed_t *out)
{
    taskENTER_CRITICAL(&s_dir_mux);
    *out = s_filed;
    taskEXIT_CRITICAL(&s_dir_mux);
}

/**
 * @brief Run @p number of kind @p kind of servo @p id is closed: counted
 *        for the frame task (log_filed()).  The logger task's.
 * @param id the servo's id, terminated
 * @param kind the run's kind
 * @param number its number, 0 to 999
 */
static void filed(const char *id, servo_kind_t kind, int number)
{
    taskENTER_CRITICAL(&s_dir_mux);
    ++s_filed.count;
    memcpy(s_filed.id, id, sizeof(s_filed.id));
    s_filed.kind = kind;
    s_filed.number = number;
    taskEXIT_CRITICAL(&s_dir_mux);
}

void log_set_run_text(setting_text_id_t id, const char *text)
{
    const int k = (id == SET_TEXT_DUT_NAME) ? 0
                  : (id == SET_TEXT_RUN_NOTE) ? 1 : -1;
    if (k < 0 || text == NULL) {
        return;
    }
    char copy[SETTINGS_TEXT_MAX];
    snprintf(copy, sizeof(copy), "%s", text);
    taskENTER_CRITICAL(&s_dir_mux);
    memcpy(s_run_text[k], copy, sizeof(copy));
    taskEXIT_CRITICAL(&s_dir_mux);
}

/**
 * @brief log_info_set_clock()'s clock: time(), s since 1970 in UTC.
 * @return the time in s; from 1970 on while the clock is not set
 */
static int64_t clock_now(void)
{
    return (int64_t)time(NULL);
}

void log_clock_start(void)
{
    log_info_set_clock(clock_now);
}

/**
 * @brief The folder of @p kind's next file, into @p dir (CARD_DIR_MAX),
 *        marked as the folder its file is opened in.  The logger task's.
 * @param kind LOG_FOLDER_AUTO or LOG_FOLDER_USER
 * @param dir receives the folder, a path from the card's root
 */
static void folder_take(log_folder_t kind, char *dir)
{
    taskENTER_CRITICAL(&s_dir_mux);
    memcpy(dir, s_dir_want[kind], CARD_DIR_MAX);
    memcpy(s_dir_open[kind], dir, CARD_DIR_MAX);
    taskEXIT_CRITICAL(&s_dir_mux);
    if (log_series_follow(&s_series, s_dir_took[kind], dir)) {
        ESP_LOGI(TAG, "log folder %d: %s", (int)kind, dir);
    }
}

/**
 * @brief Servo folder @p dir (CARD_RUN_DIR_MAX) marked as the folder of
 *        @p kind's next file.  The logger task's.
 * @param kind LOG_FOLDER_AUTO or LOG_FOLDER_USER
 * @param dir the folder, a path from the card's root
 */
static void folder_mark(log_folder_t kind, const char *dir)
{
    taskENTER_CRITICAL(&s_dir_mux);
    memcpy(s_dir_open[kind], dir, CARD_RUN_DIR_MAX);
    taskEXIT_CRITICAL(&s_dir_mux);
}

void log_open_marks(log_marks_t *marks, char *run_dir, char *test_dir)
{
    taskENTER_CRITICAL(&s_dir_mux);
    memcpy(run_dir, s_dir_open[LOG_FOLDER_AUTO], CARD_RUN_DIR_MAX);
    memcpy(test_dir, s_dir_open[LOG_FOLDER_USER], CARD_RUN_DIR_MAX);
    marks->run  = atomic_load(&s_log_open_run);
    marks->test = atomic_load(&s_test_open_run);
    marks->txt  = atomic_load(&s_test_open_txt);
    marks->srv  = atomic_load(&s_srv_open_run);
    memcpy(marks->srv_dir, s_srv_dir, CARD_DIR_MAX);
    taskEXIT_CRITICAL(&s_dir_mux);
    marks->run_dir  = run_dir;
    marks->test_dir = test_dir;
}

/* The files the logger has created since the start, and the LOGS tab of
 * the last one, for log_viewer_io_t.written. */
atomic_uint s_card_written;
atomic_int  s_card_written_tab = LOG_TAB_BENCH;
/* Card writes that failed during a run: the run log's and the automatic
 * test's CSV, their final commit and close included, each counted once a
 * run at its first failure.  The control task
 * answers each as an error (card_faults_follow()): the bench SAFE and the
 * supply off.  A report written after its run, and the servo programmers'
 * records, are not counted: no output runs for the one, and the other
 * belongs to a session the supply must not be cut under. */
atomic_uint s_card_faults;

/* ------------------------------------------- the card, for log_take() */

/** @brief What a create opens and which open marker it sets. */
typedef struct {
    FILE       **fp;  /**< The file the create opens into. */
    atomic_uint *mark;  /**< The open marker the create sets. */
    int          tab;          /**< log_viewer_tab_t of the folder */
    bool         held;         /**< the volume is held for the take */
    int          kind;         /**< the servo_kind_t of a take in a servo's
                                    folder, -1 in a log folder */
} take_ctx_t;

/**
 * @brief Room for a run's path: "/sdcard/", a folder of CARD_RUN_DIR_MAX,
 *        "/" and a name of SERVO_NAME_SIZE: 63 bytes.  The longest,
 *        "/sdcard/Servos/<23>/automatic test_999.csv", is 61 characters.
 */
#define RUN_PATH_MAX (sizeof(STORAGE_MOUNT_POINT) + CARD_RUN_DIR_MAX \
                      + SERVO_NAME_SIZE)
_Static_assert(sizeof(STORAGE_MOUNT_POINT) + (CARD_RUN_DIR_MAX - 1u) + 1u
                   + (SERVO_NAME_SIZE - 1u) < RUN_PATH_MAX,
               "a servo run's path fits RUN_PATH_MAX");

/**
 * @brief log_take()'s mounted hook: whether the volume is held for the take.
 * @param ctx the take_ctx_t
 * @return true while it is held
 */
static bool take_mounted(void *ctx)
{
    return ((const take_ctx_t *)ctx)->held;
}

/**
 * @brief Write "/sdcard/<dir>", or "/sdcard/<dir>/<name>" with a name.
 * @param dir the folder, a path from the card's root
 * @param name the file's name; NULL for the folder itself
 * @param path receives the terminated path
 * @param n its size in bytes
 */
static void take_path(const char *dir, const char *name, char *path, size_t n)
{
    if (name == NULL) {
        snprintf(path, n, "%s/%s", STORAGE_MOUNT_POINT, dir);
    } else {
        storage_path(dir, name, path, n);
    }
}

/*
 * One level of a folder of the card (card_make_fn), for every writer of the
 * panel: the logs, the fault log and the servo files.  mkdir() answers
 * EEXIST for a folder that is there and for a file of that name alike, so
 * the answer is the stat() after it: a folder, made or found, or a file.
 */
card_dir_t panel_card_make_dir(void *ctx, const char *level)
{
    (void)ctx;
    char path[sizeof(STORAGE_MOUNT_POINT) + CARD_RUN_DIR_MAX];
    take_path(level, NULL, path, sizeof(path));
    const int err = (mkdir(path, 0775) == 0) ? 0 : errno;
    struct stat st;
    if (stat(path, &st) == 0) {
        if (S_ISDIR(st.st_mode)) {
            return CARD_DIR_OK;
        }
        ESP_LOGW(TAG, "%s is a file, not a folder", path);
        return CARD_DIR_FILE;
    }
    ESP_LOGW(TAG, "cannot make %s: errno %d", path, err);
    return (err == EROFS || err == EACCES || err == EPERM) ? CARD_DIR_DENIED
                                                           : CARD_DIR_FAILED;
}

/**
 * @brief log_take()'s make_dir hook: make one folder level.
 * @param ctx unused
 * @param dir the level, a path from the card's root, whose parent is there
 * @return true when it is a folder now, made or there before
 */
static bool take_make_dir(void *ctx, const char *dir)
{
    return panel_card_make_dir(ctx, dir) == CARD_DIR_OK;
}

/** @brief The visitor and its context while take_walk() reads a folder. */
typedef struct {
    log_take_visit_fn visit;  /**< The visitor log_take() passed. */
    void *ctx;  /**< The visitor's context. */
} take_walk_t;

/**
 * @brief storage_walk()'s callback: hand one entry to the visitor.
 * @param entry the entry, borrowed for the call
 * @param ctx the take_walk_t with the visitor
 */
static void take_walk_entry(const storage_entry_t *entry, void *ctx)
{
    const take_walk_t *w = (const take_walk_t *)ctx;
    w->visit(entry->name, w->ctx);
}

/**
 * @brief log_take()'s walk hook: hand over the names of the folder's runs, of
 *        the reports beside them and of its folders, which take a number as a
 *        file does.
 *
 * This runs on the runlog task, so the directory read costs the card's own
 * latency and nothing else: the control task beats the safety line and
 * hit-tests STOP on its own schedule while this runs.  What it costs is the
 * first row of a run, which waits in the queue until the scan finishes; a
 * folder holding 400 runs is one directory read, not 400 opens.
 * @param ctx unused
 * @param dir the folder, a path from the card's root
 * @param visit called with each name
 * @param visit_ctx passed to @p visit
 * @return true when the folder was read to its end
 */
static bool take_walk(void *ctx, const char *dir, log_take_visit_fn visit,
                      void *visit_ctx)
{
    (void)ctx;
    take_walk_t w = { visit, visit_ctx };
    return storage_walk(dir, ".csv .txt", take_walk_entry, &w, NULL) >= 0;
}

/**
 * @brief log_take()'s exists hook: whether @p dir holds an entry named @p
 *        name.  One card transaction: FAT looks the name up from the folder's
 *        start.
 * @param ctx unused
 * @param dir the folder, a path from the card's root
 * @param name the entry's name
 * @return the card's word on it (log_name_there_of())
 */
static log_name_there_t take_exists(void *ctx, const char *dir, const char *name)
{
    (void)ctx;
    char path[RUN_PATH_MAX];
    take_path(dir, name, path, sizeof(path));
    struct stat st;
    const int rc = stat(path, &st);
    return log_name_there_of(rc, errno);
}

/**
 * @brief log_take()'s pause hook: the logger task waits; no other does.
 * @param ctx unused
 * @param ms the wait
 */
static void take_pause(void *ctx, uint32_t ms)
{
    (void)ctx;
    vTaskDelay(pdMS_TO_TICKS(ms));
}

/**
 * @brief log_take()'s create hook: claim run @p number's marker, then open
 *        the file.
 * @param ctx the take_ctx_t, which receives the file and the marker
 * @param dir the folder, a path from the card's root
 * @param name the file's name; a file of that name fails the call
 * @param number the run's number, 0 to 999
 * @return true when the file is open
 */
static bool take_create(void *ctx, const char *dir, const char *name,
                        int number)
{
    const take_ctx_t *t = (const take_ctx_t *)ctx;
    char path[RUN_PATH_MAX];
    take_path(dir, name, path, sizeof(path));
    /*
     * Claimed before the file exists, not after it does.  fopen makes the
     * directory entry visible, and the task that renders can walk the card
     * between the two calls: it would find a run with no marker against
     * it, cache its size and analyse it while the logger is about to start
     * appending.  Cleared again if the open fails, so a card that refuses
     * every number leaves no run claimed.
     */
    atomic_store(t->mark, (t->kind < 0)
                              ? (unsigned)number
                              : servo_run_mark((servo_kind_t)t->kind, number));
    /* Its own hold, kept until the file is closed (storage_fclose()). */
    *t->fp = storage_fopen_new(path);
    if (*t->fp == NULL) {
        atomic_store(t->mark, 0u);
        return false;
    }
    ESP_LOGI(TAG, "logging to %s", path);
    atomic_store(&s_card_written_tab, t->tab);
    atomic_fetch_add(&s_card_written, 1u);
    return true;
}

/**
 * @brief Run @p number's file opened into @p fp with @p mark set: in log
 *        folder @p dir under @p prefix (log_take()), or with servo @p id in
 *        its folder under the kind of @p prefix (servo_take()).
 * @param dir the folder, a path from the card's root
 * @param id the servo's id; NULL or "" for a log folder
 * @param prefix the kind of file
 * @param report true for the number to be free for a report too
 * @param fp receives the open file
 * @param mark the open-file marker the take sets
 * @param tab the LOGS tab of the file, a log_viewer_tab_t
 * @param number receives the run's number
 * @return LOG_TAKE_OK with a file open, else why there is none
 */
static log_take_t take(const char *dir, const char *id, log_prefix_t prefix,
                       bool report, FILE **fp, atomic_uint *mark, int tab,
                       int *number)
{
    const bool servo = id != NULL && id[0] != '\0';
    /*
     * The card in the slot now: a run's start is one of the events that
     * looks (storage_check()), so a card pulled, swapped or put in since
     * the last run is what this run is written to, or what its alert
     * names.  Then held for the take's folder, walk and probes, so another
     * task cannot let the volume go under them.
     */
    (void)storage_check();
    take_ctx_t t = { fp, mark, tab, storage_hold(),
                     servo ? (int)servo_kind_of_prefix(prefix) : -1 };
    if (storage_mount_count() != s_series_mount) {
        s_series_mount = storage_mount_count();
        log_series_init(&s_series);
        servo_series_init(&s_servo_series);
    }
    const log_take_io_t io = {
        .ctx      = &t,
        .mounted  = take_mounted,
        .make_dir = take_make_dir,
        .walk     = take_walk,
        .exists   = take_exists,
        .pause    = take_pause,
        .create   = take_create,
    };
    const int64_t t0 = esp_timer_get_time();
    const log_take_t r =
        servo ? servo_take(&s_servo_series, &io, id,
                           servo_kind_of_prefix(prefix), report, number)
              : log_take(&s_series, &io, dir, prefix, report, number);
    if (servo) {
        /* The station's figure of a full servo folder's create time. */
        ESP_LOGI(TAG, "servo take %s: run %d, %lldus", dir, *number,
                 (long long)(esp_timer_get_time() - t0));
    }
    if (t.held) {
        storage_release();
    }
    return r;
}

/**
 * @brief The band's line for a servo folder whose kind @p k holds 999:
 *        "Servo folder full: LIMIT RUN 999. ...".
 * @param k the kind; one without a word of its own reads as a SERVO run
 * @return the line, in a static buffer of the logger task
 */
static const char *servo_full_text(servo_kind_t k)
{
    static char line[96];
    const char *name = (k == SERVO_KIND_LIMIT)   ? TR(LOG_KIND_LIMIT)
                       : (k == SERVO_KIND_RAUTO) ? TR(LOG_KIND_RUDDR)
                       : (k == SERVO_KIND_ATEST) ? TR(LOG_KIND_ATEST)
                       : (k == SERVO_KIND_LOAD)  ? TR(LOG_KIND_LOADR)
                                                 : TR(LOG_KIND_SERVO);
    snprintf(line, sizeof(line), TR(ALERT_SERVO_FULL), name);
    return line;
}

/**
 * @brief The band's word for a take that wrote no file.
 * @param r the take's answer
 * @param dir the folder, named in the alert for LOG_TAKE_NO_FOLDER
 * @param other the text for every other answer
 */
static void take_alert(log_take_t r, const char *dir, const char *other)
{
    if (r == LOG_TAKE_NO_FOLDER) {
        char line[96];
        snprintf(line, sizeof(line), TR(ALERT_CARD_NO_FOLDER), dir);
        control_alert(line);
    } else {
        control_alert(other);
    }
}

log_take_t log_take_srv(bool user, FILE **fp, int *number, char *dir,
                        unsigned *mount)
{
    const log_folder_t kind = user ? LOG_FOLDER_USER : LOG_FOLDER_AUTO;
    taskENTER_CRITICAL(&s_dir_mux);
    memcpy(dir, s_dir_want[kind], CARD_DIR_MAX);
    memcpy(s_srv_dir, dir, CARD_DIR_MAX);
    taskEXIT_CRITICAL(&s_dir_mux);
    /* The folder's numbering as the kind's own files take it: one series
     * a folder, across every prefix. */
    if (log_series_follow(&s_series, s_dir_took[kind], dir)) {
        ESP_LOGI(TAG, "log folder %d: %s", (int)kind, dir);
    }
    const log_take_t r = take(dir, NULL, LOG_PREFIX_RSRV, false, fp,
                              &s_srv_open_run,
                              user ? LOG_TAB_USER : LOG_TAB_BENCH, number);
    *mount = s_series_mount;
    if (r != LOG_TAKE_OK) {
        *fp = NULL;
        ESP_LOGW(TAG, "no servo node log (take %d)", (int)r);
        take_alert(r, dir,
                   (r == LOG_TAKE_NO_CARD)
                       ? ui_card_text(storage_card_state(), UI_CARD_AT_RUN)
                   : (r == LOG_TAKE_UNREADABLE) ? TR(ALERT_CARD_UNREADABLE)
                                                : TR(ALERT_CARD_FULL));
    }
    return r;
}

void log_srv_closed(void)
{
    atomic_store(&s_srv_open_run, 0u);
}

/** @brief The writer of the open run's file (log_writer.h). */
static log_writer_t s_log;
/** @brief The servo the open run files under, "" for none, and its
 *         number.  The logger task's own. */
static char s_log_id[SERVO_ID_SIZE];
static int  s_log_num;   /**< see s_log_id */
/**
 * @brief When the open run's last row arrived, or the run opened, now_ms().
 */
static uint32_t     s_log_last_row_ms;

/**
 * @brief log_writer's write hook: write @p len bytes to the open file.
 * @param ctx the open FILE
 * @param data the bytes
 * @param len how many
 * @return the bytes written; fewer than @p len is a failure
 */
static int file_write(void *ctx, const void *data, size_t len)
{
    FILE *f = (FILE *)ctx;
    return (int)fwrite(data, 1, len, f);
}

/**
 * @brief Make the rows the file already holds survive a power cut.
 *
 * fflush() moves them out of the C library's buffer and no further.  FAT
 * (file allocation table) keeps a file's length in its directory entry and
 * writes that entry on f_sync, so a file that has only been fflushed reads as
 * 0 bytes after a power cut whatever its data sectors hold -- the whole run
 * lost.  fsync() is the call that reaches f_sync.
 *
 * log_writer_row() calls this every LOG_WRITER_FLUSH_ROWS (20) rows or
 * LOG_WRITER_FLUSH_S (1.0s) of run, whichever comes first, which at
 * PANEL_SAMPLE_HZ is the same instant.
 * @param ctx the open FILE
 * @return true when the rows are on the card
 */
static bool file_flush(void *ctx)
{
    FILE *f = (FILE *)ctx;
    return fflush(f) == 0 && fsync(fileno(f)) == 0;
}

/**
 * @brief A run kind's name: MOTORnnn, SERVOnnn or SUPPLnnn (log_name.h).
 * @param kind the run's kind
 * @return its prefix; LOG_PREFIX_SERVO for any kind but MOTOR and SUPPLY
 */
static log_prefix_t run_prefix(log_run_kind_t kind)
{
    switch (kind) {
    case LOG_RUN_MOTOR:  return LOG_PREFIX_MOTOR;
    case LOG_RUN_SUPPLY: return LOG_PREFIX_SUPPL;
    case LOG_RUN_SERVO:
    default:             return LOG_PREFIX_SERVO;
    }
}

/**
 * @brief The open run's info cell (run_info.h): DUT NAME on a SERVO run's
 *        file, RUN NOTE, the date and the version.  Its own frame, not
 *        log_open()'s, so the take's card chain does not carry it.
 * @param kind The run's kind.
 * @param id   The servo the run files under, "" for none.
 */
static __attribute__((noinline)) void log_open_info(log_run_kind_t kind,
                                                    const char *id)
{
    char text[2][SETTINGS_TEXT_MAX];
    taskENTER_CRITICAL(&s_dir_mux);
    memcpy(text, s_run_text, sizeof(text));
    taskEXIT_CRITICAL(&s_dir_mux);
    char cell[LOG_INFO_MAX];
    run_info_bench(cell, sizeof(cell),
                   (kind == LOG_RUN_SERVO) ? text[0] : NULL, text[1], id);
    log_writer_set_info(&s_log, cell);
}

/**
 * @brief Open the run's file in AUTO LOG FOLDER, on the logger task:
 *        MOTORnnn.CSV for a run armed on MOTOR & ESC or ESC STICK,
 *        SERVOnnn.CSV for one armed on SERVO, SUPPLnnn.CSV for a supply run.
 *
 * Every probe is a card transaction and the loop can make hundreds of them,
 * which is why the scan is here and not on the task that beats the safety
 * line.  It runs when the run's first row arrives, one sample interval
 * (50ms) after the arm or the supply's switch-on.
 *
 * @param run        The run the first row belongs to.
 * @param kind       Its kind.
 * @param node_ports Its servo node ports with columns (log_node.h).
 */
static void log_open(uint32_t run, log_run_kind_t kind, uint16_t node_ports)
{
    s_log_run_id      = run;
    s_log_file        = NULL;
    s_log_last_row_ms = now_ms();

    /*
     * Numbered, not timestamped: no clock on this board survives a power
     * cycle, so a file written before an NTP answer carries a FAT (File
     * Allocation Table) date in 1980.  The number is the only order the
     * card carries, and the viewer reads it back with log_run_number() to
     * decide which runs it can still show once a folder holds more of
     * them than the screen does; log_name_build() is the one place the
     * name is built.
     *
     * Every way to no file is said, and said on the panel rather than to
     * a console: the panel's console is not reachable on every bench, and
     * nothing tries again until the next run.  A card that would not list
     * is a run not recorded rather than one numbered from 1 into the first
     * gap, which would rank as the oldest in a full list and hide itself.
     * A failed take is walked again next time (log_take.h): the operator's
     * answer to a full folder is to delete a file.  A card taken out to be
     * edited on a computer and put back is found by take()'s look and
     * mounted again, so its folder is walked afresh.
     */
    int number = -1;
    char dir[CARD_RUN_DIR_MAX];
    /* A SERVO run armed with a servo active files in its folder: the
     * servo of its arm (log_bind_run()), whatever is active since. */
    s_log_id[0] = '\0';
    if (kind == LOG_RUN_SERVO) {
        taskENTER_CRITICAL(&s_dir_mux);
        snprintf(s_log_id, sizeof(s_log_id), "%s",
                 servo_bind_get(&s_run_bind, run));
        taskEXIT_CRITICAL(&s_dir_mux);
    }
    if (s_log_id[0] != '\0' && servo_id_folder(dir, sizeof(dir), s_log_id)) {
        folder_mark(LOG_FOLDER_AUTO, dir);
    } else {
        s_log_id[0] = '\0';
        folder_take(LOG_FOLDER_AUTO, dir);
    }
    const log_take_t r = take(dir, s_log_id, run_prefix(kind), false,
                              &s_log_file, &s_log_open_run, LOG_TAB_BENCH,
                              &number);
    if (r != LOG_TAKE_OK) {
        s_log_file = NULL;
        ESP_LOGW(TAG, "no log file (take %d); this run is not recorded",
                 (int)r);
        take_alert(r, dir,
                   (r == LOG_TAKE_NO_CARD)
                       ? ui_card_text(storage_card_state(), UI_CARD_AT_RUN)
                   : (r == LOG_TAKE_UNREADABLE) ? TR(ALERT_CARD_UNREADABLE)
                   : (s_log_id[0] != '\0') ? servo_full_text(SERVO_KIND_RUN)
                                           : TR(ALERT_CARD_FULL));
        s_log_id[0] = '\0';
        return;
    }
    s_log_open_kind = kind;
    s_log_num = number;
    if (s_log_id[0] != '\0') {
        /* A SERVO run is not RENAME LOG's: its name for the console. */
        servo_run_name(s_log_open.name, sizeof(s_log_open.name),
                       SERVO_KIND_RUN, number, false);
        s_log_open.dir[0] = '\0';
    } else {
        log_name_build(s_log_open.name, sizeof(s_log_open.name),
                       run_prefix(kind), number, false);
        memcpy(s_log_open.dir, dir, CARD_DIR_MAX);
    }
    s_log_open.mount = s_series_mount;  /* the take's (take()) */
    const log_sink_t sink = { .write = file_write, .flush = file_flush,
                              .ctx = s_log_file };
    log_writer_init(&s_log, &sink);
    /* The INA3221 columns as the map the IOmcu holds makes them now: a
     * run's file keeps them, as the map takes no change while it drives. */
    log_cols_t cols;
    log_writer_set_cols(&s_log, sense_log_cols(&cols) ? &cols : NULL);
    /* The servo node's columns of a run with a node target. */
    log_writer_set_node_ports(&s_log, node_ports);
    log_open_info(kind, s_log_id);
}

/**
 * @brief Close the open run's file and forget the run; report a short log on
 *        the band.
 */
static void log_close(void)
{
    s_log_run_id = 0u;
    if (s_log_file == NULL) {
        return;
    }
    const bool failed = log_writer_failed(&s_log);
    if (failed) {
        ESP_LOGW(TAG, "the log is short: a write failed after %u rows",
                 (unsigned)s_log.rows);
        /* On the band as well as the console.  A write that failed mid-run
         * is the difference between an experiment and half of one, and the
         * operator at the bench has no console.  Dropped rows are the control
         * task's to report; see log_follow_runs(). */
        control_alert(TR(ALERT_CARD_ROWS_SHORT));
    }
    /*
     * The close is the last commit and the largest one: FATFS writes the
     * directory entry in f_close, so every row the writer has not committed
     * is kept by this call and by nothing else.  A card that fails here fails
     * silently otherwise: the file is left at its last committed length and
     * the viewer, which reads it as soon as s_log_open_run is cleared, shows
     * a complete-looking run that stops early.
     */
    const unsigned uncommitted = (unsigned)log_writer_pending(&s_log);
    if (storage_fclose(s_log_file) != 0) {
        ESP_LOGW(TAG, "the log did not close: %u rows are not in it",
                 uncommitted);
        if (error_card_close_edge(true, failed, false)) {
            /* The run's card fault, unless a row's write was it already:
             * the control task answers it as an error
             * (card_faults_follow()). */
            atomic_fetch_add(&s_card_faults, 1u);
            control_alert(TR(ALERT_CARD_LAST_WRITE));
        }
    } else if (!failed) {
        ESP_LOGI(TAG, "%u rows written", (unsigned)s_log.rows);
    }
    s_log_file = NULL;
    log_remember();
    if (s_log_id[0] != '\0') {
        filed(s_log_id, SERVO_KIND_RUN, s_log_num);
        s_log_id[0] = '\0';
    }
    /*
     * And only now is the run something the viewer may read.  The length of a
     * FAT file lives in its directory entry, and f_close is what writes it --
     * so this is cleared after the call whether or not the call succeeded: a
     * failed close has still given up the handle, and holding the run back
     * for ever would hide the rows that did reach the card.
     */
    atomic_store(&s_log_open_run, 0u);
}

/**
 * @brief The run's card is gone (storage_check() after a failed write): the
 *        file is closed now, best effort, rather than at the run's end, so
 *        the volume can be let go and the next look finds the card in the
 *        slot.  FatFs refuses the close of a volume found gone without card
 *        traffic.  The run goes on unrecorded: ALERT_CARD_ROWS_PAST has said
 *        so, and its later rows are dropped against s_log_run_id, which stays
 *        the run's.
 */
static void log_drop(void)
{
    ESP_LOGW(TAG, "card gone: the run goes on unrecorded after %u rows",
             (unsigned)s_log.rows);
    (void)storage_fclose(s_log_file);
    s_log_file = NULL;
    log_remember();
    s_log_id[0] = '\0';
    atomic_store(&s_log_open_run, 0u);
}

/*
 * The tests' files, in USER LOG FOLDER: the AUTOMATIC TEST's CSV as
 * ATESTnnn.CSV under the folder's next number and its report as
 * ATESTnnn.TXT under the same number; a limit run's LIMITnnn.CSV and its
 * report LIMITnnn.TXT the same way, or the report alone when the run judged
 * no position.  The render loop hands the lines
 * over through s_test_q (servo_screen_test_peek()) and this task writes
 * them; with USER LOGS off the render loop hands over nothing.  The armed
 * bench's own log writes no row while a test runs (log_cadence_bench_run()),
 * so a test is one CSV.  One test file is open at a time: the CSV is closed
 * before the report is opened.
 */
QueueHandle_t s_test_q;           /**< render loop -> logger */
/* OPENs the render loop queued, and those this task has answered in
 * s_test_files (log_test_files()). */
atomic_uint s_test_opens_sent;
atomic_uint s_test_opens_done;
/* ENDs this task has taken: a run's file is closed and s_test_report set for
 * it once they match the ENDs the render loop queued (s_test_ends_sent,
 * panel_render.c). */
atomic_uint s_test_ends_done;
/* Whether the last run's report reached the card whole; set at its END. */
atomic_bool s_test_report;

/* The logger task's own. */
static FILE    *s_test_fp;  /**< The open test file, the CSV or the report. */
static int      s_test_num = -1;  /**< The open test file's run number, -1 for none. */
static bool     s_test_txt;      /**< s_test_fp is the report */
static log_prefix_t s_test_prefix; /**< the open run's writer            */
static unsigned s_test_lines;    /**< lines since the last commit */
/** @brief Whether the test's files had a failed write or close. */
static bool     s_test_failed;
static bool     s_test_txt_bad;  /**< a write or the close of the report failed */
static int      s_test_txt_err;  /**< errno of the report's open, 0 for none   */
static char     s_test_dir[CARD_RUN_DIR_MAX];   /**< the folder of the run's files */
/** @brief The servo the run files under, "" for none. */
static char     s_test_id[SERVO_ID_SIZE];
/** @brief The open test file's path, for the console lines. */
static char     s_test_path[RUN_PATH_MAX];
/** @brief The answer to the last OPEN, for the frame task.  Under
 *         s_dir_mux. */
static log_test_files_t s_test_files;

void log_test_files(log_test_files_t *out)
{
    taskENTER_CRITICAL(&s_dir_mux);
    *out = s_test_files;
    taskEXIT_CRITICAL(&s_dir_mux);
}

/**
 * @brief The open-file mark of the run's number: the number in a log folder,
 *        servo_run_mark() in a servo's.
 * @return 1 to 999 in a log folder, 1000 to 4999 in a servo's
 */
static unsigned test_mark(void)
{
    return (s_test_id[0] == '\0')
               ? (unsigned)s_test_num
               : servo_run_mark(servo_kind_of_prefix(s_test_prefix),
                                s_test_num);
}
/** @brief The lines written to the open test file. */
static unsigned s_test_count;
/** @brief A write to the open test file failed. */
static bool     s_test_file_bad;

/**
 * @brief Run @p number's file in the test folder as a path on the card:
 *        ATESTnnn.CSV, ATESTnnn.TXT, LIMITnnn.CSV, LIMITnnn.TXT,
 *        RUDDRnnn.CSV or RUDDRnnn.TXT; in a servo's folder
 *        `automatic test_NNN.csv` and the like.
 *
 * @param prefix  LOG_PREFIX_ATEST, LOG_PREFIX_LIMIT, LOG_PREFIX_RUDDR,
 *                LOG_PREFIX_NTEST or LOG_PREFIX_LOADR.
 * @param number  The run's number.
 * @param txt     true for the .TXT report, false for the CSV.
 * @param path    Receives the path.
 * @param n       Size of @p path, bytes.
 */
static void test_path(log_prefix_t prefix, int number, bool txt, char *path,
                      size_t n)
{
    char name[SERVO_NAME_SIZE];
    if (s_test_id[0] != '\0') {
        servo_run_name(name, sizeof(name), servo_kind_of_prefix(prefix),
                       number, txt);
    } else {
        log_name_build(name, sizeof(name), prefix, number, txt);
    }
    storage_path(s_test_dir, name, path, n);
}

/**
 * @brief Close the open test file, if any, and say so on the console with
 *        the lines it holds: "closed" when every write and the close went
 *        through, "closed short" otherwise.
 */
static void test_close(void)
{
    if (s_test_fp == NULL) {
        return;
    }
    bool bad = fflush(s_test_fp) != 0 || fsync(fileno(s_test_fp)) != 0;
    bad = (storage_fclose(s_test_fp) != 0) || bad;
    /* The CSV's final commit or close that failed is the run's card fault,
     * unless a write of the run failed before; the report's is not. */
    if (error_card_close_edge(bad, s_test_failed, s_test_txt)) {
        atomic_fetch_add(&s_card_faults, 1u);
    }
    /* This file's failure, not the run's: a CSV that failed does not make
     * a report written whole a bad one. */
    if (bad) {
        s_test_failed  = true;
        s_test_txt_bad = s_test_txt_bad || s_test_txt;
    }
    if (bad || s_test_file_bad) {
        ESP_LOGW(TAG, "%s closed short: a write or the close failed, "
                      "%u lines sent", s_test_path, s_test_count);
    } else {
        ESP_LOGI(TAG, "%s closed, %u lines", s_test_path, s_test_count);
    }
    s_test_fp = NULL;
    if (s_test_txt) {
        atomic_store(&s_test_open_txt, 0u);
    } else {
        atomic_store(&s_test_open_run, 0u);
    }
}

/**
 * @brief A run's OPEN: the folder's next number, as log_open() takes one.
 *
 * The file's path goes to the console as take_create() opens it,
 * "logging to ..."; a take that opens no file logs why.
 *
 * @param txt    true for a report alone (SERVO_TEST_OUT_OPEN_TXT, a limit
 *               run that judged no position): its LIMITnnn.TXT is opened
 *               under the number, and no CSV.  false for a CSV first, its
 *               report after it: the AUTOMATIC TEST's ATESTnnn.CSV, the
 *               limit run's LIMITnnn.CSV, AUTO's RUDDRnnn.CSV.
 * @param prefix The run's writer as the screen names it; LOG_PREFIX_ATEST
 *               for one that is none of LOG_PREFIX_LIMIT, LOG_PREFIX_RUDDR,
 *               LOG_PREFIX_NTEST (SERVO NODE > TEST) and LOG_PREFIX_LOADR
 *               (LOAD RUN, whose CSV has no report).
 * @param id     The servo the run took at its START, "" for none: its
 *               files go to `Servos/<id>` (servo_take.h).
 */
static void test_open(bool txt, log_prefix_t prefix, const char *id)
{
    test_close();
    s_test_num    = -1;
    s_test_txt    = txt;
    s_test_prefix = txt ? LOG_PREFIX_LIMIT
                  : (prefix == LOG_PREFIX_RUDDR || prefix == LOG_PREFIX_LIMIT
                     || prefix == LOG_PREFIX_NTEST
                     || prefix == LOG_PREFIX_LOADR)
                        ? prefix
                        : LOG_PREFIX_ATEST;
    s_test_lines  = 0u;
    s_test_failed = false;
    s_test_txt_bad = false;
    s_test_txt_err = 0;
    atomic_store(&s_test_report, false);
    int number = -1;
    s_test_id[0] = '\0';
    servo_id_t p;
    if (servo_id_parse(id, &p)
        && servo_id_folder(s_test_dir, sizeof(s_test_dir), p.text)) {
        memcpy(s_test_id, p.text, sizeof(s_test_id));
        folder_mark(LOG_FOLDER_USER, s_test_dir);
    } else {
        folder_take(LOG_FOLDER_USER, s_test_dir);
    }
    const log_take_t r = take(s_test_dir, s_test_id, s_test_prefix, txt,
                              &s_test_fp,
                              txt ? &s_test_open_txt : &s_test_open_run,
                              LOG_TAB_USER, &number);
    log_test_files_t f;
    memset(&f, 0, sizeof(f));
    f.state = -1;
    memcpy(f.dir, s_test_dir, sizeof(f.dir));
    f.mount = s_series_mount;  /* the take's (take()) */
    if (r == LOG_TAKE_OK) {
        s_test_num = number;
        test_path(s_test_prefix, number, txt,
                  s_test_path, sizeof(s_test_path));
        s_test_count = 0u;
        s_test_file_bad = false;
        f.state = 1;
        snprintf(f.name, sizeof(f.name), "%s",
                 strrchr(s_test_path, '/') + 1);
    } else {
        s_test_fp = NULL;
        ESP_LOGW(TAG, "no test file in %s (take %d); this test is not "
                      "recorded", s_test_dir, (int)r);
        /* A card that takes no file, for every other way to none. */
        take_alert(r, s_test_dir,
                   (r == LOG_TAKE_NO_CARD)
                       ? ui_card_text(storage_card_state(), UI_CARD_AT_TEST)
                   : (r == LOG_TAKE_UNREADABLE) ? TR(ALERT_CARD_SERVO_UNREADABLE)
                   : (r == LOG_TAKE_FULL && s_test_id[0] != '\0')
                       ? servo_full_text(servo_kind_of_prefix(s_test_prefix))
                       : TR(ALERT_CARD_SERVO_FULL));
    }
    taskENTER_CRITICAL(&s_dir_mux);
    s_test_files = f;
    taskEXIT_CRITICAL(&s_dir_mux);
    atomic_fetch_add(&s_test_opens_done, 1u);
}

/**
 * @brief One line from the render loop: an OPEN, an END, or a line of the
 *        open run's CSV or report.
 *
 * The report's ATESTnnn.TXT opens at its first line, after the CSV
 * closes, and its path goes to the console as it opens.
 *
 * @param l  The line.
 */
static void test_write(const test_line_t *l)
{
    if (l->kind == SERVO_TEST_OUT_OPEN
        || l->kind == SERVO_TEST_OUT_OPEN_TXT) {
        test_open(l->kind == SERVO_TEST_OUT_OPEN_TXT,
                  (log_prefix_t)l->prefix, l->text);
        return;
    }
    if (l->kind == SERVO_TEST_OUT_END) {
        test_close();
        /* The report is on the card when it was opened and nothing about
         * it failed: what the SERVO screen names, and only then. */
        atomic_store(&s_test_report,
                     s_test_num >= 0 && s_test_txt && !s_test_txt_bad);
        const char *short_of = ui_card_test_end_text(s_test_failed,
                                                     s_test_txt_err);
        if (s_test_num >= 0 && short_of != NULL) {
            control_alert(short_of);
        }
        if (s_test_num >= 0 && s_test_id[0] != '\0') {
            filed(s_test_id, servo_kind_of_prefix(s_test_prefix), s_test_num);
        }
        s_test_num = -1;
        atomic_fetch_add(&s_test_ends_done, 1u);
        return;
    }
    if (s_test_num < 0) {
        return;                         /* not recorded */
    }
    if (l->kind == SERVO_TEST_OUT_TXT && !s_test_txt) {
        /* The report follows the CSV: one file open at a time.  Its marker
         * is set before the CSV's goes, so the run stays open between. */
        atomic_store(&s_test_open_txt, test_mark());
        test_close();
        test_path(s_test_prefix, s_test_num, true, s_test_path,
                  sizeof(s_test_path));
        s_test_txt = true;
        s_test_count = 0u;
        s_test_file_bad = false;
        /* The CSV has the number.  A report of that number that came to the
         * card since stays as it is, and this one is not written: the END
         * says so (ui_card_test_end_text()), and SERVO names no report. */
        s_test_fp = storage_fopen_new(s_test_path);
        if (s_test_fp == NULL) {
            s_test_txt_err = (errno != 0) ? errno : EIO;
            s_test_txt_bad = true;
            atomic_store(&s_test_open_txt, 0u);
            ESP_LOGW(TAG, "cannot open %s: errno %d; the report is not "
                          "recorded", s_test_path, s_test_txt_err);
        } else {
            ESP_LOGI(TAG, "logging to %s", s_test_path);
        }
    }
    if (s_test_fp == NULL) {
        return;
    }
    bool bad = fputs(l->text, s_test_fp) < 0
               || fputc('\n', s_test_fp) == EOF;
    ++s_test_count;
    /* Committed as the run log is, every LOG_WRITER_FLUSH_ROWS lines. */
    if (++s_test_lines >= LOG_WRITER_FLUSH_ROWS) {
        s_test_lines = 0u;
        bad = fflush(s_test_fp) != 0 || fsync(fileno(s_test_fp)) != 0 || bad;
    }
    if (bad) {
        /* One look, at the run's first failure and not per line: a card
         * gone has its file closed now, as log_drop() closes a run's, and
         * a full one keeps it to the END, which says the files are
         * incomplete. */
        const bool first = !s_test_failed;
        if (error_card_csv_edge(bad, s_test_failed, s_test_txt)) {
            atomic_fetch_add(&s_card_faults, 1u);   /* the run's CSV */
        }
        s_test_failed  = true;
        s_test_file_bad = true;
        s_test_txt_bad = s_test_txt_bad || s_test_txt;
        if (first && storage_check() != CARD_STATE_MOUNTED) {
            test_close();
        }
    }
}

/* -------------------------------------------- the fault log (fault_log.h) */

/** @brief Whether log_note() holds the volume for its line. */
static bool s_note_held;
/** @brief Set from before the logger takes a queued line until the last
 *         one is written (log_fault_busy()). */
static atomic_bool s_note_writing;

bool log_fault_busy(void)
{
    return atomic_load(&s_note_writing)
           || (s_note_q != NULL && uxQueueMessagesWaiting(s_note_q) > 0u);
}

void log_fault_lock(void)
{
    if (s_note_mx != NULL) {
        (void)xSemaphoreTake(s_note_mx, portMAX_DELAY);
    }
}

void log_fault_unlock(void)
{
    if (s_note_mx != NULL) {
        (void)xSemaphoreGive(s_note_mx);
    }
}

/**
 * @brief fault_log.h's mounted hook: whether log_note() holds the volume.
 * @param ctx unused
 * @return true while it is held
 */
static bool note_mounted(void *ctx)
{
    (void)ctx;
    return s_note_held;
}

/** @brief "/sdcard/BENCH/RCBENCH.LOG" and the like: a path from the root. */
#define NOTE_PATH_MAX (sizeof(STORAGE_MOUNT_POINT) + CARD_DIR_MAX)

/**
 * @brief fault_log.h's size hook: the size of @p path in bytes.
 * @param ctx unused
 * @param path the file, a path from the card's root
 * @return the size, INT32_MAX for a larger file; FAULT_SIZE_NONE for no such
 *         file; FAULT_SIZE_UNREAD for a folder and a size that does not read
 */
static int32_t note_size(void *ctx, const char *path)
{
    (void)ctx;
    char full[NOTE_PATH_MAX];
    take_path(path, NULL, full, sizeof(full));
    /* storage_stat() rather than stat(): stat()'s 32-bit st_size reads a
     * file of 4GiB and more as a small one, which the cap would let grow. */
    storage_stat_t st;
    const esp_err_t err = storage_stat(full, &st);
    if (err != ESP_OK) {
        return (err == ESP_ERR_NOT_FOUND) ? FAULT_SIZE_NONE
                                          : FAULT_SIZE_UNREAD;
    }
    if (st.is_dir) {
        return FAULT_SIZE_UNREAD;    /* a folder holds the name */
    }
    /* INT32_MAX for a larger file, as fault_log.h's size() asks. */
    return (st.size > (uint64_t)INT32_MAX) ? INT32_MAX : (int32_t)st.size;
}

/**
 * @brief fault_log.h's remove hook: remove @p path; a missing file counts as
 *        removed.
 * @param ctx unused
 * @param path the file, a path from the card's root
 * @return true when no file has the name afterwards
 */
static bool note_remove(void *ctx, const char *path)
{
    (void)ctx;
    char full[NOTE_PATH_MAX];
    take_path(path, NULL, full, sizeof(full));
    return unlink(full) == 0 || errno == ENOENT;
}

/**
 * @brief fault_log.h's rename hook: rename @p from to @p to.
 * @param ctx unused
 * @param from the file, a path from the card's root
 * @param to its new path, which no file has
 * @return true when it was renamed
 */
static bool note_rename(void *ctx, const char *from, const char *to)
{
    (void)ctx;
    char a[NOTE_PATH_MAX];
    char b[NOTE_PATH_MAX];
    take_path(from, NULL, a, sizeof(a));
    take_path(to, NULL, b, sizeof(b));
    return rename(a, b) == 0;
}

/**
 * @brief fault_log.h's append hook: append @p line and a line feed.
 *
 * The file is opened and closed around the line, so that each line is on the
 * card before the next fault can happen.
 * @param ctx unused
 * @param path the file, a path from the card's root; created when missing
 * @param line the line, without its line feed
 * @return true when all of it was written and the file closed without an error
 */
static bool note_append(void *ctx, const char *path, const char *line)
{
    (void)ctx;
    char full[NOTE_PATH_MAX];
    take_path(path, NULL, full, sizeof(full));
    FILE *f = fopen(full, "a");
    if (f == NULL) {
        return false;
    }
    bool ok = fputs(line, f) >= 0;
    ok = (fputc('\n', f) != EOF) && ok;
    ok = (fclose(f) == 0) && ok;
    return ok;
}

/**
 * @brief One line to BENCH/RCBENCH.LOG, whatever AUTO LOGS says.
 * @param line The line, without its line feed.
 * @return FAULT_LOG_OK, or the reason the line was not written.
 */
static fault_log_t log_note(const char *line)
{
    static const fault_log_io_t io = {
        .ctx      = NULL,
        .mounted  = note_mounted,
        .make_dir = panel_card_make_dir,
        .size     = note_size,
        .remove   = note_remove,
        .rename   = note_rename,
        .append   = note_append,
    };
    bool rotated = false;
    log_fault_lock();
    s_note_held = storage_hold();
    const fault_log_t r = fault_log_note(&io, line, &rotated);
    if (s_note_held) {
        storage_release();
        s_note_held = false;
    }
    log_fault_unlock();
    if (rotated) {
        ESP_LOGI(TAG, "%s full at %u bytes, now %s", CARD_FAULT_LOG,
                 (unsigned)FAULT_LOG_CAP, CARD_FAULT_OLD);
    }
    if (r != FAULT_LOG_OK && r != FAULT_LOG_NO_CARD) {
        ESP_LOGW(TAG, "fault log line not written (%d)", (int)r);
    }
    return r;
}

/**
 * @brief This start's reset reason into the fault log, at the first card
 *        mounted (panel_start.h).
 */
static void start_note_serve(void)
{
    const char *line = panel_start_note(storage_mounted());
    if (line == NULL) {
        return;
    }
    atomic_store(&s_note_writing, true);
    const fault_log_t r = log_note(line);
    atomic_store(&s_note_writing, false);
    panel_start_noted(r == FAULT_LOG_OK, r == FAULT_LOG_NO_CARD);
}

/**
 * @brief Print every console report waiting on s_console_q, oldest first.
 *
 * On the logger, below the control task: the console's 50ms and more for
 * a report hold up the card here, not the safety line.  The report is
 * kept in static storage, not on this task's stack.
 */
void console_reports_print(void)
{
    static link_report_in_t r;
    while (s_console_q != NULL && xQueueReceive(s_console_q, &r, 0) == pdTRUE) {
        console_report_print(&r);
    }
}

/**
 * @brief Everything that touches the card.
 *
 * On the control task's core and below it in priority: the control task
 * blocks for CONTROL_PERIOD_MS (5ms) every pass and inside every receive
 * window of a link exchange, and this runs in those gaps.  It touches no
 * PSRAM, so it does not share bandwidth with the display's scan-out.
 *
 * @param arg Unused.
 */
void log_task(void *arg)
{
    (void)arg;

    for (;;) {
        log_row_t row;
        const bool got =
            (xQueueReceive(s_log_q, &row, pdMS_TO_TICKS(LOG_TICK_MS))
             == pdTRUE);

        /*
         * A row belongs to the run it was sampled in, and that is what
         * decides its file.  A row for a run this task has no file for
         * ends the run it does have open and starts one for that run --
         * which is what keeps two runs out of one file when the bench is
         * disarmed and armed again faster than a pass, whether or not this
         * task ever saw the level between them go down.
         *
         * A file is opened by the first row and never by the run's start, so
         * a run that produces no row leaves no empty CSV (comma-separated
         * values) file behind and costs the card nothing.
         */
        if (got && row.run != s_log_run_id) {
            if (s_log_run_id != 0u) {
                log_close();
            }
            log_open(row.run, row.kind, row.node_ports);
        }
        /*
         * A failed write latches the writer and every later row is rejected,
         * so the run stops being recorded at that point rather than at its
         * end.  Said on the edge, so the operator can stop and see to the
         * card while the run still means something -- and the edge is taken
         * around both calls that can fail, because a run whose rows have
         * paused fails at the commit and would otherwise be latched before
         * the next row could notice.
         */
        const bool was_failed = log_writer_failed(&s_log);

        if (got && s_log_file != NULL) {
            /* The row's event, CARD or the run's end, in its own cell. */
            char ev[LOG_EVENT_MAX];
            (void)log_event_format(&row.event, ev, sizeof(ev));
            log_writer_set_event(&s_log, ev);
            log_writer_set_node(&s_log, &row.node);
            log_writer_set_bus(&s_log, &row.bus);
            if (row.end) {
                (void)log_writer_event_row(&s_log, row.t_s);
            } else if (row.kind == LOG_RUN_SUPPLY) {
                (void)log_writer_supply_row(&s_log, row.t_s, &row.u.supply);
            } else if (row.kind == LOG_RUN_SERVO) {
                (void)log_writer_servo_row(&s_log, row.t_s, &row.u.bench,
                                           &row.rail, &row.servo);
            } else {
                (void)log_writer_row(&s_log, row.t_s, &row.u.bench);
            }
            s_log_last_row_ms = now_ms();
        }

        /* A run whose rows have stopped is committed anyway.  Not once the
         * writer has failed: the card is gone and an fsync a pass is work for
         * nothing. */
        if (s_log_file != NULL && !log_writer_failed(&s_log)
            && log_writer_pending(&s_log) > 0u
            && (uint32_t)(now_ms() - s_log_last_row_ms) >= LOG_QUIET_MS) {
            (void)log_writer_commit(&s_log);
        }

        if (error_card_rows_edge(s_log_file != NULL, was_failed,
                                 log_writer_failed(&s_log))) {
            /* An error of the run: the control task switches the bench
             * to SAFE and the supply off (card_faults_follow()). */
            atomic_fetch_add(&s_card_faults, 1u);
            control_alert(TR(ALERT_CARD_ROWS_PAST));
            /* One look, at the failure's edge and not per row: a card
             * taken out is let go now, a full one is kept to the end. */
            if (storage_check() != CARD_STATE_MOUNTED) {
                log_drop();
            }
        }

        /*
         * And the end of the run, which is the only thing the level decides.
         * The close waits for the queue: the rows sampled in front of the
         * run's end are still in it and they belong in this file.
         */
        if (s_log_run_id != 0u && atomic_load(&s_log_run_now) != s_log_run_id
            && uxQueueMessagesWaiting(s_log_q) == 0u) {
            log_close();
        }

        start_note_serve();
        /* Busy from before the first line is taken off the queue, so the
         * file manager never sees a line between the queue and the card
         * as none (log_fault_busy()). */
        char note[LOG_NOTE_MAX];
        if (uxQueueMessagesWaiting(s_note_q) > 0u) {
            atomic_store(&s_note_writing, true);
            while (xQueueReceive(s_note_q, note, 0) == pdTRUE) {
                (void)log_note(note);
            }
            atomic_store(&s_note_writing, false);
        }
        /* The link reports the control task handed over, printed. */
        console_reports_print();
        /* The servo test's lines, as many as wait. */
        test_line_t tl;
        while (xQueueReceive(s_test_q, &tl, 0) == pdTRUE) {
            test_write(&tl);
        }
        /* And the servo programmers' records and each programmer's file
         * request, when one waits. */
        kst_record_write();
        hitec_record_write();
/// @cond X_MACRO
#define PROG_CARD(name, NAME, panel, kind, wait) name##_card_serve();
        PROG_FAMILIES(PROG_CARD)
#undef PROG_CARD
/// @endcond
        /* And the settings backup's request, when one waits. */
        panel_sbk_card_serve();
        /* And PLANE's, when one waits. */
        panel_plane_card_serve();
        /* And the card's servo ids: the walk after a mount or a FILES
         * change, and a NEW ID's folder. */
        panel_servo_card_serve();
        /* And a balance solution's CSV row, when one waits. */
        panel_bal_card_serve();
        /* And the servo node's log rows, as many as wait. */
        panel_srvlog_card_serve();
        /* And RENAME LOG's request, when one waits: refused while any log
         * file is open, so a rename never meets a file this task writes. */
        log_rename_serve();
        /* And the printer files' RESCAN FILES and driver, when asked. */
        panel_prnfiles_serve();
        /* One pass done: a step a new build's trial waits for. */
        atomic_store(&s_trial_logger_ran, true);
    }
}

/**
 * @brief Whether a run's log, or a servo run's CSV or report, is open or
 *        about to be: a servo run under way, an OPEN queued for the logger
 *        and not yet answered, and the file from its open to its close,
 *        without a gap.
 */
bool panel_run_open(void)
{
    return atomic_load(&s_log_run_now) != 0u
           || atomic_load(&s_log_open_run) != 0u
           || atomic_load(&s_test_open_run) != 0u
           || atomic_load(&s_test_open_txt) != 0u
           || atomic_load(&s_srv_open_run) != 0u
           || atomic_load(&s_servo_testing)
           || atomic_load(&s_test_opens_sent)
                  != atomic_load(&s_test_opens_done);
}
