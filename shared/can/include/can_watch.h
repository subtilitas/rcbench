/**
 * @file
 * @brief When the IOmcu sets its MCP2515-type CAN (Controller Area Network)
 *        controller up again: after a start on which it did not answer, and
 *        after it lost its set-up at run time.
 *
 * A controller that resets by itself (a dip of its supply, a static
 * discharge) sits in configuration mode with CNF1 to CNF3 at 0 and answers
 * nothing on the bus.  can_watch_step() finds that and restarts it.  This
 * file has no hardware access, no global state and no wait: each step
 * makes at most three short calls of can_watch_ops_t and returns, and the
 * controller's two settling times pass between steps.
 *
 * - UP: with frames arriving the controller is not looked at.  After
 *   CAN_WATCH_QUIET_MS without one it is read, once per CAN_WATCH_LOOK_MS.
 *   A controller out of normal mode, or with another bit timing than the
 *   one written, on two reads in a row, is reset in the same step.  A controller that does not
 *   answer reads as 0x00 or 0xFF throughout and fails the same comparison.
 * - DOWN: a reset once per CAN_WATCH_RETRY_MS.
 * - RESET: CAN_WATCH_RESET_MS after the reset the controller has to report
 *   configuration mode; it is then configured and asked for normal mode.
 * - MODE: CAN_WATCH_MODE_MS later it has to report normal mode.
 *
 * Bus-off is no lost set-up.  The controller stays in normal mode with its
 * bit timing, and rejoins by itself after 128 times 11 recessive bits; a
 * reset is not sent.
 *
 * While the caller says an output is driven nothing is called at all.
 * This file switches no output: 200ms without a request switch them off
 * (link_dev.h), before the first look, and only a CLEAR and an ARM bring
 * them back, whether the controller was restarted or not.
 *
 * Times are a 32-bit millisecond clock the caller passes in; every
 * comparison is a wrap-safe difference.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "link_dev.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Silence on the bus before the controller is looked at, ms: the
 *         silence that switches the outputs off. */
#define CAN_WATCH_QUIET_MS LINK_DEV_SILENCE_MS
/** @brief The shortest time between two looks at a silent controller, ms. */
#define CAN_WATCH_LOOK_MS 1000u
/** @brief From a failed try to the next reset, ms. */
#define CAN_WATCH_RETRY_MS 1000u
/** @brief From the reset to the check for configuration mode, ms. */
#define CAN_WATCH_RESET_MS 10u
/** @brief From the request for normal mode to its check, ms. */
#define CAN_WATCH_MODE_MS 1u

/** @brief The controller, as the watch drives it.  No call waits. */
typedef struct {
    /** @brief Reads CANSTAT, and CNF1, CNF2 and CNF3 in that order. */
    void (*look)(void *ctx, uint8_t *canstat, uint8_t cnf[3]);
    /** @brief Sends the RESET instruction. */
    void (*reset)(void *ctx);
    /** @brief Writes the bit timing CNF1 to CNF3 and every other register
     *         of the set-up, and requests normal mode. */
    void (*configure)(void *ctx, const uint8_t cnf[3]);
    void *ctx; /**< handed to each function */
} can_watch_ops_t;

/** @brief Where the controller stands. */
typedef enum {
    CAN_WATCH_UP = 0, /**< set up; frames can be taken and sent          */
    CAN_WATCH_DOWN,   /**< did not answer; the next reset is waited for  */
    CAN_WATCH_RESET,  /**< reset sent, configuration mode waited for     */
    CAN_WATCH_MODE,   /**< configured, normal mode waited for            */
} can_watch_state_t;

/** @brief One controller's watch. */
typedef struct {
    const can_watch_ops_t *ops; /**< the controller                      */
    can_watch_state_t state;    /**< where it stands                     */
    uint8_t  cnf[3];            /**< the bit timing, CNF1 to CNF3        */
    uint32_t since_ms;          /**< the last look, reset or request     */
    uint32_t restarts;          /**< times a step brought it up, modulo
                                     2^32                                */
} can_watch_t;

/**
 * @brief Starts the watch after the boot's own set-up of the controller.
 *
 * @param w       The watch.
 * @param ops     The controller; kept, not copied.
 * @param cnf     The bit timing, CNF1 to CNF3; copied.
 * @param up      Whether the boot's set-up succeeded.
 * @param now_ms  The clock, ms.
 */
void can_watch_init(can_watch_t *w, const can_watch_ops_t *ops,
                    const uint8_t cnf[3], bool up, uint32_t now_ms);

/**
 * @brief One look at the clock, and at the controller when one is due.
 *
 * Never waits.  At most two looks and one reset, or one look and one
 * configure, a call.
 *
 * @param w         The watch.
 * @param quiet_ms  How long no frame has arrived, ms.
 * @param driven    An output is driven: nothing is done.
 * @param now_ms    The clock, ms.
 * @return true while the controller is set up (CAN_WATCH_UP).
 */
bool can_watch_step(can_watch_t *w, uint32_t quiet_ms, bool driven,
                    uint32_t now_ms);

#ifdef __cplusplus
}
#endif
