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

/* ------------------------------------------------- the stamp of a start */

/** @brief The count of errors a tap or a hold is stamped with, one frame
 *         back; zeroed at the start. */
typedef struct {
    uint32_t asked; /**< the count for what is asked in this frame           */
    uint32_t next;  /**< the count read as this frame began                  */
} cmd_asked_t;

/**
 * @brief Step the stamp, once a frame and before the frame's touch events.
 *
 * A frame reads the count, takes the touch events and steps the screens.  An
 * event in it, or a hold that ends in it, may be older than the count read:
 * the events since the last frame wait in the queue, and a page of a servo
 * programmer acts on a hold one frame after it ended.  The count read as the
 * frame before began is older than both.
 *
 * @param a    The stamp.
 * @param now  The count now.
 * @param held A run works off a hold: what it asks goes back to that hold, so
 *             the stamp stands still (run_span.h).
 */
void cmd_asked_step(cmd_asked_t *a, uint32_t now, bool held);

/* --------------------------------------------------- an ON of a supply */

/** @brief The counts an ON is stamped with. */
typedef struct {
    uint32_t stops;  /**< stops applied                                      */
    uint32_t resets; /**< STOP latches their reset released                  */
    uint32_t offs;   /**< OFFs asked of the same output                      */
    uint32_t edits;  /**< edits of the PD (USB Power Delivery) mini's
                          wiring; equal in both for the ports' 5V            */
    uint32_t errors; /**< errors found                                       */
    uint32_t pressed; /**< of the stops, those an operator pressed: for
                          the words of a refusal, not judged                */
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
    uint32_t errors;  /**< errors found                                      */
    uint32_t pressed; /**< of the stops, those an operator pressed: for
                           the words of a refusal, not judged               */
} cmd_counts_t;

/**
 * @brief A command taken off the queue and the bench as the control task
 *        finds it.
 *
 * The fields from @c held on count for an ARM alone.
 */
typedef struct {
    cmd_kind_t   kind;        /**< what it asks for                          */
    cmd_counts_t asked;       /**< the counts it was asked under             */
    cmd_counts_t now;         /**< the counts now                            */
    arming_owner_t owner;     /**< who armed the bench, for a DISARM         */
    bool         moved;       /**< the target is another one than at the
                                   press (order_target_moved()); counts for
                                   a drive as well                           */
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
} cmd_facts_t;

/**
 * @brief The bench after the drain of the touch driver's queue that
 *        cmd_judge() asks for with CMD_PUMP, all of it read then: the drain
 *        applies a STOP and finds errors.
 */
typedef struct {
    cmd_counts_t now;       /**< the counts after the drain                  */
    cmd_touch_t  touch;     /**< the touch stream                            */
    bool         moved;     /**< the target is another one than at the press */
    bool         held;      /**< a pressed STOP stands; for the words of a
                                 refusal                                     */
    bool         cancelled; /**< the receiver ended this ARM while it waited
                                 (rx_cancelled())                            */
} cmd_after_t;

/** @brief What becomes of a command; an ARM's refusals in their order. */
typedef enum {
    CMD_GO = 0,        /**< carry it out                                     */
    CMD_PUMP,          /**< drain the touch driver's queue, read cmd_after_t
                            and ask again with it                            */
    CMD_STALE,         /**< a stop, a let-go, a reset or an error came after
                            it, before the drain or in it                    */
    CMD_HELD,          /**< a pressed STOP stands                            */
    CMD_MOVED,         /**< the target changed since the press               */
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
 * What drives is out of date once a stop, a let-go, a STOP's reset or an
 * error came after it was asked: an ARM would clear that stop's latch, a
 * position or a throttle would put back what was let go of, and an error
 * leaves every output off until a command given after it.  Nor does it go
 * to another target than the one it was pressed for.  What drives
 * nothing is never out of date.  An ARM is held to the bench as well, and,
 * once everything has passed, to the bench after a drain of the touch
 * driver's queue: no ARM goes without cmd_after_t, whose counts are
 * compared again.
 *
 * @param f     The command and the bench.
 * @param after The bench after the drain; NULL before it.  Counts for an
 *              ARM alone.
 * @return CMD_GO, CMD_PUMP for an ARM that has passed so far with @p after
 *         NULL, or the first refusal that applies; CMD_STALE for a NULL
 *         @p f.
 */
cmd_verdict_t cmd_judge(const cmd_facts_t *f, const cmd_after_t *after);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_CMD_JUDGE_H */
