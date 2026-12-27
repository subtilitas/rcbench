/**
 * @file
 * @brief When a Dial without a panel switches itself off: 120s after the
 *        link ended, or after the start with none.
 *
 * A turn, a touch, a connection, an update, and the switch-off's warning
 * or choice start the 120s anew, and so does a USB (Universal Serial Bus)
 * host on the console's port: a sleeping ESP32-S3 leaves the bus and could
 * neither be flashed nor read.  So does a new image on trial: its next start
 * would bring the image before it back (devota_trial()).  A charger is no
 * host.  A bound panel makes
 * no difference.  A bench ARMED at the loss is SAFE long before, by the
 * panel's loss rule after DK_LOST_MS.
 *
 * Pure C: no clock read, no I/O; the host suite runs the same code.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Without a link and without a touch for this long, off, ms. */
#define DIAL_IDLE_MS 120000u
/** @brief The face counts this long before it, ms. */
#define DIAL_IDLE_SHOW_MS 10000u

/** @brief The clock.  All 0 is a start. */
typedef struct {
    bool     any;   /**< a step ran */
    uint32_t since; /**< the 120s run from here, ms */
    uint32_t links; /**< the connections then */
    uint32_t acts;  /**< the turns and touches then */
} dial_idle_t;

/** @brief One step's inputs. */
typedef struct {
    bool     ready; /**< a panel is connected and takes EVENTs */
    bool     busy;  /**< an update, its question, or the switch-off's warning
                         or choice */
    bool     host;  /**< a USB host reads the console's port */
    bool     trial; /**< the image waits for its first connection after an
                         update */
    uint32_t links; /**< connections since the start */
    uint32_t acts;  /**< turns and touches since the start; it moves on
                         while a finger or a button is down */
} dial_idle_in_t;

/**
 * @brief One step, every 50ms.
 * @param s    the clock
 * @param in   the step
 * @param now  the time, ms
 * @param secs the seconds left for the face, 10 to 1; 0 for none
 * @return true when the Dial switches off now
 */
bool dial_idle_step(dial_idle_t *s, const dial_idle_in_t *in, uint32_t now,
                    uint8_t *secs);

#ifdef __cplusplus
}
#endif
