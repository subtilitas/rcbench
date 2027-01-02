/**
 * @file
 * @brief panel_log.c: the logger task, the run log, the fault log and a servo
 *        test's files.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

#include "bench_state.h"
#include "card_tree.h"
#include "fm_logname.h"
#include "log_cadence.h"
#include "log_event.h"
#include "log_bus.h"
#include "log_node.h"
#include "log_take.h"
#include "log_writer.h"
#include "servo_id.h"
#include "servo_name.h"
#include "servo_take.h"
#include "settings.h"
#include "supply.h"

/**
 * @brief Whether a run's log or a servo run's files are open or about to be.
 * @return true while one is
 */
bool panel_run_open(void);

/**
 * @brief Files the logger has created since the start.
 *
 * Written by the logger task, read by the render loop; atomic.  Counted after
 * s_card_written_tab is stored.
 */
extern atomic_uint s_card_written;

/**
 * @brief The LOGS tab of the last file created (log_viewer_tab_t).
 *
 * Written by the logger task, read by the render loop; atomic.
 */
extern atomic_int s_card_written_tab;

/**
 * @brief One level of a folder of the card (card_make_fn, card_tree.h): the
 *        logs', the fault log's and the servo files' folders are made with
 *        it.
 * @param ctx unused
 * @param level the folder to make, a path from the card's root
 * @return the result of making the folder; CARD_DIR_OK for one that exists
 */
card_dir_t panel_card_make_dir(void *ctx, const char *level);

/* A run is one arming of the bench, or one switch-on of the supply's output
 * while the bench is not armed; log_run_kind_t and the rule of which run
 * the log records are in log_cadence.h.  One run is one file, and a file
 * holds one kind of row, so its header names every column it has.  All
 * runs are written to AUTO LOG FOLDER, none while AUTO LOGS is off. */

/**
 * @brief The two folders SETUP > SD CARD names, AUTO LOG FOLDER and USER LOG
 *        FOLDER.
 */
typedef enum {
    LOG_FOLDER_AUTO = 0,  /**< AUTO LOG FOLDER: the runs            */
    LOG_FOLDER_USER,      /**< USER LOG FOLDER: the tests' CSVs     */
    LOG_FOLDERS           /**< how many folders there are           */
} log_folder_t;

/**
 * @brief The folder the next file of @p kind is written to: one
 *        card_folder_check() takes (card_folder_use()).  Called by the text
 *        observer on app_main; the logger reads it at each take, so a file
 *        open stays where it is and the next one is numbered in the new
 *        folder.
 * @param kind which folder the setting names
 * @param dir a folder card_folder_check() takes, a path from the card's root
 */
void log_set_folder(log_folder_t kind, const char *dir);

/**
 * @brief DUT NAME or RUN NOTE as the settings now hold it, for the `info`
 *        cell of the next bench run's file (run_info_bench()).  Called by
 *        the text observer on app_main; other strings are ignored.
 * @param id   SET_TEXT_DUT_NAME or SET_TEXT_RUN_NOTE
 * @param text the string in force
 */
void log_set_run_text(setting_text_id_t id, const char *text);

/**
 * @brief The active servo (servo_active.h) as the frame task last copied
 *        it, for a SERVO run's file: a run armed from SERVO with a servo
 *        active files into `Servos/<id>/servo run_NNN.csv` and carries the
 *        `id` key.  Called on the frame task when the active servo changes.
 * @param id the id; NULL or "" for none
 */
void log_set_run_servo(const char *id);

/**
 * @brief Run @p run of kind @p kind starts: a SERVO run takes the servo
 *        log_set_run_servo() last named, kept for that run's file whatever
 *        is set after (servo_bind_t).  Called on the control task before
 *        the run's level goes up.
 * @param run  the run's number
 * @param kind its kind
 */
void log_bind_run(uint32_t run, log_run_kind_t kind);

/** @brief The last run whose files in a servo's folder the logger closed. */
typedef struct {
    unsigned     count;              /**< runs filed since power-on       */
    char         id[SERVO_ID_SIZE];  /**< its servo                       */
    servo_kind_t kind;               /**< its kind                        */
    int          number;             /**< its number, 0 to 999            */
} log_filed_t;

/**
 * @brief The last run filed in a servo's folder, read as one; the frame
 *        task hands it to servo_trend_filed().
 * @param out takes it
 */
void log_filed(log_filed_t *out);

/**
 * @brief Name time() as the clock of every run's date (log_info_set_clock()):
 *        called once on app_main before the tasks that start runs.
 */
