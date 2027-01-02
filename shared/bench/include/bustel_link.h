/**
 * @file
 * @brief The panel's end of BUSTEL_CTL and BUSTEL_DATA (0x4C, 0x4D, since
 *        4.63): a model's telemetry sensor on a programming port.
 *
 * SETUP > SENSORS > BUS SENSOR says what is wanted: the port, the sensor's ID
 * and whether the sensor is asked at all (bustel_link_want()).  The module
 * brings the page there: OPEN or SEARCH on a free page, OPEN for another ID,
 * CLOSE for another port and for OFF.  Without an ID it searches once and
 * waits for the ID the screen then sets.
 *
 * A stop ends the polling (bustel_link_stop()), and the sensor is asked again
 * as soon as no stop is in force: asking moves nothing.  A refusal and a page
 * without room are tried again every BUSTEL_LINK_RETRY_MS.
 *
 * A value is measured while its flag is set and it is LINK_BT_FRESH_MS old or
 * younger, the time since the read included.  A value past that, one of a
 * page that does not poll and one of a link that is down is unknown, never 0.
 *
 * bustel_link_service() makes at most one exchange a call.  Control task
 * only; no value of this module feeds a limit or an error.
 *
 * Pure logic, host-tested in test_bustel_link.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_BUSTEL_LINK_H
#define RCBENCH_BUSTEL_LINK_H

#include <stdbool.h>
#include <stdint.h>

#include "link_pages_bustel.h"
#include "rx_link.h"   /* rx_link_xfer_t, rx_link_xchg_fn: an exchange */

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Between two reads of the page's state, ms. */
#define BUSTEL_LINK_STATUS_MS 200u
/** @brief Between two reads of the values, ms. */
#define BUSTEL_LINK_DATA_MS   50u
/** @brief From a refusal to the next try, ms. */
#define BUSTEL_LINK_RETRY_MS  1000u
/** @brief Exchanges in a row without an answer after which the page's state
 *         is unknown. */
#define BUSTEL_LINK_RETRIES   3u
/** @brief Programming ports; this number and above is no port. */
#define BUSTEL_LINK_PORTS     4u
/** @brief Polls without a value before the sensor counts as silent: 300ms. */
#define BUSTEL_LINK_SILENT_POLLS 25u
/** @brief Intervals the grade SOURCE needs. */
#define BUSTEL_LINK_GRADE_N   50u
/** @brief The longest interval the grade SOURCE takes, ms. */
#define BUSTEL_LINK_GRADE_MS  70u

/** @brief What the sensor is doing, for the screen. */
typedef enum {
    BUSTEL_OFF = 0,     /**< not wanted                                      */
    BUSTEL_NO_PORT,     /**< wanted, no port chosen                          */
    BUSTEL_NO_LINK,     /**< the IOmcu does not answer                       */
    BUSTEL_TOO_OLD,     /**< the IOmcu has no such pages                     */
    BUSTEL_ASKING,      /**< polled, or about to be; no value yet            */
    BUSTEL_SEARCHING,   /**< the IDs are asked once                          */
    BUSTEL_CHOOSE,      /**< the search found several sensors, none chosen   */
    BUSTEL_NONE_FOUND,  /**< the search found none, none chosen              */
    BUSTEL_LIVE,        /**< a current or a voltage is measured              */
    BUSTEL_NO_ANSWER,   /**< polled, no value for 300ms                      */
    BUSTEL_STOPPED,     /**< a stop is in force or ended the polling         */
    BUSTEL_NO_ROOM,     /**< no PIO room beside the outputs                  */
    BUSTEL_REFUSED,     /**< the page refused; bustel_feed_t::ref says why   */
    BUSTEL_STATE_COUNT  /**< states                                          */
} bustel_state_t;

/** @brief How often the sensor sends a new value. */
typedef enum {
    BUSTEL_GRADE_NONE = 0, /**< fewer than BUSTEL_LINK_GRADE_N intervals yet */
    BUSTEL_GRADE_SOURCE,   /**< none longer than BUSTEL_LINK_GRADE_MS        */
    BUSTEL_GRADE_MEASURE   /**< one was longer: for the eye and the log      */
} bustel_grade_t;

