/**
 * @file
 * @brief Whether a screen's command that switches an output on or drives it
 *        is still valid when the panel's control task takes it.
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

#include "arming.h"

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

/* ------------------------------------------- an ARM and what drives */

/** @brief What a command asks for, as far as its judge cares. */
typedef enum {
    CMD_KIND_OTHER = 0,   /**< drives nothing: a DISARM, a RELEASE, a binding,
                               a STOP; never out of date                     */
    CMD_KIND_DRIVE,       /**< a throttle, a position, CENTER, a sweep, a
                               HOLD, or a start step's CLEAR                 */
    CMD_KIND_ARM_MOTOR,   /**< MOTOR & ESC's ARM                             */
    CMD_KIND_ARM_SERVO,   /**< SERVO's ARM                                   */
    CMD_KIND_ARM_BANK,    /**< RECEIVER's ARM of the standard outputs        */
    CMD_KIND_DISARM_BANK, /**< RECEIVER's DISARM of them                     */
} cmd_kind_t;

/** @brief The counts a command that drives is stamped with. */
typedef struct {
    uint32_t stops;   /**< stops applied                                     */
    uint32_t lets_go; /**< disarms and releases asked                        */
    uint32_t resets;  /**< STOP latches their reset released                 */
} cmd_counts_t;

/**
 * @brief A command taken off the queue and the bench as the control task
 *        finds it.
 *
 * The fields from @c held to @c no_meter count for an ARM alone.  The ones
 * after @c pumped are read after a drain of the touch driver's queue, which
 * cmd_judge() asks for with CMD_PUMP.
 */
typedef struct {
    cmd_kind_t   kind;        /**< what it asks for                          */
    cmd_counts_t asked;       /**< the counts it was asked under             */
    cmd_counts_t now;         /**< the counts now                            */
    arming_owner_t owner;     /**< who armed the bench, for a DISARM         */
    bool         held;        /**< a pressed STOP stands                     */
    bool         node_off_late; /**< an output of the servo node can be on,
                                     its OFF not taken                       */
    bool         programming; /**< a programmer holds a port                 */
    bool         pass_ok;     /**< the receiver's pass-through feeds the
                                   outputs RECEIVER arms                     */
    bool         fed;         /**< the receiver feeds an output of SERVO's,
                                   or can                                    */
    bool         updating;    /**< an update refuses the ARM                 */
    bool         pairing;     /**< a pairing's keys go to the panel's flash  */
    bool         no_meter;    /**< the power node a motor run reads does not
                                   stream                                    */
    bool         pumped;      /**< the drain is done, the rest is read       */
    cmd_touch_t  touch;       /**< the touch stream                          */
    bool         cancelled;   /**< the receiver ended this ARM while it
                                   waited (rx_cancelled())                   */
} cmd_facts_t;

/** @brief What becomes of a command; an ARM's refusals in their order. */
typedef enum {
    CMD_GO = 0,        /**< carry it out                                     */
    CMD_PUMP,          /**< drain the touch driver's queue, read the facts
                            after cmd_facts_t.pumped and ask again           */
    CMD_STALE,         /**< a stop, a let-go or a reset came after it        */
    CMD_HELD,          /**< a pressed STOP stands                            */
    CMD_NODE_OFF_LATE, /**< the servo node's OFF is not taken                */
    CMD_PROGRAMMING,   /**< a programmer holds a port                        */
    CMD_PASS_OFF,      /**< RECEIVER's ARM: the pass-through went off        */
    CMD_FED,           /**< SERVO's ARM: the receiver feeds an output        */
    CMD_UPDATE,        /**< an update runs                                   */
    CMD_PAIRING,       /**< a pairing's keys are being written               */
    CMD_NO_METER,      /**< MOTOR & ESC's ARM: the power node is silent      */
    CMD_TOUCH,         /**< a touch was lost since it was posted             */
    CMD_CANCELLED,     /**< RECEIVER's ARM: the receiver ended it            */
    CMD_NOT_OWNER,     /**< RECEIVER's DISARM: the bench is armed by another
                            screen                                           */
} cmd_verdict_t;

/**
 * @brief Whether a command arms the bench.
 * @param kind What it asks for.
 * @return true for the three ARMs.
 */
bool cmd_kind_arms(cmd_kind_t kind);

/**
 * @brief Whether a command still counts.
 *
 * What drives is out of date once a stop, a let-go or a STOP's reset came
 * after it was asked: an ARM would clear that stop's latch, a position or a
 * throttle would put back what the stop let go of.  What drives nothing is
 * never out of date.  An ARM is held to the bench as well, and last to the
 * touch stream, drained once everything else has passed.
 *
 * @param f The command and the bench.
 * @return CMD_GO, CMD_PUMP for an ARM that has passed so far with
 *         cmd_facts_t.pumped false, or the first refusal that applies;
 *         CMD_STALE for NULL.
 */
cmd_verdict_t cmd_judge(const cmd_facts_t *f);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_CMD_JUDGE_H */
