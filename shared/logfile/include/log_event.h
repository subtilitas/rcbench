/**
 * @file
 * @brief The `event` column of a run's CSV (comma-separated values) file:
 *        what happened to the run at a row, as one word, or a word and an
 *        error's site.
 *
 * MOTOR, SERVO and SUPPL files carry the column after `source` and before
 * `info` (log_writer.h).  Its cell is empty on every row but these:
 *
 * | Cell | Row | Meaning |
 * | --- | --- | --- |
 * | `STOP` | the run's last | an operator's STOP ended the run: the panel's, or the bench's hardware stop button with SETUP > PANEL > Hardware stop ON (far_stop.h) |
 * | `ERROR <site>` | the run's last | an error shut the outputs down; the site names it (log_site_t) |
 * | `SAFE` | the run's last | a bench run ended by a switch to SAFE |
 * | `OFF` | the run's last | a supply run ended by its output switched off |
 * | `END` | the run's last | the run ended otherwise: AUTO LOGS switched off, or a switch to ARMED took the supply run's log |
 * | `CARD` | the first row after a gap | the logger's queue refused one or more rows before this row |
 *
 * The run's last row is a row of its own: its time and its event, every
 * other cell empty.  A STOP or an error that does not end the run (a
 * programming port that keeps the supply, say) is still the run's end word
 * when the run ends by a switch to SAFE or the output off: the first STOP
 * or error since the run's start is kept (log_event_run_t).
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The column's header. */
#define LOG_EVENT_HEAD "event"

/** @brief Bytes of the longest cell, terminator included: `ERROR WATCHDOG`
 *         is 14 characters. */
#define LOG_EVENT_MAX 20u

/** @brief What an event cell says. */
typedef enum {
    LOG_EVT_NONE = 0,  /**< an empty cell                                */
    LOG_EVT_STOP,      /**< an operator's STOP ended the run             */
    LOG_EVT_ERROR,     /**< an error shut the outputs down               */
    LOG_EVT_SAFE,      /**< a bench run ended by a switch to SAFE        */
    LOG_EVT_OFF,       /**< a supply run ended by its output off         */
    LOG_EVT_END,       /**< the run ended otherwise                      */
    LOG_EVT_CARD,      /**< rows were refused before this one            */
    LOG_EVT_KINDS      /**< the number of kinds */
} log_ev_kind_t;

/** @brief Where an error was found: the word after `ERROR`. */
typedef enum {
    LOG_SITE_NONE = 0,  /**< no site: `ERROR` alone                       */
    LOG_SITE_LIMIT,     /**< `LIMIT`: an INA3221 channel over its limit   */
    LOG_SITE_PROG5V,    /**< `PROG5V`: the programming ports' 5V missing
                             after an ON, or lost under it                */
    LOG_SITE_WATCHDOG,  /**< `WATCHDOG`: the IOmcu restarted by its
                             watchdog                                     */
    LOG_SITE_TOUCH,     /**< `TOUCH`: touch lost while an arm, a supply ON
                             or a PROG 5V ON was handed over              */
    LOG_SITE_SUPPLY,    /**< `SUPPLY`: a SUPPLY page event that is an
                             error                                        */
    LOG_SITE_TRIP,      /**< `TRIP`: the panel's CURRENT TRIP or VOLTAGE
                             TRIP                                         */
    LOG_SITE_READING,   /**< `READING`: the supply silent, or answering
                             without a reading                            */
    LOG_SITE_CARD,      /**< `CARD`: a write to the card failed           */
    LOG_SITE_PROG,      /**< `PROG`: a programmer's session fault         */
    LOG_SITE_DIAL,      /**< `DIAL`: the M5Stack Dial lost while ARMED    */
    LOG_SITE_NODE,      /**< `NODE`: the power node's readings lost       */
    LOG_SITE_LINK,      /**< `LINK`: the IOmcu refused the arm, went
                             quiet, or appeared under an armed bench; a
                             refusal with the heartbeat line open and
                             SETUP > PANEL > Hardware stop ON is `STOP`
                             (far_stop.h)                                 */
    LOG_SITE_RENDER,    /**< `RENDER`: the render loop stood still for
                             FRAME_WATCH_MS while an output was on        */
    LOG_SITE_COUNT
} log_site_t;

/** @brief One event: its kind and, for LOG_EVT_ERROR, its site. */
typedef struct {
    uint8_t kind;  /**< a log_ev_kind_t                                 */
    uint8_t site;  /**< a log_site_t; LOG_SITE_NONE but on LOG_EVT_ERROR */
} log_event_t;

