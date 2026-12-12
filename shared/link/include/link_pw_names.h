/**
 * @file link_pw_names.h
 * @brief The POWER page's values in words: board 4's REASON register, one
 *        name per rail controller failure, and board 3's TRIPPED bits.
 *        One table for every end that shows them: the rsn9 console
 *        (rsn9_reason_name()) and the servo node's screen.  Pure C, under
 *        the host suite (test_link_pw_names).
 *
 * REASON (link_pages_power.h) carries rsn9_reason_t of shared/rsn9: 0
 * none, 1 to 26 a failure.  The names are upper case, at most 24
 * characters, and stay English in every language.
 *
 * TRIPPED's words, in this order, joined by ", ":
 *
 * | Bit | Word |
 * | --- | --- |
 * | LINK_PW_TRIP_CF(k) | `OVERCURRENT S<k+1>`, the lowest channel; `+` after it when more are set |
 * | LINK_PW_TRIP_CRIT_N | `CRIT ALERT` |
 * | LINK_PW_TRIP_THERMAL | `SWITCH THERMAL` |
 * | LINK_PW_TRIP_LIMIT | `SENSE LIMIT` |
 * | LINK_PW_TRIP_RAIL | `RAIL STOPPED` |
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef LINK_PW_NAMES_H
#define LINK_PW_NAMES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief REASON's values: 0 none and 26 failures (rsn9_reason_t). @{ */
#define LINK_PW_REASON_COUNT        27u
#define LINK_PW_REASON_NONE          0u  /**< no failure */
#define LINK_PW_REASON_CRIT          5u  /**< an INA3221 critical alert */
#define LINK_PW_REASON_NO_SWITCHES  20u  /**< no port switches fitted or found */
#define LINK_PW_REASON_PORT_SHORT   22u  /**< a port powered with its EN low */
#define LINK_PW_REASON_PORT_MISSING 24u  /**< a port with no switch found asked for */
#define LINK_PW_REASON_PORT_LIVE    25u  /**< a port still live with its EN low */
#define LINK_PW_REASON_INA_LOST     26u  /**< an INA3221 failed the BEC check */
/** @} */
/** @brief The longest REASON name, characters. */
#define LINK_PW_REASON_NAME_MAX     24u

/**
 * @brief A REASON's name: "NONE", "VIN LOW", ..., "PORT NOT FOUND",
 *        "PORT STILL LIVE", "INA LOST".
 * @param reason REASON.
 * @return The name; "?" for a value of LINK_PW_REASON_COUNT or more.
 */
const char *link_pw_reason_name(unsigned reason);

/**
 * @brief TRIPPED in words, as the table in the file's text.
 * @param tripped TRIPPED.
 * @param buf     Receives the words; "" for 0.
 * @param n       Its size; the words are cut at it, ended with a 0.
 * @return The length written.
 */
size_t link_pw_trip_text(uint16_t tripped, char *buf, size_t n);

#ifdef __cplusplus
}
#endif

#endif /* LINK_PW_NAMES_H */
