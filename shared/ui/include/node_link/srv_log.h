/**
 * @file
 * @brief The servo node's log, RSRVnnn.CSV: when one runs, what each row
 *        holds, and the gaps the window numbers show.  Pure C, under the
 *        host suite (test_srv_log); the SERVO NODE screen owns one
 *        (srvn_screen.h) and the panel's logger writes its rows
 *        (firmware/panel/main/panel_srvlog.c).
 *
 * When a log runs:
 *
 * - Auto: while the node is ARMED and AUTO LOGS is on (SETUP > SD CARD), in
 *   AUTO LOG FOLDER (BENCH/LOGS by default), as a SERVO or MOTOR run is.
 *   It ends when the node leaves ARMED, when AUTO LOGS goes off, at STOP
 *   LOG, and when the node goes (no linked node with a current frame).
 *   After STOP LOG or a card fault during an ARMED time, of an auto log or
 *   a manual one, that ARMED time stays without a log; the next ARMED time
 *   starts one.  ARMED is the state each window packet carries, so the
 *   windows of an ARMED time that arrive in one frame with the first SAFE
 *   window are all logged before the log ends.
 * - Manual: START LOG on SERVO NODE > LOG, in SAFE too, in USER LOG FOLDER
 *   (USER/LOGS by default), refused while USER LOGS is off.  It ends at
 *   STOP LOG and when the node goes.  An ARM while it runs starts no auto
 *   log beside it.
 *
 * One log at a time.  Each has an id; srv_log_level() is the id while it
 * runs and 0 otherwise, the level the logger follows: the first row of an
 * id opens its file, a level that moves off it closes the file once the
 * rows in front of the change are written.
 *
 * A row is one RCNODE_T_SRV_WIN, as the stream carries it: 20 rows a
 * second, or 10 when the stream runs at 10 packets a second.  Its cells,
 * separated by `;`:
 *
 * | Column | Content |
 * | --- | --- |
 * | `time (ms)` | the packet's arrival on the panel, from the log's first row |
 * | `window` | the node's packet number, modulo 65536 |
 * | `state` | the node's arm state: SAFE, ARMING, ARMED, CONFIRM |
 * | `s<k> source` | OFF, PASS, BENCH; empty while the IOmcu serves no PASS |
 * | `s<k> out (us)` | the last pulse out; empty for none, lost or DShot |
 * | `s<k> in (us)` | the last pulse in; empty for none or lost |
 * | `s<k> current (mA)` | the window's mean current; empty without samples |
 * | `s<k> max (mA)` | its highest current; empty without samples |
 * | `s<k> voltage (mV)` | the port's mean voltage; empty without samples |
 *
 * 3 columns and 6 for each of S1 to S9: 57.  A packet the radio lost has no
 * row: its window number is missing, and the log counts it in gaps (a step
 * of 2 to SRV_WIN_JUMP_MAX counts the numbers between).  A packet with the
 * number of the row before is not written.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "card_tree.h"
#include "log_name.h"
#include "rcnode.h"
#include "srv_win.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Columns of a row. */
#define SRV_LOG_COLS (3 + 6 * RCNODE_SRV_CH)

/** @brief Room for the header or a row, its line feed and terminator. */
#define SRV_LOG_LINE_MAX 1024u

/** @brief What started a log. */
typedef enum {
    SRV_LOG_BY_NONE = 0, /**< none runs */
    SRV_LOG_BY_ARM,      /**< the node's ARMED time, AUTO LOGS on */
    SRV_LOG_BY_USER,     /**< START LOG */
} srv_log_by_t;

/** @brief One row for the logger. */
typedef struct {
    uint32_t         id;    /**< the log's id */
    uint8_t          user;  /**< 1: USER LOG FOLDER; 0: AUTO LOG FOLDER */
    uint32_t         t_ms;  /**< the row's time from the log's first row */
    rcnode_srv_win_t win;   /**< the packet */
} srv_log_req_t;

/** @brief Where the rows go. */
typedef struct {
    /** @brief Queue one row; false when it was not taken (counted). */
    bool (*post)(void *ctx, const srv_log_req_t *r);
    /** @brief The log's level (srv_log_level()) changed to @p id: called
     *         before the first row of a new log is posted, so the logger
     *         never sees a row of a log whose level it does not hold yet;
     *         NULL none. */
    void (*level)(void *ctx, uint32_t id);
    void *ctx;  /**< passed to post and level */
} srv_log_io_t;

/** @brief The logger's word on a log's file. */
typedef enum {
    SRV_LOG_CARD_NONE = 0, /**< no word yet: no row reached the logger */
    SRV_LOG_CARD_OPEN,     /**< the file is open, rows go in */
    SRV_LOG_CARD_CLOSED,   /**< the file is closed whole */
    SRV_LOG_CARD_NO_CARD,  /**< no file: no card */
    SRV_LOG_CARD_FULL,     /**< no file: the folder or the card is full */
    SRV_LOG_CARD_NO_FILE,  /**< no file: the card refused the folder or
                                did not read */
    SRV_LOG_CARD_FAILED,   /**< a write failed: the file is short */
} srv_log_card_st_t;

