/**
 * @file
 * @brief What the band's supply chip says of each supply output: off, on
 *        with its voltage, or not known.
 *
 * Follows the IOmcu's own word on an output, not what the panel asked.
 * Four rules:
 * - A supply whose reads stop is not known: never off because nothing
 *   answers.  Off again only once a read shows it off.
 * - An output that was on stays on for as long as a programming port's power
 *   cycle has it off, BAND_SUPPLY_CYCLE_MS at most, unless a STOP, an error
 *   or an OFF came since the port took the supply: the IOmcu lets no session
 *   switch it on again after one, so a read that shows it off is off.
 * - The voltage moves in steps of 100mV and only once it is
 *   BAND_SUPPLY_HYST_MV or more from the one shown, so a reading between two
 *   steps does not repaint the band at every sample.
 * - One lost read is bridged where the source asks for it (grace_ms).
 *
 * Pure C: no clock, no link, no drawing.  One task steps a tracker.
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

/** @brief The longest a port's power cycle has an output off, ms: the
 *         longest off time a session takes, 10,000ms (LINK_ESC_OFF_MS_MAX),
 *         and 3000ms for the supply to read on again
 *         (LINK_HITEC_SUPPLY_MS). */
#define BAND_SUPPLY_CYCLE_MS 13000u
/** @brief How far a reading is from the voltage shown before the chip
 *         follows it, mV. */
#define BAND_SUPPLY_HYST_MV  70u

/** @brief The supplies the chip tells, in the order it names them. */
typedef enum {
    BAND_SUPPLY_MAIN = 0, /**< the SUPPLY screen's: the PD mini or the model */
    BAND_SUPPLY_PROG5V,   /**< the programming ports' own 5V (PROG_SUPPLY)   */
    BAND_SUPPLY_NODE,     /**< the servo node's rail                        */
    BAND_SUPPLY_COUNT
} band_supply_id_t;

/** @brief What is known of an output. */
typedef enum {
    BAND_SUPPLY_OFF = 0,  /**< off, or no such supply */
    BAND_SUPPLY_ON,       /**< on, or may be */
    BAND_SUPPLY_UNKNOWN,  /**< its reads stopped */
} band_supply_state_t;

/** @brief One output as the band shows it. */
typedef struct {
    uint8_t  state;    /**< band_supply_state_t */
    bool     nominal;  /**< mv is the converter's fixed voltage, not a reading */
    uint16_t mv;       /**< the voltage in steps of 100mV; meaningless unless
                            has_mv */
    bool     has_mv;   /**< mv is known */
    bool     off_read; /**< nothing of this output can be on, as read
                            (band_supply_in_t.off_known); the chip does not
                            show it */
} band_supply_t;

/** @brief One pass's facts of an output. */
typedef struct {
    bool     fitted;    /**< there is such a supply; false forgets it */
    bool     fresh;     /**< a read within the source's limit answered */
    bool     due;       /**< reads should answer now: without one an output
                             last read off is not known either */
    bool     on;        /**< the read shows the output on, or possibly on */
    bool     off_known; /**< the source knows that nothing of this output is
                             on or about to come on, or that there is no such
                             supply; false wherever it does not know */
    bool     port;      /**< the read shows a programming port holding it */
    bool     has_mv;    /**< mv is a reading within its limit, or nominal */
    bool     nominal;   /**< mv is the converter's fixed voltage */
    uint16_t mv;        /**< the output's voltage, mV */
    uint16_t grace_ms;  /**< how long the last state stands without a read */
    uint16_t settle_ms; /**< how long off_known has to hold before the output
                             is off as read */
    uint32_t offs;      /**< the panel's OFFs, errors and stops, counted
                             modulo 2^32 */
} band_supply_in_t;

/** @brief A tracker's state; zeroed is its start. */
typedef struct {
    band_supply_t out;       /**< what the chip shows */
    uint32_t      read_ms;   /**< when a fresh read was last taken */
    uint32_t      on_ms;     /**< when a read last showed the output on */
    uint32_t      offs;      /**< `offs` as the port took the supply */
    bool          port;      /**< the last fresh read showed a port's hold */
    bool          seen;      /**< read_ms is set */
    bool          fitted;    /**< the last facts had such a supply */
    bool          settling;  /**< off_known holds since known_ms */
    uint32_t      known_ms;  /**< when off_known began to hold */
} band_supply_track_t;

/**
 * @brief Take one pass's facts.
 * @param t      the tracker; nothing for NULL
 * @param in     the facts; nothing for NULL
 * @param now_ms the time, ms, its wrap allowed
 */
void band_supply_step(band_supply_track_t *t, const band_supply_in_t *in,
                      uint32_t now_ms);

/**
 * @brief An output in one word, for a store between two tasks.
 * @param s the output; NULL reads off
 * @return the word; 0 is off without a read of it
 */
uint32_t band_supply_pack(const band_supply_t *s);

/**
 * @brief The output of a word band_supply_pack() made.
 * @param word the word
 * @return the output
 */
band_supply_t band_supply_unpack(uint32_t word);

/** @brief How much of its text the chip has room for. */
typedef enum {
    BAND_SUPPLY_FULL = 0, /**< every voltage and the word: `7.4V+5V ON` */
    BAND_SUPPLY_SHORT,    /**< without the word: `7.4V+5V` */
    BAND_SUPPLY_LEAST,    /**< the highest voltage, `+` for more: `7.4V+` */
    BAND_SUPPLY_FORMS     /**< how many forms there are */
} band_supply_form_t;

/**
 * @brief Whether any output is on or not known: the chip shows.
 * @param s the outputs, BAND_SUPPLY_COUNT of them, or NULL
 * @return true while one is
 */
bool band_supply_shown(const band_supply_t *s);

/**
 * @brief Whether an output is on as last read, whatever the others say.
 * @param s the outputs, BAND_SUPPLY_COUNT of them, or NULL
 * @return true while one is
 */
bool band_supply_on(const band_supply_t *s);

/**
 * @brief Whether an output's reads have stopped.
 * @param s the outputs, BAND_SUPPLY_COUNT of them, or NULL
 * @return true while one is not known
 */
bool band_supply_unknown(const band_supply_t *s);

/**
 * @brief Whether every output is off as read: none on, none silent, none
 *        whose source does not know it off.
 * @param s the outputs, BAND_SUPPLY_COUNT of them, or NULL
 * @return true while all are; false for NULL
 */
bool band_supply_all_off(const band_supply_t *s);

/**
 * @brief One output's voltage: `7.4V`, `5V` for a nominal one, `--V` with
 *        none.
 * @param s   the output
 * @param buf receives the text
 * @param n   its size, bytes: 12 holds every voltage
 */
void band_supply_volts(const band_supply_t *s, char *buf, size_t n);

/**
 * @brief The chip's text: the voltages, `--V` for one with none, joined with
 *        `+`, then @p on_word; ` ?` in its place, in every form, while an
 *        output is not known.
 * @param s       the outputs, BAND_SUPPLY_COUNT of them
 * @param form    how much of it
 * @param on_word ON in the language in force
 * @param buf     receives the text; empty with no output to show
 * @param n       its size, bytes: 32 holds every text
 */
void band_supply_label(const band_supply_t *s, band_supply_form_t form,
                       const char *on_word, char *buf, size_t n);

#ifdef __cplusplus
}
#endif