void log_clock_start(void);

/**
 * @brief The open markers and the folder each was opened in, read as one, for
 *        the viewer's card_busy(): @p run_dir and @p test_dir take
 *        CARD_RUN_DIR_MAX bytes and @p marks points into them.
 * @param marks takes the open markers; points into @p run_dir and @p test_dir
 * @param run_dir takes the folder the automatic log's run was opened in,
 *        CARD_RUN_DIR_MAX bytes
 * @param test_dir takes the folder a test's files were opened in,
 *        CARD_RUN_DIR_MAX bytes
 */
void log_open_marks(log_marks_t *marks, char *run_dir, char *test_dir);

/**
 * @brief The MOTOR run log the logger closed last since power-on: its
 *        folder, its name now and the mount it was written on; name "" for
 *        none.  Any task.
 * @param out  takes the record
 */
void log_last_motor(fm_logname_t *out);

/**
 * @brief The SUPPLY run log the logger closed last since power-on, as
 *        log_last_motor() gives the MOTOR one; name "" for none.  Any task.
 * @param out  takes the record
 */
void log_last_suppl(fm_logname_t *out);

/**
 * @brief The MOTOR log closed last carries @p name now: RENAME LOG renamed
 *        it.  The logger task's.
 * @param name  its new name
 */
void log_last_motor_named(const char *name);

/**
 * @brief Whether the logger may write a fault log line now: one queued in
 *        s_note_q, or under way.  The file manager's bench reads it
 *        (fm_bench_t.fault_busy).
 * @return true while a line waits or is written
 */
bool log_fault_busy(void);

/**
 * @brief Take the fault log's lock, which the logger holds across each
 *        line's open, write and close.  The file manager holds it across an
 *        unlink and a rename: FatFs runs without its file lock
 *        (CONFIG_FATFS_FS_LOCK 0) and removes a file open for append.
 *        Neither holder takes another lock under it.
 */
void log_fault_lock(void);

/** @brief Give the fault log's lock back. */
void log_fault_unlock(void);

/**
 * @brief One sample on its way to the card, filled by the control task.
 *
 * It carries which run it belongs to, because that is the only thing that
 * says which file it goes in: a disarm and an arm inside one pass of the
 * logger would otherwise put two runs in one file, with a time column that
 * goes backwards halfway down.
 */
typedef struct {
    uint32_t       run;      /**< the run the row was sampled in */
    float          t_s;      /**< the row's time since the run's start, s */
    log_run_kind_t kind;     /**< which of the two below: SUPPLY's or the
                                  bench's, for SERVO and MOTOR */
    union {
        bench_state_t  bench;   /**< a SERVO or MOTOR run's sample */
        supply_state_t supply;  /**< a supply run's sample */
    } u;                     /**< the sample, by kind */
    /** @brief The supply's reading and the run's totals of it, on a SERVO
     *         run's row that carries the sample; all 0 on any other row. */
    log_rail_t     rail;
    /** @brief The pulse and angle, on the same rows as rail. */
    log_servo_t    servo;
    /** @brief The run's servo node ports with columns in its file
     *         (log_node.h), bit k for S<k+1>, on every bench row: the
     *         first row opens the file with them.  0 for none. */
    uint16_t       node_ports;
    /** @brief The node's window this row carries (have false for none). */
    log_node_t     node;
    log_bus_t      bus;      /**< the telemetry sensor (log_bus.h) */
    /** @brief The row's `event` cell (log_event.h): CARD after a row the
     *         queue refused, the run's end on its end row. */
    log_event_t    event;
    /** @brief The run's end row: its time and event alone
     *         (log_writer_event_row()); the sample is unused. */
    bool           end;
} log_row_t;

/**
 * @brief Sixty-four rows is 3.2s of run at PANEL_SAMPLE_HZ, against the 250ms
 *        an SD card may take over one write: a card that pauses costs no
 *        rows.
 */
#define LOG_Q_LEN      64

/* The report link_report() writes to the card, and how many may be in
 * flight.  The report is made every 5s at its fastest. */
/** @brief Capacity of one report link_report() writes to the card, bytes. */
#define LOG_NOTE_MAX   208

/** @brief Reports in flight, the depth of the queue to the logger. */
#define LOG_NOTE_Q_LEN 4

/** @brief The console reports link_report() hands the logger to print,
 *         10s of them at the 5s cadence: up to 7 lines of up to 167
 *         characters each, 50ms and more on the UART (universal
 *         asynchronous receiver-transmitter) console, which would
 *         otherwise stall the task that beats the safety line.  A full
 *         queue is printed where it is made: no line is dropped. */
