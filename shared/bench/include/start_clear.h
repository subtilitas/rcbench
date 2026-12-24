/**
 * @file start_clear.h
 * @brief The panel's CLEAR: whether a start step may write it, and the one
 *        write of it.
 *
 * A CLEAR lifts the IOmcu's link failsafe, its arm latch and STATUS's
 * WATCHDOG bit (link_dev_clear_failsafe()).  It arms nothing and switches
 * nothing on.  What it can start is an ask that waits for the failsafe to
 * go: the receiver's line opens again and a pass-through asked meanwhile is
 * enabled.  start_clear_write() ends such an ask before the CLEAR goes, for
 * every writer: ARM, STOP's reset and the start steps' FAILSAFE CLEAR.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_START_CLEAR_H
#define RCBENCH_START_CLEAR_H

#include <stdbool.h>
#include <stdint.h>

#include "rx_pass_link.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The control task's counts a start step's CLEAR was asked under. */
typedef struct {
    uint32_t stops;   /**< stops applied                        */
    uint32_t lets_go; /**< disarms and releases asked           */
    uint32_t resets;  /**< STOP latches their reset released     */
    uint32_t withdrawn; /**< start_clear_withdrawn()             */
    uint32_t errors;  /**< errors found                         */
} start_clear_counts_t;

/** @brief The bench as a start step's CLEAR finds it. */
typedef struct {
    start_clear_counts_t asked; /**< the counts as it was asked            */
    start_clear_counts_t now;   /**< the counts now                        */
    bool touch;     /**< no touch was lost since it was asked
                         (arm_watch_take_ok())                             */
    bool link_up;   /**< the link answers                                  */
    bool held;      /**< a pressed STOP stands                             */
    bool port;      /**< a programmer holds a port                         */
    bool armed;     /**< the panel's bank is ARMED                         */
    bool alone;     /**< only with FAULT 01 and no other fault: a supply's
                         own hold (on_clear.h)                             */
} start_clear_t;

/**
 * @brief The steps that asked a CLEAR ended without their ON or ARM: one
 *        still queued is not written.  UI task.
 */
void start_clear_withdraw(void);

/**
 * @brief How often start_clear_withdraw() was called; a CLEAR is queued with
 *        the count of its moment.  Any task.
 * @return The count.
 */
uint32_t start_clear_withdrawn(void);

/**
 * @brief Whether the CLEAR may still be written, asked before STATUS is read
 *        for it and again after: the exchange pumps, and a STOP can land in
 *        it.
 * @param c The bench now.
 * @return true on a SAFE bench with the link up, nothing stopped, let go,
 *         reset or withdrawn and no touch lost since it was asked, no pressed
 *         STOP and no port held.
 */
bool start_clear_open(const start_clear_t *c);

/**
 * @brief Whether STATUS, read for this CLEAR, lets it go: answered, and the
 *        heartbeat trusted.  With @p c alone set, FAULT 01 and nothing else.
 * @param c        The bench after the read (start_clear_open() is asked too).
 * @param answered Whether STATUS answered with its data.
 * @param faults   Its fault bitmap.
 * @return true to write the CLEAR.
 */
bool start_clear_go(const start_clear_t *c, bool answered, uint16_t faults);

/**
 * @brief Write one register of the CONTROL page.
 * @param ctx   The caller's.
 * @param reg   The register.
 * @param value Its value.
 * @return true when the IOmcu acknowledged it.
 */
typedef bool (*start_clear_send_t)(void *ctx, uint8_t reg, uint16_t value);

/**
 * @brief Write the CLEAR, once: a pass-through's ask that still waits ends
 *        first (rx_pass_link_clearing()).
 * @param pass The receiver pass-through's module.
 * @param send The write.
 * @param ctx  Passed to it.
 * @return @p send's answer; false for a NULL one.
 */
bool start_clear_write(rx_pass_link_t *pass, start_clear_send_t send,
                       void *ctx);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_START_CLEAR_H */
