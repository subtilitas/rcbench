/**
 * @file panel_srvlog.h
 * @brief The servo node's log on the panel's card: the rows the SERVO NODE
 *        screen hands out (srv_log.h) cross from the frame task to the
 *        logger task, which writes RSRVnnn.CSV.
 *
 * The frame task posts one row per window packet into a queue of
 * SRVLOG_Q_LEN (40, 2s at 20 rows a second) and stores the log's level
 * (srv_log_level()) every frame.  The logger opens a file at the first row
 * of a new log id, in AUTO LOG FOLDER or USER LOG FOLDER under the folder's
 * next number (log_take_srv()), writes the header and the rows, commits
 * every 20 rows and after 1000ms without a row, and closes the file once
 * the level has left its id and the queue is empty.  A row the full queue
 * refuses is counted in the screen's log and not written.
 *
 * The card is handled as for a run's file: no card, a full folder or card,
 * and a folder the card refuses write no file and are said in the band; a
 * write or the close that fails is a card fault of the panel (an error:
 * every output SAFE and off) and said in the band; a card gone closes the
 * file at once.  The logger's word (srv_log_card_t) reaches the screen,
 * which ends a log without a file.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

/** @brief Rows in flight from the frame task to the logger. */
#define SRVLOG_Q_LEN 40

/** @brief Set up the queue and hand the screen its sink; at start-up. */
void panel_srvlog_start(void);

/** @brief Frame task, every frame after the screen took the node's view:
 *         the log's level for the logger. */
void panel_srvlog_frame(void);

/** @brief Logger task, every pass: the rows waiting, the commits, the
 *         close. */
void panel_srvlog_card_serve(void);