/**
 * @brief The word of kind @p kind: `STOP`, `ERROR`, `SAFE`, `OFF`, `END`,
 *        `CARD`.
 * @param kind The kind.
 * @return The word; "" for LOG_EVT_NONE and a kind outside the table.
 */
const char *log_event_word(log_ev_kind_t kind);

/**
 * @brief The word of site @p site: `LIMIT` to `LINK`.
 * @param site The site.
 * @return The word; "" for LOG_SITE_NONE and a site outside the table.
 */
const char *log_site_word(log_site_t site);

/**
 * @brief The cell of event @p e into @p out: the kind's word, and for an
 *        error with a site a space and the site's word.
 * @param e   The event; NULL writes "".
 * @param out Receives the cell; always terminated when @p n > 0.
 * @param n   Bytes at @p out; LOG_EVENT_MAX takes every cell.
 * @return The cell's length; 0 for LOG_EVT_NONE and for a cell that does
 *         not fit, which leaves @p out "".
 */
size_t log_event_format(const log_event_t *e, char *out, size_t n);

/**
 * @brief Event @p cell read back: the kind by its first word, the site of
 *        an `ERROR` by its second.  Case counts; white space around the
 *        words is skipped.
 * @param cell The cell; NULL reads as "".
 * @param out  Receives the event; LOG_EVT_NONE for false.
 * @return true for a known word: an `ERROR` with an unknown site or none
 *         reads with LOG_SITE_NONE.  false for an empty cell and an
 *         unknown word.
 */
bool log_event_parse(const char *cell, log_event_t *out);

/**
 * @brief A run's events as the control task keeps them: the first STOP or
 *        error since the run's start, and a row the queue refused.
 *
 * first is written from any task (log_event_note()) and read and reset by
 * the control task: the kind in bits 0 to 7 and the site in bits 8 to 15 of
 * one atomic word, set by a compare-exchange from 0, so the first writer
 * wins whole and no reader sees a kind with another note's site.  gap is
 * the control task's alone.
 */
typedef struct {
    _Atomic uint_least16_t first; /**< kind | site << 8; 0 for none     */
    bool gap;  /**< a row was refused since the last one taken           */
} log_event_run_t;

/**
 * @brief A run starts: nothing kept.
 * @param r The run's events; NULL does nothing.
 */
void log_event_run_start(log_event_run_t *r);

/**
 * @brief A STOP (LOG_EVT_STOP) or an error (LOG_EVT_ERROR at @p site): kept
 *        when it is the run's first.  Any other kind is ignored.  Safe from
 *        any task and from beside log_event_run_start(): one
 *        compare-exchange, no wait.
 * @param r    The run's events; NULL does nothing.
 * @param kind LOG_EVT_STOP or LOG_EVT_ERROR.
 * @param site The error's site; LOG_SITE_NONE for a STOP.
 */
void log_event_note(log_event_run_t *r, log_ev_kind_t kind, log_site_t site);

/**
 * @brief The event of the run's next row: LOG_EVT_CARD after a row the
 *        queue refused, else none.
 * @param r The run's events; NULL gives none.
 * @return The event.
 */
log_event_t log_event_row(const log_event_run_t *r);

/**
 * @brief A row was offered to the queue: @p taken clears a gap, a refusal
 *        opens one.
 * @param r     The run's events; NULL does nothing.
 * @param taken true when the queue took the row.
 */
void log_event_posted(log_event_run_t *r, bool taken);

/**
 * @brief The kept event: the first STOP or error since the run's start.
 * @param r The run's events; NULL for none.
 * @return The event; LOG_EVT_NONE for none.
 */
log_event_t log_event_first(const log_event_run_t *r);

/**
 * @brief The event of the run's last row.
 *
 * With @p outputs_off (a bench run's bank disarmed, a supply run's output
 * off) the kept STOP or error, else LOG_EVT_SAFE for a bench run and
 * LOG_EVT_OFF for a supply run.  Without it LOG_EVT_END: the run ended with
 * its outputs on.
 * @param r           The run's events; NULL keeps none.
 * @param bench_run   true for a MOTOR or SERVO run, false for a supply run.
 * @param outputs_off true when the run's outputs are off.
 * @return The event.
 */
log_event_t log_event_run_end(const log_event_run_t *r, bool bench_run,
                              bool outputs_off);

#ifdef __cplusplus
}
#endif
