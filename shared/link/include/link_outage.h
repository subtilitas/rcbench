/**
 * @file
 * @brief The link's outages, numbered: whether the link-lost screen is due.
 *
 * One task writes an outage: the panel's control task begins one when the
 * link that was up goes, and ends it when the IOmcu answers.  Another reads
 * it: the render loop keeps the number of the outage whose screen it has
 * shown, which no other task touches.  There is nothing to clear, so no order
 * of the two tasks leaves a mark standing for the next outage: a new outage
 * has a new number, and its screen opens; one whose screen was shown has the
 * number kept, and does not open it again.
 *
 * link_outage_read() reads the number first and link_outage_begin() stores
 * it first.  A read that meets an outage's end and the next one's begin has
 * the older number beside the newer time, never the newer number beside the
 * older time: marking it as shown marks the outage that is over.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The outage under way, or none.  All zero at the start. */
typedef struct {
    atomic_uint number;    /**< the last outage begun, 0 before the first  */
    atomic_uint since_ms;  /**< when it began; 0 while the link is up      */
} link_outage_t;

/** @brief One read of it. */
typedef struct {
    uint32_t number;       /**< the outage it speaks of                    */
    uint32_t since_ms;     /**< when it began; 0 while the link is up      */
} link_outage_view_t;

/**
 * @brief The link that was up has gone: a new outage.  The writing task's.
 * @param o      the outage
 * @param now_ms the clock, ms
 */
void link_outage_begin(link_outage_t *o, uint32_t now_ms);

/**
 * @brief The far end answered: no outage.  The writing task's.
 * @param o the outage
 */
void link_outage_end(link_outage_t *o);

/**
 * @brief Count the outage under way from now: its time starts again, its
 *        number stays.  Nothing while the link is up.  The writing task's.
 * @param o      the outage
 * @param now_ms the clock, ms
 */
void link_outage_restart(link_outage_t *o, uint32_t now_ms);

/**
 * @brief The outage as it is now.  Any task.
 * @param o the outage
 * @return its number and its time
 */
link_outage_view_t link_outage_read(const link_outage_t *o);

/**
 * @brief How long the link has been down.
 * @param v      one read of the outage
 * @param now_ms the clock, ms, read after @p v
 * @return the time, ms; 0 while the link is up
 */
uint32_t link_outage_down_ms(const link_outage_view_t *v, uint32_t now_ms);

/**
 * @brief Whether the link-lost screen is due.
 * @param v        one read of the outage
 * @param shown    the number of the outage whose screen was shown last, 0 for
 *                 none; the caller keeps @p v's number once it shows it
 * @param now_ms   the clock, ms, read after @p v
 * @param after_ms how long the link is down before the screen opens, ms
 * @return true for an outage that has lasted @p after_ms and has had no
 *         screen
 */
bool link_outage_due(const link_outage_view_t *v, uint32_t shown,
                     uint32_t now_ms, uint32_t after_ms);

#ifdef __cplusplus
}
#endif