#define CONSOLE_Q_LEN 2

/** @brief The longest line of a run's files the logger takes, terminator
 *         included: SERVO's (SERVO_TEST_LINE_MAX, 451) and SERVO NODE >
 *         TEST's (SNT_LINE_MAX, 576, the CSV header of 9 channels). */
#define TEST_LINE_MAX 576u

/** @brief One line of a servo test's files, render loop -> logger. */
typedef struct {
    uint8_t kind;                        /**< a servo_test_out_t */
    uint8_t prefix;                      /**< an OPEN's log_prefix_t */
    char    text[TEST_LINE_MAX];        /**< The line's text; an OPEN's is
                                             the active servo's id, "" for
                                             none */
} test_line_t;

/**
 * @brief Depth of the queue of a servo test's lines, render loop to logger.
 */
#define TEST_Q_LEN 24

/**
 * @brief The run log's rows, log_row_t, LOG_Q_LEN deep.
 *
 * Queue, made before the tasks start: the control task sends, the logger task
 * takes; a row that finds it full is dropped.
 */
extern QueueHandle_t s_log_q;

/**
 * @brief The fault log's lines, LOG_NOTE_Q_LEN deep.
 *
 * Queue, made before the tasks start: the control task sends, the logger task
 * takes.
 */
extern QueueHandle_t s_note_q;

/**
 * @brief The console reports, link_report_in_t, CONSOLE_Q_LEN deep.
 *
 * Queue, made before the tasks start: the control task sends, the logger task
 * takes.
 */
extern QueueHandle_t s_console_q;

/** @brief The logger prints every console report waiting (panel_log.c). */
void console_reports_print(void);

/**
 * @brief The fault log's lock (log_fault_lock()).
 *
 * Mutex, made before the tasks start; any task takes it.
 */
extern SemaphoreHandle_t s_note_mx;

/**
 * @brief A servo test's lines, test_line_t, TEST_Q_LEN deep.
 *
 * Queue, made before the tasks start: the render loop sends, the logger task
 * takes.
 */
extern QueueHandle_t s_test_q;

/**
 * @brief The run being recorded, or 0: a level, which the logger follows.
 *
 * Written by the control task, read by the logger task and the render loop;
 * atomic.
 */
extern atomic_uint s_log_run_now;

/**
 * @brief OPENs of a servo test's files the render loop queued.
 *
 * Written by the render loop, read by the render loop; atomic.
 */
extern atomic_uint s_test_opens_sent;

/**
 * @brief OPENs the logger has answered (log_test_files()).
 *
 * Written by the logger task, read by the render loop; atomic.
 */
extern atomic_uint s_test_opens_done;

/**
 * @brief ENDs the logger has taken.
 *
 * Written by the logger task, read by the render loop; atomic.
 */
extern atomic_uint s_test_ends_done;

/**
 * @brief The logger's answer to the last OPEN: where the run's file went
 *        (servo_take.h), read as one.  Its state is 1 once a file is open,
 *        -1 when the run is not recorded.
 * @param out takes it
 */
void log_test_files(log_test_files_t *out);

/**
 * @brief The logger task: the servo node's RSRVnnn.CSV opened into @p fp
 *        in USER LOG FOLDER (@p user) or AUTO LOG FOLDER under the folder's
 *        next number, s_srv_open_run set to it; a take that writes no file
 *        is said in the band as a run's is.
 * @param user    The manual log's folder, else the auto log's.
 * @param fp      Receives the file.
 * @param number  Receives its number.
 * @param dir     Receives its folder (CARD_DIR_MAX).
 * @param mount   Receives the mount it is on.
 * @return LOG_TAKE_OK, or why there is no file.
 */
log_take_t log_take_srv(bool user, FILE **fp, int *number, char *dir,
                        unsigned *mount);

/** @brief The logger task: the servo node's log is closed: its mark goes. */
void log_srv_closed(void);

/**
 * @brief Whether the last run's report reached the card whole; set at its END.
 *
 * Written by the logger task, read by the render loop; atomic.
 */
extern atomic_bool s_test_report;

/* The runlog task: every fopen, fwrite, fsync and fclose on the card. */
void log_task(void *arg);

/**
 * @brief Card writes that failed during a run, counted at each failure's edge.
 *
 * Written by the logger task, read by the control task; atomic.
 */
extern atomic_uint s_card_faults;
