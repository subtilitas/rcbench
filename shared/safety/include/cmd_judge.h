/**
 * @file
 * @brief Whether a screen's command that switches an output on is still
 *        valid when the panel's control task takes it.
 *
 * A command crosses from the render task to the control task over a queue,
 * and a STOP, an OFF or an error can come in between.  The sender stamps the
 * command with the counts it had seen; the control task collects the counts
 * of now and asks here.  Each refusal has its place in a fixed order, because
 * the operator is told one reason.
 *
 * A stamp is out of date when it differs from the count of now, in either
 * direction, so the counts may wrap at 2^32.  No rule here reads a clock.
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_CMD_JUDGE_H
#define RCBENCH_CMD_JUDGE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The touch stream as a command was posted and as it is now, the
 *         arguments of arm_watch_take_ok(). */
typedef struct {
    uint32_t asked_gen;  /**< the render loop's losses, as posted            */
    uint32_t now_gen;    /**< the render loop's losses now                   */
    uint32_t notice;     /**< the last loss notice queued to it; 0 for none  */
    uint32_t consumed;   /**< the last event it had taken as it posted       */
} cmd_touch_t;

/* --------------------------------------------------- an ON of a supply */

/** @brief The counts an ON is stamped with. */
typedef struct {
    uint32_t stops;  /**< stops applied                                      */
    uint32_t resets; /**< STOP latches their reset released                  */
    uint32_t offs;   /**< OFFs asked of the same output                      */
    uint32_t edits;  /**< edits of the PD (USB Power Delivery) mini's
                          wiring; equal in both for the ports' 5V            */
    uint32_t errors; /**< errors acted on                                    */
} cmd_on_counts_t;

/** @brief An ON of the PD mini or of the programming ports' 5V, and the
 *         bench as the control task finds it after a drain of the touch
 *         driver's queue. */
typedef struct {
    bool            held;     /**< a pressed STOP stands                     */
    bool            updating; /**< an update refuses the ON                  */
    bool            pairing;  /**< a pairing's keys go to the panel's flash  */
    uint32_t        low_mv;   /**< the carrier's input too low for the 5V,
                                   mV; 0 for high enough or not asked        */
    bool            port;     /**< a programmer's session blocks the ON      */
    cmd_on_counts_t asked;    /**< the counts the ON was asked under         */
    cmd_on_counts_t now;      /**< the counts now                            */
    cmd_touch_t     touch;    /**< the touch stream                          */
} cmd_on_t;

/** @brief What becomes of an ON; the refusals in their order. */
typedef enum {
    CMD_ON_GO = 0,    /**< switch on                                         */
    CMD_ON_HELD,      /**< a pressed STOP stands                             */
    CMD_ON_UPDATE,    /**< an update runs                                    */
    CMD_ON_PAIRING,   /**< a pairing's keys are being written                */
    CMD_ON_INPUT_LOW, /**< the carrier's input is too low                    */
    CMD_ON_PORT,      /**< a programmer holds a port                         */
    CMD_ON_STALE,     /**< a stop, a reset, an OFF, an edit or an error came
                           after it was asked                                */
    CMD_ON_TOUCH,     /**< a touch was lost since it was posted              */
} cmd_on_verdict_t;

/**
 * @brief Whether an ON of the PD mini or of the ports' 5V still counts: one
 *        rule for both.
 * @param c The ON and the bench now.
 * @return CMD_ON_GO, or the first refusal that applies; CMD_ON_STALE for
 *         NULL.
 */
cmd_on_verdict_t cmd_on_judge(const cmd_on_t *c);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_CMD_JUDGE_H */
