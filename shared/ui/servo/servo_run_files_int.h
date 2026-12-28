/**
 * @file
 * @brief The files of SERVO's three runs, as their cards and the runs see
 *        them (servo_run_files.c).
 *
 * TEST, LIMIT RUN and RUDDER AUTO each hand their lines to the card writer
 * through an outbox and learn from its answers what became of them.  The
 * answers are static in servo_run_files.c, one entry a run, by PEEK_*.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "card_tree.h"
#include "servo_name.h"

/** @brief What the card writer answered for one run. */
typedef struct {
    bool     off;    /**< USER LOGS was off at its start: no file        */
    int      number; /**< its files' number; 0 not yet, -1 none          */
    bool     report; /**< the card took its .TXT whole                   */
    /** @brief The mount the number came on: GRAPH opens the file on that
     *  card only (servo_graph_key.c). */
    unsigned mount;
    /** @brief The folder the logger wrote the file to: USER LOG FOLDER as
     *  it stood, or the servo's `Servos/<id>`.  GRAPH reads the run's file
     *  there, whatever the setting says since. */
    char     dir[CARD_RUN_DIR_MAX];
    /** @brief The run's CSV, or its lone report, as the logger named it;
     *  "" until the answer (servo_screen_test_files_at()). */
    char     name[SERVO_NAME_SIZE];
} svs_run_file_t;

/** @brief No run has a file and the logger owes nothing: the screen's
 *         start. */
void svs_run_files_reset(void);
/** @brief A run starts: no number and no report yet, and USER LOGS on
 *         SETUP > SD CARD as it stands now, so the run writes its files or
 *         none, never half of them.  @param peek its PEEK_* slot */
void svs_run_file_begin(uint8_t peek);
/** @brief The files of a run.  @param peek its PEEK_* slot
 *  @return what the card writer answered for it */
const svs_run_file_t *svs_run_file(uint8_t peek);
/** @brief The logger has an OPEN or an END of the last run not answered yet
 *         (servo_screen_test_logger_busy()).  @return true while it has */
bool svs_logger_busy(void);
/** @brief A run's lines or its END wait in an outbox, or the logger has an
 *         answer of it open: no run starts.  @return true while so */
bool svs_run_files_busy(void);
