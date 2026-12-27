/**
 * @file la_get.h
 * @brief Fetching a logic analyser (LA) capture for the card: la_xfer.h's
 *        fetch, run a slice at a time, through a lost link and stopped by
 *        an arm.
 *
 * The panel's control task runs one step a pass and hands each step the
 * blocks its slice allows.  A step is refused nothing; what the bench does
 * decides how it goes on:
 *
 * - The bench ARMED, or an arm on its way, stops the fetch (LA_GET_ARMED):
 *   the link is the arm's.
 * - A link that is down when a step comes, or a fetch that ran out of tries
 *   on one block (LA_FETCH_TRIES), waits for the link.  Once it is up the
 *   fetch carries on from the last good block (la_fetch_resume()).  A fetch
 *   rides through LA_GET_RESUMES such waits; one more, or a wait longer
 *   than LA_GET_WAIT_MS, stops it (LA_GET_LINK).
 * - The capture replaced, cleared, or not matching its CRC (cyclic
 *   redundancy check) after LA_FETCH_PASSES fetches stops it
 *   (LA_GET_FETCH; la_get_why() has la_xfer's reason).
 * - la_get_stop() stops it (LA_GET_STOPPED): the operator's STOP, or an ARM
 *   of the LA itself.
 *
 * A fetch that ends whole (LA_GET_DONE) is a capture la_get_cap() describes
 * for la_save.h.
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 * Host-tested in test_la_fetch.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_LA_GET_H
#define RCBENCH_LA_GET_H

#include <stdbool.h>
#include <stdint.h>

#include "la_sr_cap.h"
#include "la_xfer.h"
#include "link_pages_la.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Waits for the link one fetch rides through. */
#define LA_GET_RESUMES 8u
/** @brief The longest wait for the link, ms. */
#define LA_GET_WAIT_MS 15000u

/** @brief Where a fetch for the card stands. */
typedef enum {
    LA_GET_IDLE = 0, /**< none under way                           */
    LA_GET_RUN,      /**< blocks to ask for                        */
    LA_GET_WAIT,     /**< the link is lost; waits for it           */
    LA_GET_DONE,     /**< whole, matching its CRC                  */
    LA_GET_FAILED,   /**< stopped; la_get_why() says why           */
} la_get_state_t;

/** @brief Why a fetch stopped. */
typedef enum {
    LA_GET_END_NONE = 0, /**< it did not                               */
    LA_GET_ARMED,        /**< the bench is ARMED or arming             */
    LA_GET_LINK,         /**< the link stayed lost                     */
    LA_GET_FETCH,        /**< la_xfer refused the capture              */
    LA_GET_STOPPED,      /**< la_get_stop()                            */
    LA_GET_NOTHING,      /**< la_get_begin(): no capture to fetch      */
} la_get_end_t;

/** @brief What a step knows of the bench. */
typedef struct {
    bool     link_up; /**< the link to the IOmcu is up            */
    bool     armed;   /**< the bench is ARMED or an arm is coming */
    uint32_t now_ms;  /**< the clock                              */
} la_get_in_t;

/** @brief One fetch for the card. */
typedef struct {
    la_fetch_t     f;          /**< la_xfer's fetch                     */
    la_get_state_t state;      /**< where it stands                     */
    la_get_end_t   end;        /**< why it stopped                      */
    bool           resume;     /**< the wait follows a fetch that ran
                                    out of tries                        */
    uint32_t       waits;      /**< waits for the link so far           */
    uint32_t       wait_ms;    /**< when the wait began                 */
} la_get_t;

/**
 * @brief Start a fetch of the capture @p ctl describes into @p buf.
 *
 * @param g The fetch.
 * @param ctl LA_CTL as read.
 * @param buf Receives the capture.
 * @param cap Bytes of @p buf.
 * @return true when it runs; false with LA_GET_NOTHING for a page that
 *         holds no capture or one longer than @p cap.
 */
bool la_get_begin(la_get_t *g, const la_ctl_t *ctl, uint8_t *buf,
                  uint32_t cap);

/**
 * @brief One step: up to @p blocks blocks, or the wait for the link.
 *
 * @param g The fetch.
 * @param t The transport.
 * @param in What the bench is doing.
 * @param blocks Most blocks in this step.
 * @return The state after the step.
 */
la_get_state_t la_get_step(la_get_t *g, const la_transport_t *t,
                           const la_get_in_t *in, unsigned blocks);

/**
 * @brief Stop a fetch under way; one done or stopped stays as it is.
 *
 * @param g The fetch.
 */
void la_get_stop(la_get_t *g);

/**
 * @brief Blocks placed so far, for a progress line.
 *
 * @param g The fetch.
 * @return Blocks of LINK_LD_BYTES, up to the capture's BLOCKS.
 */
uint32_t la_get_blocks(const la_get_t *g);

/**
 * @brief Why it stopped, for a line on the console or the screen.
 *
 * @param g The fetch.
 * @return A constant string; "" while it runs or after it is done.
 */
const char *la_get_why(const la_get_t *g);

/**
 * @brief The capture a fetch that is done holds, for la_save.h.
 *
 * @param g The fetch, LA_GET_DONE.
 * @param out Receives the capture.
 * @return false for a fetch not done, or a layout la_sr_cap.h has no
 *         number for.
 */
bool la_get_cap(const la_get_t *g, la_sr_cap_t *out);

/**
 * @brief A link_la_end_t as one word for a sidecar: "none", "full",
 *        "stop", "armed", "timeout", "pin"; "?" past them.
 *
 * @param e The end.
 * @return A constant string.
 */
const char *la_get_end_word(link_la_end_t e);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_LA_GET_H */