/** @brief What the screens and the log are given. */
typedef struct {
    uint8_t  state;      /**< bustel_state_t                                 */
    uint8_t  ref;        /**< link_bt_ref_t while BUSTEL_REFUSED             */
    uint8_t  grade;      /**< bustel_grade_t                                 */
    uint8_t  id;         /**< the sensor polled, LINK_BT_NO_ID for none      */
    uint32_t found;      /**< the last search: bit n for ID n                */
    uint16_t searches;   /**< searches that came to their end                */
    bool     volt_ok;    /**< volts is measured                              */
    bool     curr_ok;    /**< amps is measured                               */
    float    volts;      /**< V, 0 while unknown                             */
    float    amps;       /**< A, 0 while unknown                             */
    uint16_t age_ms;     /**< of the older of the two measured values        */
    uint16_t iv_mean;    /**< mean interval between two readings, ms         */
    uint16_t iv_max;     /**< the longest one, ms                            */
    uint16_t iv_n;       /**< intervals both stand for                       */
} bustel_feed_t;

/** @brief The module. */
typedef struct {
    bool     up;            /**< the IOmcu answered its identity             */
    bool     has_page;      /**< it serves the pages                         */
    bool     known;         /**< regs holds the page as read                 */
    bool     want_on;       /**< the sensor is wanted                        */
    uint8_t  want_port;     /**< on this port                                */
    uint8_t  want_id;       /**< this sensor, LINK_BT_NO_ID for none         */
    bool     held;          /**< a stop is in force                          */
    bool     stop_owed;     /**< a STOP is to be written                     */
    bool     search_owed;   /**< a SEARCH is to be written                   */
    bool     searching;     /**< a SEARCH was written and has not ended      */
    bool     judge;         /**< the next status read judges the command     */
    bool     poll_now;      /**< the status is due at once                   */
    bool     backoff;       /**< nothing is tried before BUSTEL_LINK_RETRY_MS
                                 past refused_ms                             */
    bool     no_room;       /**< the last try found no room                  */
    uint8_t  ref;           /**< why the last try started nothing            */
    uint8_t  tries;         /**< exchanges without an answer in a row        */
    uint16_t searches;      /**< searches that came to their end             */
    uint32_t found;         /**< the last one's sensors                      */
    uint32_t refused_ms;    /**< when the last try was refused               */
    uint32_t status_ms;     /**< when the status was last asked              */
    uint32_t data_ms;       /**< when the values were last asked             */
    uint32_t read_ms;       /**< when the values were last read              */
    bool     have;          /**< data holds values of this OPEN              */
    uint16_t regs[LINK_BTC_COUNT]; /**< BUSTEL_CTL as read                   */
    uint16_t data[LINK_BTD_COUNT]; /**< BUSTEL_DATA as read                  */
} bustel_link_t;

/** @brief The module at rest, nothing wanted.  @param l The module. */
void bustel_link_init(bustel_link_t *l);

/**
 * @brief The IOmcu answered its identity read.
 * @param l     The module.
 * @param minor Its protocol minor.
 * @param caps  Its capability bitmap.
 */
void bustel_link_came_up(bustel_link_t *l, uint16_t minor, uint16_t caps);

/** @brief The link is down: nothing read counts.  @param l The module. */
void bustel_link_lost(bustel_link_t *l);

/**
 * @brief What is wanted, every pass.
 * @param l    The module.
 * @param on   The sensor is wanted.
 * @param port The programming port, 0 to 3; BUSTEL_LINK_PORTS for none.
 * @param id   The sensor's ID; LINK_BT_NO_ID searches once.
 */
void bustel_link_want(bustel_link_t *l, bool on, uint8_t port, uint8_t id);

/** @brief SEARCH is asked: every ID once.  @param l The module. */
void bustel_link_search(bustel_link_t *l);

/** @brief A stop came: the polling ends with the next exchange.
 *  @param l The module. */
void bustel_link_stop(bustel_link_t *l);

/**
 * @brief Whether a stop is in force: nothing starts while one is.
 * @param l    The module.
 * @param held true while one is.
 */
void bustel_link_hold(bustel_link_t *l, bool held);

/**
 * @brief One pass: at most one exchange.
 * @param l      The module.
 * @param now_ms The time, ms.
 * @param xchg   The carrier.
 * @param ctx    Its context.
 * @return The exchanges made, 0 or 1.
 */
unsigned bustel_link_service(bustel_link_t *l, uint32_t now_ms,
                             rx_link_xchg_fn xchg, void *ctx);

/**
 * @brief What the screens and the log are given now.
 * @param l      The module.
 * @param now_ms The time, ms.
 * @param out    Receives it.
 */
void bustel_link_feed(const bustel_link_t *l, uint32_t now_ms,
                      bustel_feed_t *out);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_BUSTEL_LINK_H */