/** @brief The logger's word, read by the screen each frame. */
typedef struct {
    uint32_t id;                    /**< the log it is about; 0 none */
    uint8_t  st;                    /**< srv_log_card_st_t */
    char     name[LOG_RUN_NAME_MAX]; /**< RSRVnnn.CSV once open */
    char     dir[CARD_DIR_MAX];     /**< its folder */
    unsigned mount;                 /**< the card's mount it is on */
    uint32_t rows;                  /**< rows written */
} srv_log_card_t;

/** @brief What the log follows, each frame. */
typedef struct {
    bool up;       /**< a linked node with a current frame and a stream */
    bool armed;    /**< the node is ARMED or switching to it */
    bool auto_on;  /**< AUTO LOGS */
    bool user_on;  /**< USER LOGS */
} srv_log_in_t;

/** @brief Why START LOG is refused. */
typedef enum {
    SRV_LOG_OK = 0,      /**< taken */
    SRV_LOG_NO_NODE,     /**< no node, or it sends no channels */
    SRV_LOG_USER_OFF,    /**< USER LOGS is off */
    SRV_LOG_RUNNING,     /**< a log runs */
} srv_log_why_t;

/** @brief The log's state, the frame task's. */
typedef struct {
    uint32_t       id;       /**< the newest log's id; 0 before the first */
    bool           on;       /**< it runs */
    srv_log_by_t   by;       /**< what started it */
    bool           held;     /**< this ARMED time takes no auto log */
    bool           was_armed; /**< the last step saw the node ARMED */
    uint32_t       told;     /**< the level last handed to io.level */
    bool           have_t0;  /**< t0_ms holds the first row's arrival */
    uint32_t       t0_ms;    /**< it */
    uint32_t       rows;     /**< rows handed to the logger */
    uint32_t       gaps;     /**< windows missing by number */
    uint32_t       dropped;  /**< rows the logger's queue refused */
    uint32_t       t_ms;     /**< the last row's time */
    bool           have_num; /**< last_num holds the last row's number */
    uint16_t       last_num; /**< it */
    srv_log_card_t card;     /**< the logger's last word on this id */
} srv_log_t;

/**
 * @brief No log, none before.
 * @param m The log; NULL does nothing.
 */
void srv_log_init(srv_log_t *m);

/**
 * @brief The frame's step: an auto log starts or ends, a log ends when the
 *        node goes.
 * @param m  The log.
 * @param in What it follows.
 */
void srv_log_step(srv_log_t *m, const srv_log_in_t *in);

/**
 * @brief START LOG: a manual log in USER LOG FOLDER.
 * @param m  The log.
 * @param in What it follows.
 * @return SRV_LOG_OK when it started; the reason otherwise.
 */
srv_log_why_t srv_log_start(srv_log_t *m, const srv_log_in_t *in);

/**
 * @brief STOP LOG: the running log ends; an ARMED time it ends in, of an
 *        auto log or a manual one, stays without another.
 * @param m The log; NULL does nothing.
 */
void srv_log_stop(srv_log_t *m);

/**
 * @brief One packet of the stream: a row while a log runs.
 * @param m  The log.
 * @param r  The packet with its arrival (srv_win_next()).
 * @param io Where the row goes.
 * @return true when a row was handed out.
 */
bool srv_log_take(srv_log_t *m, const srv_win_rec_t *r, const srv_log_io_t *io);

/**
 * @brief The logger's word: kept when it is about this log; a word of no
 *        file or a failed write ends the log.
 * @param m The log.  @param c The word.
 */
void srv_log_card(srv_log_t *m, const srv_log_card_t *c);

/**
 * @brief Hand the level to io.level when it changed since the last call.
 * @param m The log.  @param io Where it goes; NULL or a NULL level does
 *          nothing.
 */
void srv_log_tell(srv_log_t *m, const srv_log_io_t *io);

/**
 * @brief The level the logger follows: the running log's id, 0 for none.
 * @param m The log; NULL is 0.
 * @return The running log's id, 0 for none.
 */
uint32_t srv_log_level(const srv_log_t *m);

/**
 * @brief The header line, with its line feed.
 * @param buf Receives it.  @param n Its size, SRV_LOG_LINE_MAX.
 * @return Its length; 0 when it does not fit.
 */
size_t srv_log_header(char *buf, size_t n);

/**
 * @brief A row's line, with its line feed.
 * @param w    The packet.
 * @param t_ms The row's time, ms.
 * @param buf  Receives it.  @param n Its size, SRV_LOG_LINE_MAX.
 * @return Its length; 0 when it does not fit or for a NULL argument.
 */
size_t srv_log_row(const rcnode_srv_win_t *w, uint32_t t_ms, char *buf, size_t n);

/**
 * @brief The node's arm state as a row writes it.
 * @param state RCNODE_SRV_SAFE to RCNODE_SRV_ARM_ASK.
 * @return SAFE, ARMING, ARMED, CONFIRM; "" past them.
 */
const char *srv_log_state(uint8_t state);

#ifdef __cplusplus
}
#endif
