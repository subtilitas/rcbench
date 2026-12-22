/**
 * @file
 * @brief Why the panel started: the word and the line for the fault log
 *        BENCH/RCBENCH.LOG, the alert for a start after a fault, and when
 *        the line is written.
 *
 * The firmware translates the ESP32-P4's reset reason (esp_reset_reason())
 * into start_reason_t.  Every start gives one line, a power-on included: a
 * power cut and a firmware fault are told apart by it alone.  The reason is
 * all there is: no stack, no address, no memory.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What reset the panel. */
typedef enum {
    START_UNKNOWN = 0,    /**< the chip gives no reason it knows          */
    START_POWER_ON,       /**< power applied                              */
    START_RESET_PIN,      /**< the chip's reset input                     */
    START_SOFTWARE,       /**< a restart the firmware asked for           */
    START_PANIC,          /**< an exception or an abort                   */
    START_INT_WATCHDOG,   /**< an interrupt held a core too long          */
    START_TASK_WATCHDOG,  /**< a task held a core too long                */
    START_WATCHDOG,       /**< a hardware watchdog, no more is known      */
    START_CPU_LOCKUP,     /**< an exception inside an exception           */
    START_BROWNOUT,       /**< the supply fell under the detector's level */
    START_POWER_GLITCH,   /**< the power glitch detector                  */
    START_DEEP_SLEEP,     /**< the end of a deep sleep                    */
    START_USB,            /**< the USB peripheral, as a flash tool does   */
    START_JTAG,           /**< a debugger                                 */
    START_EFUSE,          /**< an eFuse error                             */
    START_REASON_COUNT    /**< the number of reasons                      */
} start_reason_t;

/** @brief Bytes that hold the longest line of start_reason_line() for a
 *         version of up to 40 characters. */
#define START_REASON_LINE 128u

/** @brief Writes of the line tried on a mounted card before it is dropped. */
#define START_NOTE_TRIES 3u

/** @brief The line owed to the fault log since the start. */
typedef struct {
    bool    done;   /**< written, or dropped after START_NOTE_TRIES       */
    uint8_t tries;  /**< writes that failed on a mounted card             */
} start_note_t;

/**
 * @brief The reason as one word, the same in every language: `PANIC`.
 *
 * @param r  The reason.
 * @return The word; `UNKNOWN` for a value outside the list.
 */
const char *start_reason_word(start_reason_t r);

/**
 * @brief The fault log's line, without a line feed:
 *        `t=3s panel start: reset=PANIC firmware=0.25.0`.
 *
 * @param r         The reason.
 * @param version   The running firmware's version; NULL reads `?`.
 * @param uptime_s  Seconds since the start, as the log's other lines carry.
 * @param out       Receives the line, NUL-terminated and cut to fit.
 * @param n         Size of @p out in bytes; START_REASON_LINE holds it.
 */
void start_reason_line(start_reason_t r, const char *version,
                       uint32_t uptime_s, char *out, size_t n);

/**
 * @brief The alert for a start after a fault, in the language showing: a
 *        fault of the firmware, or of the supply.
 *
 * @param r    The reason.
 * @param out  Receives the alert, NUL-terminated and cut to fit; "" without
 *             one.
 * @param n    Size of @p out in bytes; UI_ALERT_MAX holds it.
 * @return false for a start nobody has to be told about: a power-on, a
 *         restart that was asked for, a tool, or no known reason.
 */
bool start_reason_alert(start_reason_t r, char *out, size_t n);

/**
 * @brief Whether the line is to be written now.
 *
 * @param s        The line owed.
 * @param mounted  A card is mounted.
 * @return true on a mounted card while the line is owed.
 */
bool start_note_due(const start_note_t *s, bool mounted);

/**
 * @brief Takes the outcome of a write.
 *
 * A write that found no card (taken out since start_note_due()) leaves the
 * line owed and counts no try.
 *
 * @param s        The line owed.
 * @param written  The line is on the card.
 * @param no_card  No card was mounted at the write.
 */
void start_note_took(start_note_t *s, bool written, bool no_card);

#ifdef __cplusplus
}
#endif
