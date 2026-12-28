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

/** @brief What a start is told by. */
typedef struct {
    start_reason_t reason;  /**< why                                      */
    uint32_t raw;           /**< the boot ROM's reset reason, as it is    */
    /** @brief The reason is the start's before this one, which the panel
     *         left by its one restart for a radio that failed. */
    bool     radio_restart;
} start_info_t;

/**
 * @brief The start's reason in RAM that a software restart keeps and a
 *        power-up leaves as the cells come up; kept until it is logged.
 */
typedef struct {
    uint32_t magic;   /**< START_KEEP_MAGIC while a reason is kept        */
    uint32_t reason;  /**< a start_reason_t                               */
    uint32_t raw;     /**< start_info_t.raw                               */
    uint32_t check;   /**< ~(magic ^ reason ^ raw)                        */
} start_keep_t;

/** @brief start_keep_t's magic: "strt" in ASCII. */
#define START_KEEP_MAGIC 0x73747274uL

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
 * An UNKNOWN reason carries the boot ROM's own, `reset=UNKNOWN rom=0x1F`.
 * A reason kept over the restart for the radio says so,
 * `reset=PANIC then=RADIO_RESTART`.
 *
 * @param s         What the start is told by.
 * @param version   The running firmware's version; NULL reads `?`.
 * @param uptime_s  Seconds since the start, as the log's other lines carry.
 * @param out       Receives the line, NUL-terminated and cut to fit.
 * @param n         Size of @p out in bytes; START_REASON_LINE holds it.
 */
void start_reason_line(const start_info_t *s, const char *version,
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
 * @brief The reason this start is told by, at its beginning: its own, or
 *        after the panel's restart for its radio the kept one of the start
 *        before, when that was not logged.
 *
 * What is told is kept in @p k from here on, so that restart cannot lose it.
 *
 * @param k              The kept reason.
 * @param own            This start's reason; a software restart only can
 *                       follow a kept one.
 * @param raw            The boot ROM's reset reason of this start.
 * @param radio_restart  This is the start after the restart for the radio.
 * @return What the start is told by.
 */
start_info_t start_keep_begin(start_keep_t *k, start_reason_t own,
                              uint32_t raw, bool radio_restart);

/**
 * @brief The reason is logged: nothing is kept any more.
 *
 * @param k  The kept reason.
 */
void start_keep_clear(start_keep_t *k);

/**
 * @brief Whether the alert found at the start goes to the band now.
 *
 * It waits for the splash to end, and then for an alert the band shows
 * already, raised during the splash: the band holds one, and the later one
 * replaces it.
 *
 * @param waiting    The start's alert is still to be shown.
 * @param on_splash  The splash shows.
 * @param showing    ui_router_alert_number(): 0 with no alert on the band.
 * @return true when the alert found at the start goes to the band now.
 */
bool start_alert_due(bool waiting, bool on_splash, uint32_t showing);

/**
 * @brief Shows the line found at the start: the green band for a success,
 *        such as an update kept, the alert's red for everything else.
 * @param text the line
 * @param good it reports a success
 */
void start_note_show(const char *text, bool good);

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
